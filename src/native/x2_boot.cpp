#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "ffx2_nav.hpp"
#include "ffx2_celsius_map.hpp"
#include "ffx2_gagazet.hpp"
#include "ffx2_lm.hpp"
#include "ffx2_nav_scene.hpp"
#include "profile.hpp"
#include "events.hpp"
#include "mod_menu.hpp"
#include "mod_state.hpp"
#include "resource_reset.hpp"
#include "settings.hpp"
#include "text_plan.hpp"
#include <MinHook.h>

namespace ffx {
namespace {
std::atomic<bool> sawMapLoad{false};
bool battleReader=false;
void beginLoad(Event& event) {
    // Both scopes can run on a loader. Only retire the old generation here.
    invalidate(event.rva==0x46fed0?"map-request":"resource-load-start");
    if(event.rva==0x5093b0) sawMapLoad.store(true,std::memory_order_release);
}
void resetOnOwner() {
    resetModInput();
    resetDirectInput();
    resetModMenu();
}
void inputBoundary(unsigned requests) {
    // The shared hook owner services this even while the reader is off.
    if(requests) {
        toggleMod(1,(requests&1)!=0);
        if(serviceOwnerReset(true) && modEnabled.load()) modResumeEpoch=generation();
    }
    // The Escape menu pauses the field. Paused updates are not a message gap.
    if(!ffx2SystemMenuOpen()) ffx2DialogueFrame();
    observeLmDungeon();
    pumpFfx2Navigation();
    pumpLmBrowserName();
    x2gagazet::observe(modEnabled.load() && gameFocused() && !modMenuActive());
    // Game Over interrupts speech, so it waits while the game is in the
    // background or the mod menu holds input, as in the fork.
    if(battleReader && modEnabled.load() && nativeReaderResourcesReady() && gameFocused() && !modMenuActive())
        ffx2battle::observeBattleOutcome(generation());
    static bool reported=false;
    // The hook owner calls us outside load scopes. The startup flag is
    // meaningful only after the game has entered its first map load.
    if(reported || !modEnabled.load() || !sawMapLoad.load(std::memory_order_acquire)) return;
    const auto mode=ffx2Mode();
    if(mode==Ffx2Mode::Unknown) return;
    reported=true;
    // recordLog publishes an owned packet. The log worker formats it.
    recordLog("FFX-2 mode: %s",mode==Ffx2Mode::LastMission?"Last Mission":"main game");
}
}
bool ffx2ModMenuAvailable() {
    if(!nativeGameThread() || !nativeReaderResourcesReady()) return false;
    if(ffx2TitleAcceptsInput() || ffx2NativeMenuAcceptsInput()) return true;
    if(!sawMapLoad.load(std::memory_order_acquire)) return false;
    if(lmBrowserAvailable()) return true;
    if(!x2nav::fieldWorld()) return false;
    const auto base=address(0);
    const auto controller=base+ffx2Rva(Ffx2Only::FieldController);
    // The field can set its control bits during actor reselection. It must
    // also have a current controlled actor, with neither a hold nor battle.
    return read<uint8_t>(base+ffx2Rva(Ffx2Only::BattlePhase),0xff)==0 &&
        (read<uint8_t>(controller,0)&3)==3 && read<uint16_t>(controller+0x1a,0xffff)==0 &&
        read<uintptr_t>(base+ffx2Rva(Ffx2Only::ControlledActor),0)!=0;
}
bool ffx2RepeatAvailable() {
    return nativeGameThread() && nativeReaderResourcesReady();
}
void startFfx2(bool& initializedHooks) {
    if(MH_Initialize()!=MH_OK) {recordLog("FFX-2 input refused: MinHook unavailable");return;}
    initializedHooks=true;
    installTextPlans();
    installModMenu();
    installInput();
    hook(0x46fed0,beginLoad,nullptr);
    hook(0x5093b0,beginLoad,nullptr);
    configureOwnerReset(resetOnOwner,nullptr);
    // Menu readers are optional: a refused signature leaves keyboard speech intact.
    if(!installFfx2TopMenu()) recordLog("FFX-2 top menu reader unavailable");
    if(!installFfx2Title()) recordLog("FFX-2 title reader unavailable");
    if(!installFfx2Config()) recordLog("FFX-2 Config reader unavailable");
    if(!installFfx2Shop()) recordLog("FFX-2 shop reader unavailable");
    if(!installFfx2Items()) recordLog("FFX-2 items reader unavailable");
    if(!installFfx2Abilities()) recordLog("FFX-2 abilities reader unavailable");
    if(!installFfx2Grid()) recordLog("FFX-2 garment grid reader unavailable");
    if(!installFfx2Party()) recordLog("FFX-2 party reader unavailable");
    battleReader=installFfx2Battle();
    if(!battleReader) recordLog("FFX-2 battle reader unavailable");
    if(!installFfx2Dialogue()) recordLog("FFX-2 dialogue reader unavailable");
    if(!installFfx2Navigation()) recordLog("FFX-2 navigation unavailable");
    if(!celsius::installMap()) recordLog("FFX-2 Mission Select unavailable");
    if(!x2gagazet::install()) recordLog("FFX-2 mission HUD unavailable");
    if(!installFfx2LastMission()) recordLog("FFX-2 Last Mission unavailable");
    if(!enableHooks()) {recordLog("FFX-2 keyboard and load hooks unavailable");return;}
    modToggleOnOwner=inputBoundary;
    if(!output(L"FFX-2 screen reader loaded. F8 opens speech settings.",false,"x2-boot"))
        recordLog("FFX-2 startup line was not queued");
}
}
#endif
