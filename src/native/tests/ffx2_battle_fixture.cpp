// FFX-2 battle command menu and targets: pure speech rules, then the
// guarded hooks over synthetic memory. Names, help lines and the charset are
// synthetic stand-ins, never the game's.
#include "../ffx2_battle.hpp"
#include "../ffx2_battle_events.hpp"
#include "../ffx2_table_text.hpp"
#include "../ready_text.hpp"
#include "../x2_boot.hpp"
#include "../events.hpp"
#include "../profile.hpp"
#include "../speech_domains.hpp"
#include "../settings.hpp"
#include "ffx2_focus_output.hpp"
#include "../battle_reward_snapshot.hpp"
#include "../log_capture.hpp"
#include <cstdio>
#include <chrono>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {
int checks=0,failures=0;
bool nativeOwner=true,queueReady=true;
unsigned nativeOutputs=0,epoch=7,hooks=0;
std::map<uintptr_t,std::pair<ffx::Handler,ffx::Handler>> installed;
std::map<unsigned,ffx::speechq::DomainHandler> receivers;
struct Pending {unsigned domain;ffx::speechq::Header header;std::wstring bytes;};
std::vector<Pending> packets;
std::wstring spoken;
std::vector<std::wstring> emitted;
ffx::speechq::Header emittedHeader{};
using Clock=std::chrono::steady_clock;
Clock::time_point firstOutput;
bool interrupted=false;
std::vector<ffx::BattleRewardSnapshot> presentedRewards;
unsigned reviewCloses=0,reviewControls=0;
bool acceptRewards=true;
uintptr_t refuseHook=0;
unsigned popupLogs=0,lastPopupLog=0;
unsigned unresolved=0;
struct Binding {void(*press)(bool);bool(*available)();};
std::map<unsigned,Binding> reviewKeys;
std::map<uintptr_t,std::vector<unsigned char>> memory;
void check(bool ok,const char* name) {++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s [%ls]\n",name,spoken.c_str());}}
bool registered() {return !receivers.empty();}
void captureTestLog(const ffx::LogCapture& packet) noexcept {
    check(!nativeOwner,"battle diagnostics deferred to worker");
    if(std::strstr(packet.format.data(),"FFX-2 battle unresolved")) ++unresolved;
    constexpr char Prefix[]="FFX-2 battle popup label=";
    if(std::strncmp(packet.format.data(),Prefix,sizeof Prefix-1)==0) {
        ++popupLogs;lastPopupLog=static_cast<unsigned>(packet.arguments[0].bits);
    }
}
template<class T> void put(uintptr_t at,T value) {
    auto& bytes=memory[at];bytes.resize(sizeof value);std::memcpy(bytes.data(),&value,sizeof value);
}
void putBytes(uintptr_t at,const unsigned char* bytes,size_t count) {
    memory[at]=std::vector<unsigned char>(bytes,bytes+count);
}
}
namespace ffx {
uintptr_t address(unsigned rva) {return 0x400000+profileRva(rva);}
unsigned generation(){return epoch;}
bool copy(uintptr_t source,void* out,size_t count) {
    check(nativeOwner,"worker never reads game memory");
    for(const auto& entry:memory) if(source>=entry.first && source-entry.first<=entry.second.size() &&
        count<=entry.second.size()-(source-entry.first)) {
        std::memcpy(out,entry.second.data()+source-entry.first,count);return true;
    }
    return false;
}
bool hookAddress(uintptr_t target,unsigned,Handler before,Handler after){
    if(target==refuseHook) return false;
    ++hooks;installed[target]={before,after};return true;
}
bool attachHook(const HookRequest& request,HookListener& added){
    if(!hookAddress(request.target,request.id,request.enter,request.leave)) return false;
    added={request.target,0};return true;
}
bool withdrawHook(HookListener listener){
    if(!installed.erase(listener.target)) return false;
    --hooks;return true;
}
void hotkeyWhen(unsigned key,void(*press)(bool),bool(*available)()) {reviewKeys[key]={press,available};}
void hotkeyChordWhen(unsigned key,bool shift,void(*press)(bool),bool(*available)(),bool) {
    reviewKeys[key|(shift?0x10000u:0)]={press,available};
}
bool outputAt(const std::wstring&,bool,const char*,unsigned){++nativeOutputs;return true;}
void formatLogCapture(LogCapture&,char*,size_t){}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){
    check(domain==Ffx2BattleDomain || domain==Ffx2BattleEventsDomain || domain==Ffx2BattlePartyDomain || domain==Ffx2BattleResultsDomain,"battle worker domain");
    receivers[domain]=fn;
}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current) {
    check(nativeOwner,"snapshot enqueued by native owner");
    check(domain==Ffx2BattleDomain || domain==Ffx2BattleEventsDomain || domain==Ffx2BattlePartyDomain || domain==Ffx2BattleResultsDomain,"battle snapshot domain");
    if(domain==Ffx2BattleResultsDomain) {
        if(!acceptRewards) return false;
        BattleRewardSnapshot rewards;std::memcpy(&rewards,data,sizeof rewards);
        presentedRewards.push_back(rewards);
        return true;
    }
    if(!queueReady) return false;
    Header header{};header.generation=current;
    packets.push_back({domain,header,std::wstring(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t))});
    return true;
}
bool emitOwned(std::wstring text,const Header& header,const char*,bool,bool interrupt) {
    if(emitted.empty()) firstOutput=Clock::now();
    emittedHeader=header;
    check(!nativeOwner,"speech assembled on preparation worker");spoken=std::move(text);emitted.push_back(spoken);interrupted=interrupt;return true;
}
}
void closeBattleReview(){++reviewCloses;}
void installOwnedBattleReview(bool(*)()){++reviewControls;}
BattleStatusTicket beginOwnedBattleReview(){return {1,{epoch,1}};}
void presentOwnedBattleReview(const BattleStatusTicket&,const speechq::Header&,
                              std::vector<std::wstring>,unsigned,bool) {}
