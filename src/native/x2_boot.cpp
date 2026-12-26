#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "profile.hpp"
#include "events.hpp"
#include "mod_menu.hpp"
#include "mod_state.hpp"
#include "resource_reset.hpp"
#include "text_plan.hpp"
#include <MinHook.h>

namespace ffx {
namespace {
std::atomic<bool> sawMapLoad{false};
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
    if(!enableHooks()) {recordLog("FFX-2 keyboard and load hooks unavailable");return;}
    modToggleOnOwner=inputBoundary;
    if(!output(L"FFX-2 screen reader loaded. F8 opens speech settings.",false,"x2-boot"))
        recordLog("FFX-2 startup line was not queued");
}
}
#endif
