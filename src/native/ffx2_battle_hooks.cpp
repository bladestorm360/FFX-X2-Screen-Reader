#if FFX2_SUPPORT
#include "ffx2_battle_events.hpp"
#include "x2_boot.hpp"
#include "profile.hpp"
#include <cstring>

namespace ffx {
namespace {
using namespace ffx2battle;
uintptr_t ffx2Address(Ffx2Only site) {return address(0)+ffx2Rva(site);}
// MinHook can keep the preceding callbacks queued after one target fails.
// No callback may touch a battle owner until the entire batch is attached.
bool battleInstalled=false;
template<Handler reader> void ifInstalled(Event& e) {
    if(battleInstalled) reader(e);
}
struct BattleHook {Ffx2Only site;const std::uint8_t* prologue;std::size_t size;Handler before,after;};
constexpr uint8_t CheckPrologue[]={0x55,0x8b,0xec,0x51,0x56,0x8b,0x75,0x0c,0x81,0xfe,0xff,0,0,0};
constexpr std::uint8_t OpenPrologue[]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08};
constexpr std::uint8_t HelpPrologue[]={0x55,0x8b,0xec,0x51,0x56,0x68,0x00,0x01,0x00,0x00};
constexpr std::uint8_t TargetInitPrologue[]={0x55,0x8b,0xec,0x66,0x8b,0x45,0x08};
// The next instruction compares an absolute address that moves with the image.
constexpr std::uint8_t TargetInputPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08};
constexpr std::uint8_t GridTitlePrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x56,0x57};
constexpr std::uint8_t GridTickOpcode[]={0x83,0x3d};
constexpr uint8_t HudFrame[]={0x55,0x8b,0xec,0x83,0xec,8,0x83,0x3d};
constexpr uint8_t HudRow[]={0x55,0x8b,0xec,0x83,0xec,0x14,0x53,0x56,0x8b,0x75,8};
constexpr uint8_t HudGauge[]={0x55,0x8b,0xec,0xff,0x75,0x1c,0xd9,0x45,0x18,0x83,0xec,8};
const BattleHook Hooks[]={
    {Ffx2Only::BattleHudFrame,HudFrame,sizeof HudFrame,ifInstalled<hudBefore>,ifInstalled<hudAfter>},
    {Ffx2Only::BattleHudRow,HudRow,sizeof HudRow,ifInstalled<hudRow>,nullptr},
    {Ffx2Only::BattleHudGauge,HudGauge,sizeof HudGauge,ifInstalled<hudGauge>,nullptr},
    {Ffx2Only::BattleGridTitle,GridTitlePrologue,sizeof GridTitlePrologue,ifInstalled<gridTitle>,nullptr},
    {Ffx2Only::BattleGridTick,GridTickOpcode,sizeof GridTickOpcode,nullptr,ifInstalled<gridUpdate>},
    {Ffx2Only::BattleCommandCheck,CheckPrologue,sizeof CheckPrologue,nullptr,ifInstalled<commandCheck>},
    {Ffx2Only::BattleCommandOpen,OpenPrologue,sizeof OpenPrologue,ifInstalled<commandOpen>,nullptr},
    {Ffx2Only::BattleCommandHelp,HelpPrologue,sizeof HelpPrologue,ifInstalled<commandHelp>,nullptr},
    {Ffx2Only::BattleTargetInit,TargetInitPrologue,sizeof TargetInitPrologue,ifInstalled<targetInit>,nullptr},
    {Ffx2Only::BattleTargetInput,TargetInputPrologue,sizeof TargetInputPrologue,nullptr,ifInstalled<targetInput>},
};
constexpr uint8_t MessageLoad[]={0x8a,0x15};
constexpr uint8_t MessageTest[]={0x84,0xd2,0x74,0x1f};
constexpr uint8_t PopupFrame[]={0x55,0x8b,0xec,0x83,0xec,0x2c,0xa1};
constexpr uint8_t DeathFrame[]={0x55,0x8b,0xec,0x83,0xec,0x10,0x53,0x56,0x57,0xff,0x75,0x08,0x33,0xdb};
constexpr uint8_t StartFrame[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x8b,0x5d,0x08,0x56,0x57,0x85,0xdb,0x75,0x0e};
constexpr uint8_t ResultsFrame[]={0x55,0x8b,0xec,0x83,0xec,0x14,0xc6,0x05};
constexpr uint8_t ResultsCalls[]={0x53,0x56,0x57,0xe8,0xa8,0xae,0,0,0xe8,0xc3,0xae,0,0};
constexpr uint8_t EnqueueFrame[]={0x55,0x8b,0xec,0xe8,0x38,0xae,0xea,0xff,0x83,0xf8,1,0x75,0x27};
constexpr uint8_t ActionFrame[]={0x55,0x8b,0xec,0x83,0xec,0x68,0xa1};
constexpr uint8_t StatusFrame[]={0x55,0x8b,0xec,0x83,0xec,0x20,0x53,0x8b,0x5d,8,0x56,0x57};
constexpr uint8_t DressFrame[]={0x55,0x8b,0xec,0x0f,0xb6,0x45,8,0x50,0xe8,0x43,0xf5,0xfe,0xff};
constexpr uint8_t ApFrame[]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0x8b,0x7d,8,0x81,0xe7,0xff,0,0,0};
const BattleHook EventHooks[]={
    {Ffx2Only::BattleEnqueue,EnqueueFrame,sizeof EnqueueFrame,ifInstalled<readyBefore>,ifInstalled<readyAfter>},
    {Ffx2Only::BattleApplyResult,ActionFrame,sizeof ActionFrame,ifInstalled<actionBefore>,ifInstalled<actionAfter>},
    {Ffx2Only::BattleRefreshStatus,StatusFrame,sizeof StatusFrame,ifInstalled<statusBefore>,ifInstalled<statusAfter>},
    {Ffx2Only::BattleCommitDress,DressFrame,sizeof DressFrame,ifInstalled<dressBefore>,ifInstalled<dressAfter>},
    {Ffx2Only::BattleGrantAp,ApFrame,sizeof ApFrame,ifInstalled<apBefore>,ifInstalled<apAfter>},
    {Ffx2Only::BattleMessageTick,MessageLoad,sizeof MessageLoad,ifInstalled<messageTick>,nullptr},
    {Ffx2Only::BattlePopup,PopupFrame,sizeof PopupFrame,ifInstalled<popup>,nullptr},
    {Ffx2Only::BattleDeath,DeathFrame,sizeof DeathFrame,ifInstalled<deathBefore>,ifInstalled<deathAfter>},
    {Ffx2Only::BattleStart,StartFrame,sizeof StartFrame,nullptr,ifInstalled<battleStart>},
    {Ffx2Only::BattleResultsOpen,ResultsFrame,sizeof ResultsFrame,nullptr,ifInstalled<resultsOpen>},
    {Ffx2Only::BattleResultsUpdate,ResultsCalls,sizeof ResultsCalls,nullptr,ifInstalled<resultsUpdate>},
};
bool matches(const BattleHook& hook) {
    std::uint8_t actual[16]{};
    const auto site=ffx2Address(hook.site);
    if(hook.size<=sizeof actual && copy(site,actual,hook.size) && !std::memcmp(actual,hook.prologue,hook.size) &&
       (hook.site!=Ffx2Only::BattleResultsOpen || read<uint8_t>(site+12,1)==0)) return true;
    recordLog("FFX-2 battle hooks refused: prologue mismatch at rva=%x",ffx2Rva(hook.site));
    return false;
}
HookRequest request(const BattleHook& hook) {
    const auto rva=ffx2Rva(hook.site);
    return {address(0)+rva,ffx2HookId(rva),hook.before,hook.after};
}
}
bool installFfx2Battle() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    for(const auto& hook:Hooks) if(!matches(hook)) return false;
    for(const auto& hook:EventHooks) if(!matches(hook)) return false;
    const auto tick=ffx2Address(Ffx2Only::BattleGridTick);
    if(read<uintptr_t>(tick+2)!=ffx2Address(Ffx2Only::BattleGridActive) || read<uint8_t>(tick+6,1)!=0) return false;
    const auto load=ffx2Address(Ffx2Only::BattleMessageTick);
    uint8_t test[sizeof MessageTest]{};
    if(read<uintptr_t>(load+2)!=ffx2Address(Ffx2Only::BattleMessageQueue) ||
       !copy(load+6,test,sizeof test) || std::memcmp(test,MessageTest,sizeof test)) return false;
    // One group: a later failure withdraws the earlier listeners, so no stub
    // of a refused reader is enabled.
    std::array<HookRequest,std::size(Hooks)+std::size(EventHooks)> group{};
    std::size_t next=0;
    for(const auto& hook:Hooks) group[next++]=request(hook);
    for(const auto& hook:EventHooks) group[next++]=request(hook);
    if(!hookGroup(group)) return false;
    installBattleFocus();
    installBattleEventSpeech();
    installPartyReader();
    installResultsReader();
    battleInstalled=true;
    return true;
}
}
#endif