std::wstring join(const std::vector<std::wstring>& parts,const wchar_t* separator) {
    std::wstring result;
    for(const auto& part:parts) if(!part.empty()) {
        if(!result.empty()) result+=separator;
        result+=part;
    }
    return result;
}
}

namespace {
using namespace ffx;
using namespace ffx::ffx2battle;
uintptr_t battleAddress(Ffx2Only site) {return ffx::address(0)+ffx2Rva(site);}

void pureChecks() {
    std::array<unsigned,MaxTargets> indices{};
    check(targetIndices(0,indices)==0,"empty mask has no targets");
    check(targetIndices(0x5,indices)==2 && indices[0]==0 && indices[1]==2,"mask bits become indices, lowest first");
    check(targetIndices(0x80000000u,indices)==0,"bit 31 is not a character");
    check(targetIndices(0x7fffffffu,indices)==MaxTargets,"targets capped");
    CommandFocus f;
    check(f.changed(0x3000) && !f.changed(0x3000) && f.changed(0x3001),"focus speaks on change only");
    f.reset();check(f.changed(0x3001),"reset re-speaks the same command");
    check(commandSpeech("Yuna","Attack","Attacks one enemy.").full()==L"Yuna. Attack. Attacks one enemy.","turn line");
    check(commandSpeech("","Attack"," ").full()==L"Attack","blank help left out");
    check(commandSpeech("Rikku","","").full()==L"Rikku","actor alone without a command name");
    check(commandSpeech("","","Help.").full().empty(),"no name and no actor is silent");
    check(targetSpeech({{"Yuna",true,120,340}})==L"Yuna: HP 120/340","ally with HP");
    check(targetSpeech({{"Goon",false,999,999}})==L"Goon","enemy HP not spoken");
    check(targetSpeech({{"Goon",false},{"",false},{"Thug",false}})==L"Goon, Thug","group joined, nameless skipped");
}

// Fixture literals are already X-2 RVAs. Reader callbacks must still pass
// through the production profile guard when resolving an address.
uintptr_t address(unsigned rva) {return ffx::address(0)+rva;}

// 74 one-byte glyphs then 118 two-byte glyphs: the measured 310-byte,
// 192-glyph shape. Encoded byte = 0x30 + glyph index.
const std::string Ascii=" .:,'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?-()/&";
std::vector<unsigned char> charset() {
    std::vector<unsigned char> bytes(Ascii.begin(),Ascii.end());
    for(unsigned i=0;i<118;++i) {bytes.push_back(0xc3);bytes.push_back(0xa9);}
    return bytes;
}
std::vector<unsigned char> encode(const std::string& text) {
    std::vector<unsigned char> out;
    for(char c:text) {
        if(c=='\x1c') {out.push_back(0x0b);out.push_back(0x33);}
        else out.push_back(static_cast<unsigned char>(0x30+Ascii.find(c)));
    }
    out.push_back(0);return out;
}
// One-range kernel table: header {ranges, ..., last, stride, strings, records}.
std::vector<unsigned char> kernelTable(unsigned last,unsigned stride,const std::map<unsigned,std::pair<std::string,std::string>>& entries) {
    const std::uint32_t records=0x20,strings=(last+1)*stride;
    std::vector<unsigned char> table(records+strings,0);
    const std::uint32_t header[]={1,0,0,0,last,stride,strings,records};
    std::memcpy(table.data(),header,sizeof header);
    std::vector<unsigned char> text;
    auto add=[&](const std::string& s){const auto at=static_cast<std::uint16_t>(text.size());auto e=encode(s);text.insert(text.end(),e.begin(),e.end());return at;};
    for(const auto& [id,pair]:entries) {
        const auto name=add(pair.first),help=add(pair.second);
        std::memcpy(table.data()+records+(id&0xfff)*stride,&name,2);std::memcpy(table.data()+records+(id&0xfff)*stride+4,&help,2);
    }
    table.insert(table.end(),text.begin(),text.end());
    return table;
}
uintptr_t at(Ffx2Only key) {return address(ffx2Rva(key));}
constexpr uintptr_t ItemText=0x2000000,AbilityText=0x2100000,Characters=0x3000000;
uintptr_t chr(unsigned index) {return Characters+index*CharacterStride;}
void setCharacter(unsigned index,std::uint16_t id,const std::string& name,std::uint32_t hp,std::uint32_t maxHp) {
    put(chr(index)+IdOffset,id);
    auto e=encode(name);memory[chr(index)+NameOffset]=e;
    put(chr(index)+HpOffset,hp);put(chr(index)+MaxHpOffset,maxHp);
}
void setupMemory() {
    memory[address(0x35d000)]={0x55,0x8b,0xec,0xe8,0x38,0xae,0xea,0xff,0x83,0xf8,1,0x75,0x27};
    memory[address(0x2428e0)]={0x55,0x8b,0xec,0x83,0xec,0x68,0xa1};
    memory[address(0x236c70)]={0x55,0x8b,0xec,0x83,0xec,0x20,0x53,0x8b,0x5d,8,0x56,0x57};
    memory[address(0x221ed0)]={0x55,0x8b,0xec,0x0f,0xb6,0x45,8,0x50,0xe8,0x43,0xf5,0xfe,0xff};
    memory[address(0x235590)]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0x8b,0x7d,8,0x81,0xe7,0xff,0,0,0};
    memory[address(0x359b90)]={0x55,0x8b,0xec,0x51,0x56,0x8b,0x75,0x0c,0x81,0xfe,0xff,0,0,0};
    memory[battleAddress(Ffx2Only::BattleCommandOpen)]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08};
    memory[battleAddress(Ffx2Only::BattleCommandHelp)]={0x55,0x8b,0xec,0x51,0x56,0x68,0x00,0x01,0x00,0x00};
    memory[battleAddress(Ffx2Only::BattleTargetInit)]={0x55,0x8b,0xec,0x66,0x8b,0x45,0x08};
    memory[battleAddress(Ffx2Only::BattleTargetInput)]={0x55,0x8b,0xec,0x83,0xec,0x08,0x80,0x3d};
    memory[battleAddress(Ffx2Only::BattleGridTitle)]={0x55,0x8b,0xec,0x83,0xec,0x08,0x56,0x57};
    memory[battleAddress(Ffx2Only::BattleGridTick)]={0x83,0x3d,0x00,0x60,0xdf,0x00,0x00};
    memory[battleAddress(Ffx2Only::BattleHudFrame)]={0x55,0x8b,0xec,0x83,0xec,0x08,0x83,0x3d,0x20,0x59,0x1b,0x01,0};
    memory[battleAddress(Ffx2Only::BattleHudRow)]={0x55,0x8b,0xec,0x83,0xec,0x14,0x53,0x56,0x8b,0x75,8,0x69,0xf6,0x1c,1,0,0};
    memory[battleAddress(Ffx2Only::BattleHudGauge)]={0x55,0x8b,0xec,0xff,0x75,0x1c,0xd9,0x45,0x18,0x83,0xec,8};
    // Static hook bytes from the reported x86 layouts; the tick absolute
    // operand is checked separately against BattleMessageQueue.
    const unsigned char messageTick[]={0x8a,0x15,0xe0,0x7b,0x1b,0x01,0x84,0xd2,0x74,0x1f};
    const unsigned char popup[]={0x55,0x8b,0xec,0x83,0xec,0x2c,0xa1,0,0,0,0};
    const unsigned char death[]={0x55,0x8b,0xec,0x83,0xec,0x10,0x53,0x56,0x57,0xff,0x75,0x08,0x33,0xdb};
    const unsigned char start[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x8b,0x5d,0x08,0x56,0x57,0x85,0xdb,0x75,0x0e};
    const unsigned char resultsOpen[]={0x55,0x8b,0xec,0x83,0xec,0x14,0xc6,0x05,0,0,0,0,0};
    const unsigned char resultsUpdate[]={0x53,0x56,0x57,0xe8,0xa8,0xae,0x00,0x00,0xe8,0xc3,0xae,0x00,0x00};
    putBytes(battleAddress(Ffx2Only::BattleMessageTick),messageTick,sizeof messageTick);
    putBytes(battleAddress(Ffx2Only::BattlePopup),popup,sizeof popup);
    putBytes(battleAddress(Ffx2Only::BattleDeath),death,sizeof death);
    putBytes(battleAddress(Ffx2Only::BattleStart),start,sizeof start);
    putBytes(battleAddress(Ffx2Only::BattleResultsOpen),resultsOpen,sizeof resultsOpen);
    putBytes(battleAddress(Ffx2Only::BattleResultsUpdate),resultsUpdate,sizeof resultsUpdate);
    memory[battleAddress(Ffx2Only::BattleMessageQueue)].assign(8*0x10,0);
    put(battleAddress(Ffx2Only::BattleResultsState),0u);
    memory[battleAddress(Ffx2Only::BattleRewards)].assign(0x1c8,0);
    put(battleAddress(Ffx2Only::StoryMode),0u);
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{0});
    memory[ItemText]=kernelTable(0x10,0x14,{{0x2000,{"Potion","Restores HP."}}});
    put(battleAddress(Ffx2Only::KernelItemText),static_cast<std::uint32_t>(ItemText));
    memory[AbilityText]=kernelTable(0x20,0x18,{{0x3000,{"Attack","Attacks one enemy."}},{0x3001,{"Item",""}}});
    put(battleAddress(Ffx2Only::KernelAbilityText),static_cast<std::uint32_t>(AbilityText));
    put(battleAddress(Ffx2Only::BattleCharacters),static_cast<std::uint32_t>(Characters));
    setCharacter(0,0,"Yuna",120,340);setCharacter(1,1,"Rikku",95,300);setCharacter(0x14,2,"Paine",200,410);
    setCharacter(0x10,0x1001,"Goon",600,600);setCharacter(0x18,0x1002,"Thug",500,500);
    put(chr(0x10)+0x13,uint8_t{1});put(chr(0x10)+0x1787,uint8_t{0});
    put(battleAddress(Ffx2Only::BattleActor),std::uint16_t{1});
    put(battleAddress(Ffx2Only::BattleTargetMask),0u);
    memory[0x600000]=charset();put(battleAddress(Ffx2Only::Charset),0x600000u);
}

