#if FFX2_SUPPORT
#include "ffx2_battle_events.hpp"
#include "ffx2_scan.hpp"
#include "ffx2_battle.hpp"
#include "ffx2_table_text.hpp"
#include "profile.hpp"
#include "speech_domains.hpp"
#include <cstring>

namespace ffx::ffx2battle {
namespace {
uintptr_t at(Ffx2Only site) {return address(0)+ffx2Rva(site);}
struct Slot {
    uint8_t active,flag;
    uint16_t actor;
    uint32_t text,reserved;
    uint16_t frames,padding;
};
static_assert(sizeof(Slot)==0x10 && offsetof(Slot,frames)==0xc);
// Keep native identities on the game owner. The worker receives only
// copied text and numbers, never a queue, actor or window pointer.
struct ValueKey {
    uint32_t type=0,raw=0;
    bool operator==(const ValueKey& other) const {return type==other.type && raw==other.raw;}
};
struct Seen {
    Slot slot{};
    unsigned mask=0;
    std::array<ValueKey,2> values{};
};
std::array<Seen,8> seen{};
unsigned queueEpoch=0;
unsigned outcomeEpoch=0;

// One target per application. The native result calls death at 0x242d29,
// then the optional popup at 0x242df3. Hold only the confirmed latch and
// copied name until that result returns, even when it skips the popup.
struct ResultState {
    unsigned epoch=0,target=CharacterSlots,length=0;
    unsigned ally=CharacterSlots,command=0,hp=0;
    uintptr_t actor=0;
    std::array<uint8_t,NameBytes> name{};
};
ResultState result;

}
bool post(Packet& packet,unsigned epoch) {
    packet.episode=episode.load();
    if(packet.length && !captureFfx2Charset(packet.charset)) packet.length=0;
    const bool accepted=speechq::captureDomain(speechq::Ffx2BattleEventsDomain,packet,epoch);
    return accepted && packet.length!=0; // A diagnostic cannot consume a retriable queue line.
}
void unresolved(const Event& e,Observation kind,unsigned actor,unsigned id) {
    Packet p;p.kind=kind;p.actor=actor;p.id=id;
    post(p,e.epoch);
}
namespace {
void postKo(unsigned epoch,unsigned actor,const void* name,unsigned length) {
    Packet p;p.kind=Observation::Death;p.actor=actor;p.length=length;
    std::memcpy(p.text.data(),name,length);post(p,epoch);
}
bool running() {
    return ffx2MainStory() && read<uint8_t>(at(Ffx2Only::BattlePhase))==1;
}
}
// Keep both halves on the same native invocation. The actor address never
// crosses the worker boundary or survives the corresponding return.
uintptr_t beginAlly(Event& e,Observation kind) {
    if(!ffx2MainStory()) return 0;
    // The two AP callers also grant points after the running phase.
    if(kind!=Observation::Ap && read<uint8_t>(at(Ffx2Only::BattlePhase))!=1) return 0;
    const auto actor=character(e.args[0]);
    uint16_t id=0;
    if(!actor || !copy(actor+IdOffset,&id,sizeof id)) {unresolved(e,kind,e.args[0]);return 0;}
    if(id>>12) return 0;
    e.before[0]=actor;e.before[1]=episode.load();e.before[2]=id;
    return actor;
}
namespace {
uintptr_t sameAlly(const Event& e,Observation kind) {
    if(!e.before[0] || static_cast<unsigned>(e.before[1])!=episode.load() || !running()) return 0;
    const auto actor=character(e.args[0]);
    if(actor && actor==static_cast<uintptr_t>(e.before[0]) &&
       read<uint16_t>(actor+IdOffset,0xffff)==e.before[2]) return actor;
    unresolved(e,kind,e.args[0]);return 0;
}
void postActor(Packet& p,const Event& e,uintptr_t actor) {
    p.actor=e.args[0];
    if(actor) p.length=captureFfx2Encoded(actor+NameOffset,p.text.data(),NameBytes);
    post(p,e.epoch);
}
void captureLabel(Variable& label,uintptr_t table,unsigned id) {
    label.length=captureFfx2TableText(table,id,ffx2menu::TextNameField,
        label.text.data(),static_cast<unsigned>(label.text.size()));
}
bool readValues(unsigned slot,Seen& sample) {
    if(!sample.mask) return true;
    if(sample.mask&~3u) return false;
    const auto records=read<uintptr_t>(at(Ffx2Only::ValueRecords)+(slot+8)*4);
    if(records<0x10000 || records>UINTPTR_MAX-32) return false;
    for(unsigned i=0;i<sample.values.size();++i) {
        if(!(sample.mask&(1u<<i))) continue;
        const auto record=records+0x10*i;
        auto& key=sample.values[i];
        uint8_t type=0;
        if(!copy(record+1,&type,1) || !copy(record+4,&key.raw,sizeof key.raw)) return false;
        key.type=type;
    }
    return true;
}
bool copyVariables(const Seen& sample,Packet& packet) {
    for(unsigned i=0;i<sample.values.size();++i) {
        if(!(sample.mask&(1u<<i))) continue;
        const auto key=sample.values[i];
        auto& v=packet.variables[i];v.type=key.type;
        if(key.type==1) v.number=static_cast<int32_t>(key.raw);
        if(key.type==0) {
            v.length=captureFfx2Encoded(key.raw,v.text.data(),static_cast<unsigned>(v.text.size()));
            if(!v.length) return false;
        }
    }
    return true;
}
}
uintptr_t character(unsigned index) {
    if(index>=CharacterSlots) return 0;
    const auto base=read<uintptr_t>(at(Ffx2Only::BattleCharacters));
    return base>=0x10000 && base<=UINTPTR_MAX-(index+1)*CharacterStride?base+index*CharacterStride:0;
}
// Battle commands name items (0x2xxx, 0x61de70) and abilities (0x3xxx,
// 0x61dfc0) through the same kernel tables the menu lists use.
uintptr_t commandTable(unsigned id) {
    const auto category=id>>12;
    return category>=2 && category<=4?ffx2KernelTextTable(id):0;
}
void readyBefore(Event& e) {
    if(!beginAlly(e,Observation::Ready)) return;
    if(!copy(at(Ffx2Only::BattleReadyQueue),e.copied.data(),CharacterSlots*4)) {
        e.before[0]=0;unresolved(e,Observation::Ready,e.args[0]);
    }
}
void readyAfter(Event& e) {
    // 35d000 leaves the chosen slot in EAX, or 31 if full. Require the
    // actual FF-to-queued transition, not just entry to the routine.
    const auto actor=sameAlly(e,Observation::Ready);
    if(!actor || e.result>=CharacterSlots || (e.copied[e.result]&0xff)!=0xff) return;
    uint16_t entry=0;
    if(!copy(at(Ffx2Only::BattleReadyQueue)+4*e.result,&entry,sizeof entry)) {
        unresolved(e,Observation::Ready,e.args[0]);return;
    }
    if(entry!=(0x100u|e.args[0])) return;
    Packet p;p.kind=Observation::Ready;postActor(p,e,actor);
}
void actionBefore(Event& e) {
    e.before[0]=episode.load();
    if(result.epoch==e.epoch && (result.target!=CharacterSlots || result.actor)) {
        // Preserve an enclosing result if another application runs inside it.
        static_assert(sizeof(result)<=sizeof e.copied);
        std::memcpy(e.copied.data(),&result,sizeof result);
        e.copiedCount=sizeof result;
    }
    result={};
    // One application per target. 0xff is a periodic effect. Category 5
    // belongs to the job commit below, never the grid selection.
    const auto id=e.args[6];
    if(id==0xff || (id>>12)==5 || !running()) return;
    const auto actor=character(e.args[0]),target=character(e.args[2]);
    Packet p;p.kind=Observation::Action;p.id=id;p.target=e.args[2];
    if(!actor || !target || actor!=e.args[1] || target!=e.args[3]) {
        postActor(p,e,0);return;
    }
    // The item popup can contain nominal healing. Pair the ally's HP
    // with the popup inside this application only, never an earlier HUD.
    if(read<uint16_t>(target+IdOffset,0xffff)<0x1000 && copy(target+HpOffset,&result.hp,4)) {
        result.epoch=e.epoch;result.ally=p.target;result.command=id;result.actor=target;
    }
    captureLabel(p.variables[0],commandTable(id),id);
    auto& name=p.variables[1];
    name.length=captureFfx2Encoded(target+NameOffset,name.text.data(),NameBytes);
    postActor(p,e,actor);
}
void statusBefore(Event& e) {
    const auto actor=beginAlly(e,Observation::Status);
    if(!actor) return;
    uint8_t present=0;
    if(!copy(actor+0x1784,&present,sizeof present)) unresolved(e,Observation::Status,e.args[0]);
    if(!present) {e.before[0]=0;return;}
    if(!copy(actor+0x434,e.copied.data(),sizeof(EffectiveStatus))) {
        e.before[0]=0;unresolved(e,Observation::Status,e.args[0]);
    }
}
void statusAfter(Event& e) {
    const auto actor=sameAlly(e,Observation::Status);
    if(!actor) return;
    EffectiveStatus now;
    if(!copy(actor+0x434,&now,sizeof now)) {unresolved(e,Observation::Status,e.args[0]);return;}
    if(!std::memcmp(e.copied.data(),&now,sizeof now)) return;
    Packet p;p.kind=Observation::Status;p.newStatus=now;
    std::memcpy(&p.oldStatus,e.copied.data(),sizeof now);
    postActor(p,e,actor);
}
void dressBefore(Event& e) {
    const auto actor=beginAlly(e,Observation::Spherechange);
    if(actor) e.before[3]=read<uint16_t>(actor+0x86a,0xffff);
}
void dressAfter(Event& e) {
    const auto actor=sameAlly(e,Observation::Spherechange);
    if(!actor) return;
    const unsigned old=static_cast<unsigned>(e.before[3]),id=read<uint16_t>(actor+0x86a,0xffff);
    if(old<0x5000 || old>0x5021 || id<0x5000 || id>0x5021) {
        unresolved(e,Observation::Spherechange,e.args[0],id);return;
    }
    if(old==id) return;
    Packet p;p.kind=Observation::Spherechange;p.id=id;
    // 2408f4 already applied the character remap before staging +86e.
    captureLabel(p.variables[0],read<uintptr_t>(at(Ffx2Only::KernelDressphereText)),id);
    postActor(p,e,actor);
}
void messageTick(Event& e) {
    observeScan(e.epoch,running() && !rewardsActive());
    if(!ffx2MainStory()) return;
    if(queueEpoch!=e.epoch) {seen={};queueEpoch=e.epoch;}
    for(unsigned i=0;i<seen.size();++i) {
        Seen sample;
        auto& slot=sample.slot;
        if(!copy(at(Ffx2Only::BattleMessageQueue)+i*sizeof(slot),&slot,sizeof(slot))) continue;
        auto& previous=seen[i];
        if(!slot.active || !slot.text) {previous={};continue;}
        const auto& old=previous.slot;
        const bool held=old.active && old.text==slot.text && old.actor==slot.actor && slot.frames<=old.frames;
        if(held) {
            sample.mask=previous.mask;
            if(!readValues(i,sample)) continue;
            if(sample.values==previous.values) {previous.slot.frames=slot.frames;continue;}
        }
        // A new line supersedes the old countdown even when admission fails.
        previous={};
        Packet packet;
        packet.length=captureFfx2Encoded(slot.text,packet.text.data(),static_cast<unsigned>(packet.text.size()),sample.mask);
        if(!packet.length || !readValues(i,sample) || !copyVariables(sample,packet)) continue;
        if(post(packet,e.epoch)) previous=sample;
    }
}
void popup(Event& e) {
    if(!ffx2MainStory()) return;
    Packet p;p.kind=Observation::Popup;
    if(e.args[0]<0x10000 || e.args[0]>UINTPTR_MAX-sizeof(p.popup) ||
       !copy(e.args[0],&p.popup,sizeof(p.popup))) {unresolved(e,Observation::Popup,0xff);return;}
    p.target=p.popup.target;p.id=p.popup.command;
    if(!(p.popup.flags&3) && !p.popup.label) return;
    const auto actor=character(p.target);
    if(actor) p.length=captureFfx2Encoded(actor+NameOffset,p.text.data(),NameBytes);
    if((p.popup.flags&1) && p.popup.hp<0 && actor && actor==result.actor &&
       result.epoch==e.epoch && result.ally==p.target && result.command==p.id &&
       e.caller==address(0)+0x242df8 && e.parentRva==ffx2HookId(ffx2Rva(Ffx2Only::BattleApplyResult)) &&
       copy(actor+HpOffset,&p.afterHp,4)) p.beforeHp=result.hp;
    post(p,e.epoch);
}
void deathBefore(Event& e) {
    if(!ffx2MainStory()) return;
    const auto actor=character(e.args[1]);
    uint8_t used=0,latch=0;
    if(!actor || !copy(actor+0x13,&used,1) || !copy(actor+0x1787,&latch,1)) {
        unresolved(e,Observation::Death,e.args[1]);return;
    }
    if(!used || latch) return;
    e.before[0]=actor;e.before[1]=episode.load();
    e.copiedCount=captureFfx2Encoded(actor+NameOffset,reinterpret_cast<uint8_t*>(e.copied.data()),NameBytes);
}
void deathAfter(Event& e) {
    if(!e.before[0] || e.copiedCount>NameBytes || static_cast<unsigned>(e.before[1])!=episode.load()) return;
    const auto actor=character(e.args[1]);
    uint8_t latch=0;
    if(!actor || actor!=static_cast<uintptr_t>(e.before[0]) || !copy(actor+0x1787,&latch,1)) {
        unresolved(e,Observation::Death,e.args[1]);return;
    }
    if(latch!=1) return;
    if(e.caller==address(0)+0x242d2e && e.parentRva==ffx2HookId(ffx2Rva(Ffx2Only::BattleApplyResult))) {
        result.epoch=e.epoch;result.target=e.args[1];result.length=e.copiedCount;
        std::memcpy(result.name.data(),e.copied.data(),e.copiedCount);
        return;
    }
    postKo(e.epoch,e.args[1],e.copied.data(),e.copiedCount);
}
void actionAfter(Event& e) {
    const auto ko=result;result={};
    if(static_cast<unsigned>(e.before[0])!=episode.load()) return;
    if(e.copiedCount==sizeof result) std::memcpy(&result,e.copied.data(),sizeof result);
    if(ko.epoch==e.epoch && ko.target==e.args[2]) postKo(e.epoch,ko.target,ko.name.data(),ko.length);
}
// Input continues through the loss animation even after command and HUD
// callbacks stop. Only a successful BattleStart hook arms this observation.
void observeBattleOutcome(unsigned epoch) {
    if(outcomeEpoch!=epoch) return;
    const auto phase=read<uint8_t>(at(Ffx2Only::BattlePhase));
    if(phase<0x1c || phase>0x26 || !ffx2MainStory()) return;
    // 0x21e898 stores the result. Only defeat (1) with the ordinary
    // game-over path enabled commits the flag at 0x21e960.
    const auto outcome=at(Ffx2Only::BattleOutcome);
    if(read<uint8_t>(outcome)!=1 || read<uint8_t>(outcome+2)!=1) return;
    Packet p;p.kind=Observation::GameOver;p.episode=episode.load();
    if(speechq::captureDomain(speechq::Ffx2BattleEventsDomain,p,epoch)) outcomeEpoch=0;
}
void disarmBattleOutcome() {outcomeEpoch=0;}
void battleStart(Event& e) {
    if(!ffx2MainStory()) return;
    closeScan();
    ++episode;++combatReview;result={};seen={};resetMenuFocus();resetResults();outcomeEpoch=e.epoch;
}
}
#endif
