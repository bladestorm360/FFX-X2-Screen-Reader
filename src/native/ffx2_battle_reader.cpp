#if FFX2_SUPPORT
// Main-story command, target and battle Garment Grid focus.
// Native callbacks copy the displayed data. Preparation owns all formatting.
#include "ffx2_battle.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_battle_events.hpp"
#include "ffx2_panel.hpp"
#include "ffx2_table_text.hpp"
#include "x2_boot.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <cstring>

namespace ffx::ffx2battle {
namespace {
constexpr std::uint32_t NoMask=0;
CommandFocus focus;
bool turnPending=false;
unsigned focusEpoch=0;
std::uint32_t lastMask=NoMask;
unsigned targetEpoch=0;

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}

unsigned characterName(unsigned index,std::uint8_t* out) {
    const auto chr=character(index);
    return chr?captureFfx2Encoded(chr+NameOffset,out,NameBytes):0;
}
// The active battle grid owns these samples. Only the preparation worker
// remembers which heading it has delivered. A close retires queued nodes.
struct GridFocus {
    unsigned epoch=0,grid=64,character=3,equipped=0,node=32,dress=0;
    bool locked=false;
};
GridFocus lastGrid;
std::atomic<unsigned> gridVersion{0};
unsigned gridVisit=0,spokenVisit=0,spokenEpoch=0;
void prepareBattle(const speechq::Header& original,const std::wstring& owned) {
    Snapshot s;
    if(!speechq::ownedSnapshot(original,owned,s) || s.episode!=episode.load()) return;
    auto header=original;header.ticketSource=&episode;header.ticket=s.episode;
    if(s.actorBytes>s.actor.size() || s.nameBytes>s.name.size() || s.helpBytes>s.help.size() || s.targetCount>MaxTargets) return;
    if(s.kind==static_cast<unsigned>(Kind::Refused)) {
        const auto cost=s.cost.amount();
#ifdef FFX_DEV_UTILITIES
        static unsigned remaining=16;
        if(remaining) {
            --remaining;
            recordLog("FFX-2 refused command=%x MP=%u cost=%u",s.command,s.cost.mp,cost);
        }
#endif
        speechq::emitOwned(s.cost.mp<cost?L"Not enough MP.":L"Unavailable.",header,"ffx2-battle",false,true);
        return;
    }
    ffx2text::Charset charset;
    if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    if(s.unboundCommand!=~0u) recordLog("FFX-2 battle command id=%x has no kernel text",s.unboundCommand);
    if(s.kind==static_cast<std::uint32_t>(Kind::Command)) {
        // Trigger Happy uses 0b 33. If HD has no usable label, name the
        // logical control without guessing a keyboard binding.
        auto& shoulder=s.icons[ffx2text::fieldIconAction(0x33)];
        if(shoulder.back() || !shoulder[std::strspn(shoulder.data()," \t\r\n")])
            strcpy_s(shoulder.data(),shoulder.size(),"the right shoulder button");
        const auto command=commandSpeech(ffx2text::decode(s.actor.data(),s.actorBytes,charset),
            s.command==0xff?"Empty":ffx2text::decode(s.name.data(),s.nameBytes,charset),
            ffx2text::decode(s.help.data(),s.helpBytes,charset,nullptr,&s.icons),s.stock.available(),s.cost.amount());
        ffx2menu::emitFocus(command,s.automatic,header,"ffx2-battle");
        return;
    }
    std::wstring speech;
    if(s.kind==static_cast<std::uint32_t>(Kind::Target)) {
        std::vector<TargetText> targets;
        for(unsigned i=0;i<s.targetCount;++i) {
            const auto& t=s.targets[i];
            if(t.nameBytes>t.name.size()) return;
            targets.push_back({ffx2text::decode(t.name.data(),t.nameBytes,charset),t.ally!=0,t.hp,t.maxHp});
        }
        speech=targetSpeech(targets);
    }
    if(s.kind==static_cast<unsigned>(Kind::Grid)) {
        if(s.gridVersion!=gridVersion.load()) return;
        header.ticketSource=&gridVersion;header.ticket=s.gridVersion;
        const auto decode=[&](const auto& bytes,unsigned length) {
            return ffx2text::menuLine(ffx2text::decode(bytes.data(),length,charset));
        };
        std::vector<std::wstring> parts;
        if(s.gridVisit!=spokenVisit || header.generation!=spokenEpoch) {
            const auto heading=decode(s.name,s.nameBytes),equipped=decode(s.actor,s.actorBytes);
            if(heading.empty() || equipped.empty()) return;
            parts.push_back(heading);
            parts.push_back(L"Current dressphere: "+equipped);
        }
        if(s.node<32) {
            auto label=s.locked?std::wstring(L"Locked"):s.helpBytes?decode(s.help,s.helpBytes):std::wstring(L"Empty");
            if(label.empty()) return;
            parts.push_back(L"Node "+std::to_wstring(s.node+1));
            parts.push_back(label);
        }
        speech=join(parts,L". ");
        if(header.generation==generation() && s.gridVersion==gridVersion.load() && !speech.empty() &&
           speechq::emitOwned(speech,header,"ffx2-battle-grid",false,true)) {
            spokenVisit=s.gridVisit;spokenEpoch=header.generation;
        }
        return;
    }
    if(header.generation==generation() && !speech.empty())
        speechq::emitOwned(speech,header,"ffx2-battle",false,true);
}

bool capture(Snapshot& s,unsigned epoch) {
    s.episode=episode.load();
    s.charsetBytes=captureFfx2Charset(s.charset);
    return s.charsetBytes && ffx2menu::captureFocus(speechq::Ffx2BattleDomain,s,epoch);
}

void captureCost(Snapshot& s,uintptr_t table,unsigned index) {
    uintptr_t record=0,strings=0;
    if((s.command>>12)!=3 || !ffx2TableRecord(table,s.command,0x27,record,strings)) return;
    // +0x14 bit 28 selects HP instead. Keep unreadable costs out of speech.
    const auto actor=character(index);
    SkillCost cost;
    if(!actor || (read<unsigned>(record+0x14,~0u)&0x10000000) ||
       !copy(record+0x26,&cost.base,1) || !cost.base || !copy(record+0xe,&cost.category,1) ||
       !copy(actor+0x434,&cost.status,4) || !copy(actor+0x650,&cost.abilities,1) ||
       !copy(actor+0x654,&cost.passives,2)) return;
    if(s.kind==static_cast<unsigned>(Kind::Refused) && !read<uint8_t>(ffx2Address(Ffx2Only::BattleFreeCost),1))
        cost.mp=read<unsigned>(actor+MpOffset,~0u);
    s.cost=cost;
}

}
void commandOpen(Event& e) {
    if(!ffx2MainStory()) return;
    focusEpoch=e.epoch;turnPending=true;focus.reset();
}
void commandCheck(Event& e) {
    // The native validator also runs for automatic selection. Only these
    // confirm branches play the refusal sound (3) when validation fails.
    if(e.result || !ffx2MainStory()) return;
    switch(e.caller-address(0)) {
    case 0x35091a:case 0x3514c6:case 0x351dd7:case 0x351e8d:case 0x351f00:break;
    default:return;
    }
    if(e.args[0]!=read<uint16_t>(ffx2Address(Ffx2Only::BattleActor),0xffff) ||
       e.args[0]>=CharacterSlots || (e.args[1]>>12)!=3) return;
    Snapshot s;s.kind=static_cast<unsigned>(Kind::Refused);s.command=e.args[1];s.episode=episode.load();
    captureCost(s,commandTable(s.command),e.args[0]);
    speechq::captureDomain(speechq::Ffx2BattleDomain,s,e.epoch);
}