void call(Ffx2Only key,uintptr_t arg0=0,uintptr_t arg1=0) {
    const auto& hook=installed[battleAddress(key)];
    Event e;e.epoch=epoch;e.args[0]=arg0;e.args[1]=arg1;
    if(hook.first) hook.first(e);
    if(hook.second) hook.second(e);
}
void callGridTitle(unsigned grid,uintptr_t caller=0) {
    const auto& hook=installed[battleAddress(Ffx2Only::BattleGridTitle)];
    Event e;e.epoch=epoch;e.caller=caller;e.args[2]=grid;
    if(hook.first) hook.first(e);
    if(hook.second) hook.second(e);
}
std::wstring drain() {
    spoken.clear();emitted.clear();nativeOwner=false;
    for(auto& entry:packets) {
        const auto receiver=receivers.find(entry.domain);
        if(receiver!=receivers.end() && receiver->second) receiver->second(entry.header,entry.bytes);
    }
    packets.clear();
    nativeOwner=true;
    return spoken;
}
std::wstring help(unsigned id) {call(Ffx2Only::BattleCommandHelp,id);return drain();}
std::wstring target(std::uint32_t mask) {put(battleAddress(Ffx2Only::BattleTargetMask),mask);call(Ffx2Only::BattleTargetInput);return drain();}

