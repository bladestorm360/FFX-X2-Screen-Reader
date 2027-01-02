#if FFX2_SUPPORT
#include "ffx2_lm.hpp"
#include "ffx2_lm_text.hpp"
#include "ffx2_lm_grid.hpp"
#include "ffx2_lm_nodes.hpp"
#include "ffx2_lm_menu.hpp"
#include "ffx2_list_window.hpp"
#include "mod_state.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "log_capture.hpp"
#include "speech_domains.hpp"
#include "vitals_text.hpp"
#include <algorithm>
#include <cstring>

namespace ffx {
namespace {
using Key=Ffx2Only;
uintptr_t at(Key key) {return address(0)+ffx2Rva(key);}
bool installed=false;
unsigned floorEpoch=0,lastFloor=0;
uintptr_t lastDungeon=0; // Native owner only, used solely for identity.
uint32_t wornDress=0; // Native owner only: the dress whose HP last changed in a stats call.
std::atomic<unsigned> visit{1};
struct FloorLine {unsigned visit,raw; LmText text;};
void changeVisit() {
    ++visit;
    wornDress=0;
    lm::retireMenu();
    retireLmBrowser();
}
void observeVisit(uintptr_t root,unsigned epoch) {
    if(lastDungeon==root && floorEpoch==epoch) return;
    if(lastDungeon || root) changeVisit();
    floorEpoch=epoch;lastDungeon=root;lastFloor=0;
}
bool active(const Event& e) {
    return installed && modEnabled.load() && nativeGameThread() && nativeReaderResourcesReady() &&
        e.epoch==generation() && ffx2LastMission();
}
bool onVisit(const Event& e) {
    return active(e) && floorEpoch==e.epoch && lastDungeon && lmDungeon()==lastDungeon;
}
void floorWrite(Event& e) {
    if(!active(e)) return;
    const auto root=lmDungeon();
    // A floor write can precede the next input update on entry.
    observeVisit(root,e.epoch);
    if(!root) return;
    unsigned raw=0;
    if(!copy(at(Key::LmArgument),&raw,sizeof raw)) return;
    if(raw!=lastFloor) {changeVisit();lastFloor=raw;}
    // 0x5f726b scales the stored integer by 0.5. Table 8 holds floors 1-80
    // in records 1-80, secret floors in 81-100 and floors 1.5-79.5 in 101-179;
    // live F4.5 wrote raw 9 (recheck4). Secret floor raws are unproven.
    static unsigned submitted=0;
    const auto current=visit.load();
    if(submitted==current) return;
    FloorLine line{current,raw,{}};
    const unsigned record=lmFloorRecord(raw);
    const bool mapped=record!=0;
    const bool ready=mapped && line.text.capture(static_cast<uint16_t>(0x8000+record));
    if(speechq::captureDomain(speechq::Ffx2LmDomain,line,e.epoch) && (!mapped || ready)) submitted=current;
}

struct PopupLine {unsigned visit;LmText text;};
// Every caller of 0x5de7b0 is a one-shot action path that then opens panel 7
// through 0x5cc3f0 and plays a sound through 0x744330, so each call is one
// shown popup. Panel 7 still holds the previous dismissal at this point.
void beforePopup(Event& e) {
    if(!onVisit(e)) return;
    e.before[0]=visit.load();
    e.before[1]=read<uintptr_t>(at(Key::LmArgument));
}
void afterPopup(Event& e) {
    if(!onVisit(e) || unsigned(e.before[0])!=visit.load()) return;
    // 0x5dea8a publishes the same encoded pointer that 0x5de87d measures.
    const auto shown=read<uintptr_t>(at(Key::LmPopupShown));
    if(!shown || shown!=uintptr_t(e.before[1])) return;
    PopupLine line{visit.load(),{}};
    auto& text=line.text;
    text.size=captureFfx2Encoded(shown,text.bytes.data(),static_cast<unsigned>(text.bytes.size()));
    // Zero records a refused copy for preparation. One is an empty string.
    if(text.size && (text.size==1 || !captureFfx2Charset(text.charset))) return;
    speechq::captureDomain(speechq::Ffx2LmDomain,line,e.epoch);
}

struct Vitals {uint32_t uid,id; int level,hp,maximum;};
// While a dress is worn the HUD shows its HP (node +0x28, maximum +0x2c) and
// hits on the player name the dress UID. The head node keeps its own HP; the
// HUD returns to it when the dress is lost at 0 (probe 2026-12-22).
struct DressHp {uint32_t uid=0;int hp=0,maximum=0;};
constexpr unsigned DressLimit=8;
struct StatsView {Vitals player{};unsigned dresses=0;DressHp dress[DressLimit]{};};
static_assert(sizeof(StatsView)<=sizeof(Event::copied));
using lm::walkNodes;
using lm::MapObject;using lm::SlotCount;using lm::onGrid;using lm::offset;
bool statsView(StatsView& out) {
    bool found=false,valid=true;
    walkNodes([&](uintptr_t node,uint32_t uid,uint32_t id) {
        if(!found && id<=2) { // Same player predicate as 0x6006b0.
            auto& p=out.player;p.uid=uid;p.id=id;
            valid=copy(node+0x10,&p.level,3*sizeof(int)) && p.level>=1 && p.level<=99 &&
                p.maximum>0 && p.hp>=0 && p.hp<=p.maximum;
            found=true;
        } else if(((id>>12)&0xf)==5 && out.dresses<DressLimit) {
            auto& d=out.dress[out.dresses];d.uid=uid;
            if(copy(node+0x28,&d.hp,2*sizeof(int)) && d.maximum>0 && d.hp>=0 && d.hp<=d.maximum) ++out.dresses;
        }
        return valid;
    });
    return found && valid;
}
const DressHp* findDress(const StatsView& view,uint32_t uid) {
    for(unsigned i=0;i<view.dresses && i<DressLimit;++i) if(view.dress[i].uid==uid) return &view.dress[i];
    return nullptr;
}
// The HP pair the HUD shows before and after one stats call.
// Returns true when the worn dress left the list, which hands the HUD to the head.
bool hudVitals(const StatsView& old,const StatsView& now,Vitals& before,Vitals& after) {
    before=old.player;after=now.player;
    for(unsigned i=0;i<now.dresses && i<DressLimit;++i) {
        const auto* was=findDress(old,now.dress[i].uid);
        if(was && (was->hp!=now.dress[i].hp || was->maximum!=now.dress[i].maximum)) {wornDress=was->uid;break;}
    }
    if(!wornDress) return false;
    const auto* was=findDress(old,wornDress);
    const auto* is=findDress(now,wornDress);
    if(was) {before.hp=was->hp;before.maximum=was->maximum;}
    // A dress at 0 HP leaves the list after the stats call; the HUD shows the head.
    if(is && is->hp>0) {after.hp=is->hp;after.maximum=is->maximum;return false;}
    wornDress=0;return true;
}
// HP hits of one 0x5fb010 call, read from its result R ([0x1acc838]) after
// return: target blocks at R+0xf0, stride 0xe8, count R+0xec; hit j is the
// packed value and uid at +8j, hit count byte +0xc0. Empty hits have uid -1.
struct BattleHit {int value;uint8_t miss,player,critical,named;};
constexpr unsigned HitLimit=6;
// The attacker of a hit on the party: its name and map offset from the player.
// Map slot i holds the object with UID i (live, F5.5); the ID must match.
struct BattleView {unsigned hits=0;BattleHit hit[HitLimit]{};LmText name,attacker;MapObject player{},from{};};
bool mapSlot(uintptr_t root,uint32_t uid,MapObject& out) {
    int16_t xyz[3]{};uint16_t id=0;
    if(!root || uid>=SlotCount || root>UINTPTR_MAX-0x7770-SlotCount*0x40) return false;
    const auto slot=root+0x7770+uid*0x40+0x20;
    if(!copy(slot,xyz,sizeof xyz) || !copy(slot+6,&id,sizeof id)) return false;
    out={xyz[0],xyz[1],xyz[2],id,0,0};
    return onGrid(out);
}
void battleAttacker(const StatsView& view,uint32_t caster,BattleView& out) {
    uint32_t kind=0;
    if(caster==view.player.uid || findDress(view,caster) || !lm::findNode(caster,kind)) return;
    if(!mapSlot(lastDungeon,0,out.player) || out.player.id>2 || !mapSlot(lastDungeon,caster,out.from) ||
       out.from.id!=static_cast<uint16_t>(kind) || !out.attacker.capture(lm::labelId(static_cast<uint16_t>(kind))))
        out.attacker.size=0;
}
void battleView(const StatsView& view,uint32_t caster,BattleView& out) {
    const auto result=read<uintptr_t>(at(Key::LmResult));
    if(!result || result>UINTPTR_MAX-0x400) return;
    const auto blocks=std::min(read<uint32_t>(result+0xec),4u);
    uint32_t monster=~0u;
    for(unsigned b=0;b<blocks;++b) {
        const auto block=result+0xf0+b*0xe8;
        const unsigned count=std::min<unsigned>(read<uint8_t>(block+0xc0),0xc0/8);
        for(unsigned j=0;j<count && out.hits<HitLimit;++j) {
            uint32_t pair[2]{};
            if(!copy(block+8*j,pair,sizeof pair)) return;
            const auto hit=lm::unpackHit(pair[0],pair[1]);
            if(pair[1]==~0u || hit.kind) continue;
            auto& h=out.hit[out.hits++];
            h={hit.value,uint8_t(hit.miss!=0),uint8_t(pair[1]==view.player.uid || findDress(view,pair[1])),
               uint8_t(hit.critical),0};
            if(h.player) continue;
            if(monster==~0u) {
                uint32_t id=0;
                if(lm::findNode(pair[1],id) && id && out.name.capture(lm::labelId(static_cast<uint16_t>(id))))
                    monster=pair[1];
            }
            h.named=monster==pair[1];
        }
    }
    if(std::any_of(out.hit,out.hit+out.hits,[](const BattleHit& h){return h.player!=0;}))
        battleAttacker(view,caster,out);
}
std::wstring battleText(const BattleView& b) {
    std::wstring out;
    const auto name=b.name.decode();
    auto add=[&](const std::wstring& part) {if(!out.empty()) out+=L". ";out+=part;};
    const auto attacker=b.attacker.decode();
    bool located=attacker.empty();
    for(unsigned i=0;i<b.hits && i<HitLimit;++i) {
        const auto& h=b.hit[i];
        if(h.player && !located) {add(attacker+L", "+offset(b.player,b.from));located=true;}
        const auto who=h.named && !name.empty()?name+L" ":std::wstring();
        const auto amount=std::to_wstring(std::abs(h.value));
        if(h.miss) {add(h.player?L"Enemy missed":L"Miss");continue;}
        const std::wstring critical=h.critical?L"Critical, ":L"";
        if(h.player) add(critical+(h.value>=0?amount+L" damage taken":L"Recovered "+amount));
        else add(critical+who+(h.value>=0?amount+L" damage":L"recovers "+amount));
    }
    return out;
}
struct ObservedVitals {Vitals values{};unsigned levelSerial=0,hpSerial=0,epoch=0,visit=0;};
ObservedVitals accepted; // Native owner only. Nested stat writes can share one final value.
void beforeStats(Event& e) {
    StatsView old{};
    if(onVisit(e) && statsView(old)) {
        e.before[0]=visit.load();
        e.before[1]=accepted.levelSerial;
        e.before[2]=accepted.hpSerial;
        e.before[3]=0;
        std::memcpy(e.copied.data(),&old,sizeof old);e.copiedCount=sizeof old;
    }
}
enum StatsCall : uintptr_t {Level,Battle,HpWrite};
// 0x5fb010(A): A+8 is the caster UID.
void beforeBattle(Event& e) {
    beforeStats(e);e.before[3]=Battle;
    e.before[4]=static_cast<intptr_t>(e.args[0]?read<uint32_t>(e.args[0]+8,~0u):~0u);
}
// 0x6018b0(node, hp) writes every HP change, including the ones made after
// 0x5fb010 returns (recheck 2026-12-22). Only player and dress nodes matter.
void beforeHpWrite(Event& e) {
    if(!onVisit(e)) return;
    const auto id=read<uint32_t>(e.args[0]+8,~0u)&0xffff;
    if(id>2 && ((id>>12)&0xf)!=5) return;
    beforeStats(e);e.before[3]=HpWrite;
}
struct StatLine {unsigned visit; int level,hp,maximum; BattleView battle; bool dressLost=false;};
void afterStats(Event& e) {
    StatsView view{},previous{};
    if(e.copiedCount!=sizeof previous || !onVisit(e) ||
        unsigned(e.before[0])!=visit.load() || !statsView(view)) return;
    std::memcpy(&previous,e.copied.data(),sizeof previous);
    Vitals old{},now{};
    const bool dressLost=hudVitals(previous,view,old,now);
    if(old.uid!=now.uid || old.id!=now.id) return;
    // Compare only the parts actually announced by a nested call. An inner
    // heal can see an outer level change before that level has been spoken.
    if(e.epoch==accepted.epoch && accepted.visit==visit.load() &&
       accepted.values.uid==now.uid && accepted.values.id==now.id) {
        if(unsigned(e.before[1])!=accepted.levelSerial) old.level=accepted.values.level;
        if(unsigned(e.before[2])!=accepted.hpSerial) {
            old.hp=accepted.values.hp;old.maximum=accepted.values.maximum;
        }
    }
    // Steps regenerate HP through the writer; only losses speak there.
    if(e.before[3]==HpWrite && !dressLost && now.hp>=old.hp) return;
    StatLine line{visit.load(),old.level==now.level?0:now.level,
        old.hp==now.hp && old.maximum==now.maximum?-1:now.hp,now.maximum,{}};
    if(e.before[3]==Battle) battleView(view,static_cast<uint32_t>(e.before[4]),line.battle);
    line.dressLost=dressLost;
    if((line.level || line.hp>=0 || line.battle.hits || line.dressLost) && speechq::captureDomain(speechq::Ffx2LmDomain,line,e.epoch)) {
        accepted.values.uid=now.uid;accepted.values.id=now.id;accepted.epoch=e.epoch;accepted.visit=line.visit;
        if(line.level) {++accepted.levelSerial;accepted.values.level=now.level;}
        if(line.hp>=0) {++accepted.hpSerial;accepted.values.hp=now.hp;accepted.values.maximum=now.maximum;}
    }
}
// 0x5fe050(receiver, monster, type, ...) awards EXP after a kill; its only
// gameplay caller is the battle script (0x573182), after the enemy's HP has
// already reached 0 through 0x6018b0. This award owns the defeat wording
// and returns the EXP added, including zero.
struct KillLine {unsigned visit,uid;int exp;LmText name;};
static_assert(sizeof(KillLine)!=sizeof(FloorLine) && sizeof(KillLine)!=sizeof(PopupLine) &&
    sizeof(KillLine)!=sizeof(StatLine),"Last Mission payloads are told apart by size");
void afterExp(Event& e) {
    if(!onVisit(e)) return;
    const auto receiver=e.args[0],monster=e.args[1];
    const auto receiverId=read<uint32_t>(receiver+8,~0u),monsterId=read<uint32_t>(monster+8,~0u);
    if((receiverId&0xf000) || (monsterId&0xf000)!=0x1000) return;
    // One defeated enemy may award each party member; speak it once. A
    // monster spawned later reuses a freed node and its UID (live, F5), so a
    // second award to the same receiver marks a new kill.
    static unsigned lastVisit=0,lastUid=~0u,awarded=0;
    const auto uid=read<uint32_t>(monster+4,~0u);
    const unsigned receiverBit=1u<<(receiverId&31);
    if(lastVisit==visit.load() && lastUid==uid && !(awarded&receiverBit)) {awarded|=receiverBit;return;}
    KillLine line{visit.load(),uid,static_cast<int>(e.result),{}};
    line.name.capture(lm::labelId(static_cast<uint16_t>(monsterId)));
    if(speechq::captureDomain(speechq::Ffx2LmDomain,line,e.epoch)) {lastVisit=line.visit;lastUid=uid;awarded=receiverBit;}
}
// No native event marks a refused step. The movement script checks the
// player's own square through 0x5a0af0 every frame (return 0x1c3e12), which
// serves as the tick. The pad held word (word 0xd93a90: up 0x1000, right
// 0x2000, down 0x4000, left 0x8000; live, Up faces Z plus and Down Z minus)
// arms one cue per new press. It fires once the player faces that way
// without moving and the square ahead is solid (terrain 0x20 at dungeon
// +0xe0) or off the grid. A press that is released
// before the turn finishes still counts, as a tap turns the player.
constexpr unsigned FrameCheckReturn=0x1c3e12,WallCueFrames=30;
struct WallLine {unsigned visit;int16_t x,z;};
static_assert(sizeof(WallLine)!=sizeof(KillLine) && sizeof(WallLine)!=sizeof(FloorLine) &&
    sizeof(WallLine)!=sizeof(PopupLine) && sizeof(WallLine)!=sizeof(StatLine),"Last Mission payloads are told apart by size");
int pressedFacing(uint16_t held) {
    switch(held&0xf000) {
    case 0x1000: return 4;
    case 0x2000: return 2;
    case 0x4000: return 0;
    case 0x8000: return 6;
    default: return -1;
    }
}
void afterTerrainCheck(Event& e) {
    if(e.caller-address(0)!=FrameCheckReturn || !onVisit(e)) return;
    const auto root=lastDungeon;
    static unsigned armedVisit=0,frames=0;
    static int armedFacing=-1,lastPressed=-1;
    static int16_t startX=0,startZ=0;
    int16_t player[3]{},facing=-1;
    if(!copy(root+0x7770+0x20,player,sizeof player) || !copy(root+0x7770+0x28,&facing,sizeof facing)) return;
    const int pressed=pressedFacing(read<uint16_t>(at(Key::LmPadHeld)));
    if(pressed!=lastPressed && pressed>=0) {
        armedFacing=pressed;armedVisit=visit.load();frames=0;startX=player[0];startZ=player[2];
    }
    lastPressed=pressed;
    if(armedFacing<0) return;
    if(armedVisit!=visit.load() || player[0]!=startX || player[2]!=startZ || ++frames>WallCueFrames) {
        armedFacing=-1;return;
    }
    if(facing!=armedFacing) return;
    const int x=player[0]+(facing==2)-(facing==6),z=player[2]+(facing==4)-(facing==0);
    if(lm::onGrid(x,z) && read<uint8_t>(root+0xe0+unsigned(x)*64+unsigned(z))!=0x20) {armedFacing=-1;return;}
    armedFacing=-1;
    (void)speechq::captureDomain(speechq::Ffx2LmDomain,WallLine{armedVisit,player[0],player[2]},e.epoch);
}
void prepare(const speechq::Header& h,const std::wstring& bytes) {
    if(h.generation!=generation() || lm::prepareMenu(h,bytes)) return;
    std::wstring line;
    unsigned capturedVisit=0;
    if(bytes.size()*sizeof(wchar_t)==sizeof(FloorLine)) {
        FloorLine p;std::memcpy(&p,bytes.data(),sizeof p);
        capturedVisit=p.visit;
        if(p.visit!=visit.load()) return;
        line=p.text.decode();
        if(line.empty()) recordLog("FFX-2 Last Mission floor name unavailable raw=%u",p.raw);
    } else if(bytes.size()*sizeof(wchar_t)==sizeof(PopupLine)) {
        PopupLine p;std::memcpy(&p,bytes.data(),sizeof p);
        if(p.visit!=visit.load()) return;
        if(!p.text.size) {
            recordLog("FFX-2 Last Mission popup capture refused (unreadable or incomplete within %u bytes)",
                static_cast<unsigned>(p.text.bytes.size()));
            return;
        }
        capturedVisit=p.visit;
        line=p.text.decode();
    } else if(bytes.size()*sizeof(wchar_t)==sizeof(KillLine)) {
        KillLine p;std::memcpy(&p,bytes.data(),sizeof p);
        if(p.visit!=visit.load()) return;
        capturedVisit=p.visit;
        const auto name=p.name.decode();
        line=(name.empty()?std::wstring(L"Enemy"):name)+L" defeated";
        if(p.exp>0) line+=L". "+std::to_wstring(p.exp)+L" EXP";
    } else if(bytes.size()*sizeof(wchar_t)==sizeof(WallLine)) {
        WallLine p;std::memcpy(&p,bytes.data(),sizeof p);
        if(p.visit!=visit.load()) return;
        capturedVisit=p.visit;line=L"Wall";
    } else if(bytes.size()*sizeof(wchar_t)==sizeof(StatLine)) {
        StatLine p;std::memcpy(&p,bytes.data(),sizeof p);
        if(p.visit!=visit.load()) return;
        capturedVisit=p.visit;
        line=battleText(p.battle);
        if(p.dressLost) line+=line.empty()?L"Dress lost":L". Dress lost";
        const auto vitals=vitalChangeText(p.level,p.hp,p.maximum);
        if(!line.empty() && !vitals.empty()) line+=L". ";
        line+=vitals;
    }
    if(line.empty()) return;
    auto anchor=h;anchor.ticketSource=&visit;anchor.ticket=capturedVisit;
    speechq::emitOwned(std::move(line),anchor,"ffx2-last-mission");
}
}
unsigned lmFloorVisit() {return visit.load();}
uintptr_t lmDungeon() {
    const auto root=read<uintptr_t>(at(Key::LmDungeon));
    return root<=UINTPTR_MAX-0x10500?root:0;
}
void observeLmDungeon() {
    if(!installed || !nativeGameThread() || !nativeReaderResourcesReady()) return;
    observeVisit(ffx2LastMission()?lmDungeon():0,generation());
}
bool installFfx2LastMission() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    uint8_t floor[]={0xb8,0,0,0,0,0x99};
    const uint32_t relocated=static_cast<uint32_t>(at(Key::LmDungeon));
    std::memcpy(floor+1,&relocated,4);
    uint8_t message[6];lm::messageSignature(message);
    constexpr uint8_t BattleCode[]={0x55,0x8b,0xec,0x83,0xec,0x58};
    constexpr uint8_t LevelCode[]={0x55,0x8b,0xec,0x83,0xec,0x24};
    constexpr uint8_t HpCode[]={0x55,0x8b,0xec,0x56,0x8b,0x75};
    constexpr uint8_t ExpCode[]={0x55,0x8b,0xec,0x83,0xec,0x30};
    constexpr uint8_t TerrainCode[]={0x55,0x8b,0xec,0x8b,0x45,0x08,0x99,0x56};
    constexpr uint8_t PanelCode[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x8b,0x5d,0x08,0x56};
    const ffx2menu::InputHook hooks[]={
        {Key::LmFloorWrite,floor,sizeof floor,floorWrite,nullptr},
        {Key::LmBattle,BattleCode,sizeof BattleCode,beforeBattle,afterStats},
        {Key::LmLevel,LevelCode,sizeof LevelCode,beforeStats,afterStats},
        {Key::LmHpWrite,HpCode,sizeof HpCode,beforeHpWrite,afterStats},
        {Key::LmExp,ExpCode,sizeof ExpCode,nullptr,afterExp},
        {Key::PanelUpdate,PanelCode,sizeof PanelCode,lm::beforePanel,lm::afterPanel},
        {Key::LmMessage,message,sizeof message,lm::observe,nullptr},
        {Key::LmObjectText,lm::ObjectCode,sizeof lm::ObjectCode,lm::observe,nullptr},
        {Key::LmLookup,lm::LookupCode,sizeof lm::LookupCode,lm::observe,nullptr},
    };
    if(!ffx2menu::installInputHooks(hooks,speechq::Ffx2LmDomain,prepare,
                                   "FFX-2 Last Mission hooks refused: prologue mismatch at rva=%x")) return false;
    // Both optional listeners feed the same worker as the required group.
    const ffx2menu::InputHook popup[]={{Key::LmPopup,lm::PopupCode,sizeof lm::PopupCode,beforePopup,afterPopup}};
    if(!ffx2menu::attachInputHooks(popup,nullptr)) recordLog("FFX-2 Last Mission popup listener unavailable");
    const ffx2menu::InputHook terrain[]={{Key::LmTerrainCheck,TerrainCode,sizeof TerrainCode,nullptr,afterTerrainCheck}};
    if(!ffx2menu::attachInputHooks(terrain,nullptr)) recordLog("FFX-2 Last Mission wall cue unavailable");
    installLmBrowserWorker();
    installed=true;
    return true;
}
bool lmBrowserAvailable() {
    return installed && modEnabled.load() && nativeGameThread() && nativeReaderResourcesReady() &&
        ffx2LastMission() && lmDungeon()!=0;
}
}
#endif