void commandHelp(Event& e) {
    if(!ffx2MainStory()) return;
    const unsigned id=static_cast<unsigned>(e.args[0]&0xffff);
    const auto actor=read<uint16_t>(ffx2Address(Ffx2Only::BattleActor),0xffff);
    if(focusEpoch!=e.epoch) {focusEpoch=e.epoch;turnPending=false;focus.reset();}
    const bool turn=turnPending;
    if(!turn && !focus.changed(id)) return;
    Snapshot s;s.kind=static_cast<std::uint32_t>(Kind::Command);s.command=id;
    if(turn) s.actorBytes=characterName(actor,s.actor.data());
    if(const auto table=id==0xff?0:commandTable(id)) {
        captureCost(s,table,actor);
        s.nameBytes=captureFfx2TableText(table,id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
        if(s.nameBytes) s.helpBytes=captureFfx2TableText(table,id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
        captureFfx2Icons(s.help.data(),s.helpBytes,s.icons);
        auto& stock=s.stock;
        if(s.nameBytes && (id>>12)==2 &&
           copy(ffx2Address(Ffx2Only::BattleItemIds),stock.ids.data(),sizeof stock.ids) &&
           copy(ffx2Address(Ffx2Only::BattleItemCounts),stock.counts.data(),sizeof stock.counts) &&
           copy(ffx2Address(Ffx2Only::BattleReservedItem),&stock.reserved,sizeof stock.reserved))
            stock.item=static_cast<uint16_t>(id);
    } else if(id!=0xff) s.unboundCommand=id;
    if((id==0xff || s.actorBytes || s.nameBytes || s.unboundCommand!=~0u) && capture(s,e.epoch)) {
        focus.changed(id);turnPending=false;
    } else focus.reset();
}

// Target selection began: forget the last mask so the first one speaks, and
// let the command line speak again when the menu comes back.
void targetInit(Event&) {lastMask=NoMask;focus.reset();}

void targetInput(Event& e) {
    if(!ffx2MainStory()) return;
    if(targetEpoch!=e.epoch) {targetEpoch=e.epoch;lastMask=NoMask;}
    const auto mask=read<std::uint32_t>(ffx2Address(Ffx2Only::BattleTargetMask),0);
    if(!mask) {lastMask=NoMask;return;}
    if(mask==lastMask) return;
    lastMask=NoMask;
    Snapshot s;s.kind=static_cast<std::uint32_t>(Kind::Target);
    std::array<unsigned,MaxTargets> indices{};
    const auto count=targetIndices(mask,indices);
    for(unsigned i=0;i<count;++i) {
        const auto index=indices[i];
        auto& t=s.targets[s.targetCount];
        const auto chr=character(index);
        if(!chr) continue;
        t.nameBytes=captureFfx2Encoded(chr+NameOffset,t.name.data(),NameBytes);
        if(!t.nameBytes) continue;
        std::uint16_t id=0;
        if(!copy(chr+IdOffset,&id,sizeof id)) continue;
        t.ally=(id>>12)==0;
        if(t.ally && (!copy(chr+HpOffset,&t.hp,sizeof t.hp) || !copy(chr+MaxHpOffset,&t.maxHp,sizeof t.maxHp))) continue;
        ++s.targetCount;
    }
    if(s.targetCount && capture(s,e.epoch)) lastMask=mask;
}

namespace {
bool gridInteractive() {
    return read<unsigned>(ffx2Address(Ffx2Only::BattleGridActive))==1 &&
           read<unsigned>(ffx2Address(Ffx2Only::BattleGridPhase))==1 && ffx2MainStory();
}
unsigned gridDressName(unsigned character,unsigned dress,uint8_t* out,unsigned capacity) {
    if(character>=3 || dress>0x21) return 0;
    const unsigned id=ffx2DressphereClassTextId(dress,character);
    if(id>=ffx2menu::DresspheresPerClass) return 0;
    return captureFfx2TableText(read<uintptr_t>(ffx2Address(Ffx2Only::KernelDressphereText)),
        id,ffx2menu::TextNameField,out,capacity);
}
}
void gridUpdate(Event&) {
    if(lastGrid.grid<64 && !gridInteractive()) {lastGrid={};++gridVersion;}
}
void gridTitle(Event& e) {
    // 0x1f5c09 pushes the grid ID only after the title's opening animation.
    if(e.caller!=address(0)+0x1f5c18 || !gridInteractive()) return;
    GridFocus next;
    next.epoch=e.epoch;next.grid=static_cast<unsigned>(e.args[2]);
    next.character=read<unsigned>(ffx2Address(Ffx2Only::BattleGridCharacter),3);
    next.equipped=read<unsigned>(ffx2Address(Ffx2Only::BattleGridDress),~0u);
    if(next.grid>=64 || next.character>=3 || next.equipped<0x5000 || next.equipped>0x5021) return;
    const auto panel=ffx2Address(Ffx2Only::BattleGridPanel);
    if(read<uint16_t>(panel+0xe,0xffff)!=next.grid) return;
    if(read<uint8_t>(ffx2Address(Ffx2Only::BattleGridSpecial),1)==0 &&
       read<uint8_t>(ffx2Address(Ffx2Only::BattleGridOverride),1)==0) {
        const unsigned node=read<uint16_t>(panel+8,32);
        int16_t type=0;
        if(node<32 && ffx2GridNodeType(next.grid,node,type)) {
            next.locked=type!=0; // 0x1f579f routes this node to the refusal sound.
            if(next.locked) next.node=node;
            else {
                const auto nodes=read<uintptr_t>(ffx2Address(Ffx2Only::GridNodes));
                const unsigned offset=32*next.grid+node;
                if(nodes && nodes<=UINTPTR_MAX-offset) {
                    next.dress=read<uint8_t>(nodes+offset,0xff);
                    if(next.dress<=0x21) next.node=node;
                }
            }
        }
    }
    const bool opening=next.epoch!=lastGrid.epoch || next.grid!=lastGrid.grid ||
        next.character!=lastGrid.character || next.equipped!=lastGrid.equipped;
    if(!opening && next.node==lastGrid.node && next.dress==lastGrid.dress && next.locked==lastGrid.locked) return;
    Snapshot s;s.kind=static_cast<unsigned>(Kind::Grid);
    s.nameBytes=captureFfx2TableText(read<uintptr_t>(ffx2Address(Ffx2Only::KernelGridText)),
        next.grid,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
    s.actorBytes=gridDressName(next.character,next.equipped&0xfff,s.actor.data(),static_cast<unsigned>(s.actor.size()));
    if(!s.nameBytes || !s.actorBytes) return;
    s.node=next.node;s.locked=next.locked;
    if(next.node<32 && next.dress) {
        s.helpBytes=gridDressName(next.character,next.dress,s.help.data(),static_cast<unsigned>(s.help.size()));
        if(!s.helpBytes) return;
    }
    s.gridVisit=gridVisit+opening;s.gridVersion=++gridVersion;
    if(capture(s,e.epoch)) {lastGrid=next;gridVisit=s.gridVisit;}
}

void resetMenuFocus() {
    focus.reset();turnPending=false;lastMask=NoMask;lastGrid={};++gridVersion;
}
void installBattleFocus() {
    speechq::registerDomain(speechq::Ffx2BattleDomain,prepareBattle,nullptr);
}
}
#endif