void commandChecks() {
    call(Ffx2Only::BattleCommandOpen,0x11b6aec);
    check(help(0x3000)==L"Rikku. Attack" && speechq::repeatLine==L"Rikku. Attack. Attacks one enemy.",
        "Autodetail Off preserves turn owner and command and retains help for repeat");
    setSetting(Setting::AutoDetail,1);
    call(Ffx2Only::BattleCommandOpen,0x11b6aec);
    check(help(0x3000)==L"Rikku. Attack. Attacks one enemy.","menu open speaks the actor, then the command");
    check(nativeOutputs==0 && interrupted,"hook emits nothing itself; commands interrupt");
    check(help(0x3000).empty(),"every-tick help call stays silent on the same command");
    check(help(0x3001)==L"Item","move speaks the command; empty help left out");
    check(help(0x2000)==L"Potion. Restores HP.","item list entry");
    check(help(0x4000).empty(),"command without kernel text stays silent");
    call(Ffx2Only::BattleCommandOpen,0x11b6aec);
    check(help(0x2000)==L"Rikku. Potion. Restores HP.","next turn re-speaks actor and command");
    put(battleAddress(Ffx2Only::BattleActor),std::uint16_t{0x40});call(Ffx2Only::BattleCommandOpen,0x11b6aec);
    check(help(0x3000)==L"Attack. Attacks one enemy.","actor index past the characters is left out");
    put(battleAddress(Ffx2Only::BattleActor),std::uint16_t{0});
    call(Ffx2Only::BattleCommandOpen,0x11b6aec);
    check(help(0x5022)==L"Yuna","turn with an unnamed command still speaks the actor");
    put(battleAddress(Ffx2Only::StoryMode),1u);call(Ffx2Only::BattleCommandOpen,0x11b6aec);
    check(help(0x3000).empty(),"other story mode stays silent");put(battleAddress(Ffx2Only::StoryMode),0u);
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{1});call(Ffx2Only::BattleCommandOpen,0x11b6aec);
    check(help(0x3000).empty(),"Last Mission with story mode zero has no main-story turn cue");
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{0});
    put(battleAddress(Ffx2Only::Charset),0u);check(help(0x3001).empty(),"missing charset stays silent");put(battleAddress(Ffx2Only::Charset),0x600000u);
    call(Ffx2Only::BattleCommandHelp,0x2000);++epoch;check(drain().empty(),"retired observation stays silent");
}

#include "ffx2_battle_command_checks.inc"

void targetChecks() {
    help(0x3000);
    call(Ffx2Only::BattleTargetInit,1,0x3000);
    check(target(0).empty(),"cleared mask stays silent");
    check(target(1u<<0x10)==L"Goon","enemy target speaks its name only");
    check(target(1u<<0x10).empty(),"unchanged mask stays silent");
    check(target(1u<<0x18)==L"Thug","target move");
    check(target((1u<<0x10)|(1u<<0x18))==L"Goon, Thug","all enemies");
    check(target(1u<<1)==L"Rikku: HP 95/300","ally target speaks HP");
    check(target(1u<<0x14)==L"Paine: HP 200/410","party slot 0x14 is an ally");
    check(target((1u<<1)|(1u<<5))==L"Rikku: HP 95/300","unnamed slot skipped");
    call(Ffx2Only::BattleTargetInit,1,0x3000);
    check(target((1u<<1)|(1u<<5))==L"Rikku: HP 95/300","new selection re-speaks the same mask");
    check(help(0x3000)==L"Attack. Attacks one enemy.","back in the menu the command speaks again");
    put(battleAddress(Ffx2Only::StoryMode),1u);check(target(1u<<0x18).empty(),"other story mode stays silent");put(battleAddress(Ffx2Only::StoryMode),0u);
    put(battleAddress(Ffx2Only::BattleCharacters),0u);check(target(1u<<0).empty(),"missing character table stays silent");
}

void potionChecks() {
    put(battleAddress(Ffx2Only::BattleCharacters),static_cast<std::uint32_t>(Characters));
    call(Ffx2Only::BattleTargetInit,1,0x2000);
    put(battleAddress(Ffx2Only::Charset),0u);
    check(target(1u<<1).empty(),"Potion waits for a readable ally snapshot");
    put(battleAddress(Ffx2Only::Charset),0x600000u);
    check(target(1u<<1)==L"Rikku: HP 95/300","same first Potion target speaks when charset becomes ready");
    check(target(1u<<1).empty(),"idle Potion target only speaks once");
    check(target(1u<<0x14)==L"Paine: HP 200/410","next Potion ally");
    check(target(1u<<1)==L"Rikku: HP 95/300","previous Potion ally");
    check(help(0x2000)==L"Potion. Restores HP.","cancel returns to item focus");
    call(Ffx2Only::BattleTargetInit,1,0x2000);
    put(battleAddress(Ffx2Only::BattleCharacters),0u);
    check(target(1u<<0).empty(),"missing first ally record stays silent");
    put(battleAddress(Ffx2Only::BattleCharacters),static_cast<std::uint32_t>(Characters));
    check(target(1u<<0)==L"Yuna: HP 120/340","first ally recovers before any movement");
    queueReady=false;
    check(target(1u<<1).empty(),"busy queue misses one sample");
    queueReady=true;
    check(target(1u<<1)==L"Rikku: HP 95/300","busy queue recovers at the same focus");
    memory.erase(chr(0x14)+MaxHpOffset);
    check(target(1u<<0x14).empty(),"unreadable maximum HP cannot become a spoken zero");
    put(chr(0x14)+MaxHpOffset,410u);
    check(target(1u<<0x14)==L"Paine: HP 200/410","late maximum HP re-enables the same ally");
    check(target(1u<<31).empty(),"out-of-range mask stays silent");
}

constexpr uintptr_t GridNodeBytes=0x3100000,GridResource=0x3200000,
    GridBlock=0x3300000,GridTitleText=0x3400000,DressphereNameText=0x3500000;
void gridMemory() {
    put(battleAddress(Ffx2Only::BattleGridActive),1u);put(battleAddress(Ffx2Only::BattleGridPhase),1u);
    put(battleAddress(Ffx2Only::BattleGridCharacter),uint32_t{0});put(battleAddress(Ffx2Only::BattleGridDress),uint32_t{0x5004});
    auto& panel=memory[battleAddress(Ffx2Only::BattleGridPanel)];panel.assign(0x20,0);
    const std::int16_t node=0;std::memcpy(panel.data()+8,&node,sizeof node);
    const std::uint16_t grid=1;std::memcpy(panel.data()+0xe,&grid,sizeof grid);
    memory[GridNodeBytes].assign(64,0);
    memory[GridNodeBytes][32]=4; // Gunner
    memory[GridNodeBytes][33]=5; // locked
    memory[GridNodeBytes][34]=0; // empty
    memory[GridNodeBytes][35]=9; // remapped dressphere
    put(battleAddress(Ffx2Only::GridNodes),static_cast<std::uint32_t>(GridNodeBytes));
    memory[GridResource].assign(0x28,0);
    const std::uint32_t blockOffset=0x80;std::memcpy(memory[GridResource].data()+0x24,&blockOffset,4);
    put(GridResource+blockOffset,static_cast<std::uint32_t>(GridBlock));
    memory[GridBlock].assign(4+32*32,0);const std::uint32_t count=32;
    std::memcpy(memory[GridBlock].data(),&count,4);
    const std::int16_t locked=1;std::memcpy(memory[GridBlock].data()+4+32*1,&locked,2);
    memory[battleAddress(Ffx2Only::GridResources)].assign(64*4,0);
    const auto resource=static_cast<std::uint32_t>(GridResource);
    std::memcpy(memory[battleAddress(Ffx2Only::GridResources)].data()+4,&resource,4);
    memory[GridTitleText]=kernelTable(63,8,{{1,{"First Steps",""}}});
    put(battleAddress(Ffx2Only::KernelGridText),static_cast<std::uint32_t>(GridTitleText));
    memory[DressphereNameText]=kernelTable(0x40,8,{{4,{"Gunner",""}},{0x1a,{"Dark Knight",""}}});
    put(battleAddress(Ffx2Only::KernelDressphereText),static_cast<std::uint32_t>(DressphereNameText));
    auto& remap=memory[battleAddress(Ffx2Only::DressphereTextRemap)];remap.assign(0x40*3*2,0);
    for(unsigned id=0;id<0x40;++id) for(unsigned character=0;character<3;++character) {
        const std::uint16_t value=static_cast<std::uint16_t>(0x5000|id);
        std::memcpy(remap.data()+(id*3+character)*2,&value,2);
    }
    const std::uint16_t mapped=0x501a;std::memcpy(remap.data()+(9*3)*2,&mapped,2);
    memory[battleAddress(Ffx2Only::BattleGridSpecial)]={0};memory[battleAddress(Ffx2Only::BattleGridOverride)]={0};
}
void gridChecks() {
    gridMemory();
    callGridTitle(1);call(Ffx2Only::BattleGridTick);
    check(drain().empty(),"unqualified grid-title caller does not produce speech");
    callGridTitle(1,address(0x1f5c18));call(Ffx2Only::BattleGridTick);
    check(drain()==L"First Steps. Current dressphere: Gunner. Node 1. Gunner","opening battle grid speaks its name, current dressphere and focused node");
    callGridTitle(1,address(0x1f5c18));check(drain().empty(),"idle grid tick stays silent");
    const std::int16_t second=1;std::memcpy(memory[battleAddress(Ffx2Only::BattleGridPanel)].data()+8,&second,2);
    callGridTitle(1,address(0x1f5c18));check(drain()==L"Node 2. Locked","locked node is announced without inventing a dressphere");
    const std::int16_t third=2;std::memcpy(memory[battleAddress(Ffx2Only::BattleGridPanel)].data()+8,&third,2);
    callGridTitle(1,address(0x1f5c18));check(drain()==L"Node 3. Empty","empty node is announced");
    const std::int16_t fourth=3;std::memcpy(memory[battleAddress(Ffx2Only::BattleGridPanel)].data()+8,&fourth,2);
    callGridTitle(1,address(0x1f5c18));check(drain()==L"Node 4. Dark Knight","node dressphere follows the character remap table");

    put(battleAddress(Ffx2Only::BattleGridActive),0u);call(Ffx2Only::BattleGridTick);
    check(drain().empty(),"inactive grid invalidates focus and stays silent");
    put(battleAddress(Ffx2Only::BattleGridActive),1u);callGridTitle(1,address(0x1f5c18));call(Ffx2Only::BattleGridTick);
    check(drain()==L"First Steps. Current dressphere: Gunner. Node 4. Dark Knight","reopened grid reannounces title and focus");

    // A close arriving before the worker drains retires the queued title/node packet.
    const std::int16_t first=0;std::memcpy(memory[battleAddress(Ffx2Only::BattleGridPanel)].data()+8,&first,2);
    callGridTitle(1,address(0x1f5c18));call(Ffx2Only::BattleGridTick);
    put(battleAddress(Ffx2Only::BattleGridPhase),0u);call(Ffx2Only::BattleGridTick);
    check(drain().empty(),"closed-phase tick cancels stale queued grid speech");
    put(battleAddress(Ffx2Only::BattleGridPhase),1u);memory.erase(GridResource);
    callGridTitle(1,address(0x1f5c18));
    check(drain()==L"First Steps. Current dressphere: Gunner","missing node block leaves the confirmed title available");
    memory[GridResource].assign(0x28,0);const std::uint32_t offset=0x80;
    std::memcpy(memory[GridResource].data()+0x24,&offset,4);
    callGridTitle(1,address(0x1f5c18));
    check(drain()==L"Node 1. Gunner","repaired resource can retry the same focus");
    memory[battleAddress(Ffx2Only::BattleGridOverride)]={1};
    callGridTitle(1,address(0x1f5c18));
    check(drain().empty(),"special-change mode does not classify ordinary locks");
}

#include "ffx2_battle_event_checks.inc"
#include "ffx2_battle_party_checks.inc"
#include "ffx2_battle_effect_checks.inc"

void hookChecks() {
    nativeProfile=NativeProfile::Ffx2;
    setupMemory();
    auto& prologue=memory[battleAddress(Ffx2Only::BattleTargetInput)];
    prologue[3]=0x81;check(!installFfx2Battle() && !hooks && !registered(),"one prologue mismatch installs nothing");prologue[3]=0x83;
    auto& title=memory[battleAddress(Ffx2Only::BattleGridTitle)];title[0]=0x90;
    check(!installFfx2Battle() && !hooks && !registered(),"grid title signature mismatch installs nothing");title[0]=0x55;
    auto& tick=memory[battleAddress(Ffx2Only::BattleGridTick)];tick[0]=0x90;
    check(!installFfx2Battle() && !hooks && !registered(),"grid tick signature mismatch installs nothing");tick[0]=0x83;
    auto& load=memory[battleAddress(Ffx2Only::BattleMessageTick)];load[2]^=1;
    check(!installFfx2Battle() && !hooks && !registered(),"wrong queue operand refuses every hook");load[2]^=1;
    auto& open=memory[battleAddress(Ffx2Only::BattleResultsOpen)];open[12]=1;
    check(!installFfx2Battle() && !hooks && !registered(),"wrong results initializer refuses the batch");open[12]=0;
    auto& gauge=memory[battleAddress(Ffx2Only::BattleHudGauge)];gauge[5]=0x10;
    check(!installFfx2Battle() && !hooks && reviewKeys.empty(),"gauge signature mismatch disables the entire group");
    gauge[5]=0x1c;
    for(unsigned rva:{0x359b90u,0x35d000u,0x2428e0u,0x236c70u,0x221ed0u,0x235590u}) {
        memory[address(rva)][0]^=1;
        check(!installFfx2Battle() && !hooks && !registered(),"bad event signature refuses the whole battle reader");
        memory[address(rva)][0]^=1;
    }
    refuseHook=battleAddress(Ffx2Only::BattleResultsUpdate);
    check(!installFfx2Battle() && !reviewControls && reviewKeys.empty() && !registered(),"failed attachment publishes no battle owners");
    check(installed.empty() && !hooks,"failed attachment withdraws the earlier battle hooks");
    call(Ffx2Only::BattleResultsOpen,0,2);
    check(presentedRewards.empty(),"queued callbacks from a partial install stay inert");
    installed.clear();hooks=0;refuseHook=0;
    prologue[7]=0x00;
    const bool ready=installFfx2Battle() && hooks==21 && registered();
    check(ready,"twenty-one guarded battle hooks install");
    if(!ready) return;
    check(reviewKeys.size()==6,"both forms of T, H and O are bound only after complete attachment");
    check(reviewControls==1,"battle installation registers shared results review controls");
    commandChecks();
    triggerHappyChecks();
    leblancItemChecks();
    skillChecks();
    targetChecks();
    potionChecks();
    partyChecks();
    gridChecks();
    effectChecks();
    scanChecks();messageChecks();popupChecks();deathChecks();gameOverChecks();apChecks();rewardChecks();
}
}

int main() {
    pureChecks();
    nativeProfile=NativeProfile::Reference;
    check(!installFfx2Battle() && !hooks && !registered(),"FFX profile installs no battle reader or worker");
    hookChecks();
    std::printf("FFX-2 battle fixture: %d checks, %d failures.\n",checks,failures);
    return failures?1:0;
}
