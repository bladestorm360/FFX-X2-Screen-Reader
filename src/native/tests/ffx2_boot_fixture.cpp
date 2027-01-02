// Synthetic native calls. No executable, game text or installed profile needed.
#include "../x2_boot.hpp"
#include "../ffx2_nav_scene.hpp"
#include "../events.hpp"
#include "../profile.hpp"
#include "../mod_state.hpp"
#include "../resource_reset.hpp"
#include <MinHook.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

namespace {
using namespace ffx;
unsigned epoch=1,resets=0,directResets=0,menuResets=0,started=0,announcements=0,reads=0;
unsigned story=0;
uint8_t mission=0;
bool readable=true,enabled=true,resources=true,titleInput=false,menuInput=false;
bool battleInstalls=false,focused=true,modMenuOpen=false;
unsigned observations=0,lmUpdates=0,lmPumps=0;
uint8_t battlePhase=0,fieldControl=0;
uint16_t fieldHold=0;
uintptr_t fieldActor=0;
Handler request=nullptr,load=nullptr;
void (*reset)()=nullptr;
unsigned checks=0;
void check(bool ok,const char* why) {
    ++checks;
    if(!ok) {std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}
}
}
extern "C" MH_STATUS WINAPI MH_Initialize() {return MH_OK;}
namespace ffx {
uintptr_t address(unsigned rva) {check(!rva,"mode reads use the verified image base");return 0x400000;}
bool copy(uintptr_t source,void* out,size_t size) {
    ++reads;
    if(!readable) return false;
    if(source==0x400000+0x9c5570 && size==1) std::memcpy(out,&mission,size);
    else if(source==0x400000+0x12ef654 && size==4) std::memcpy(out,&story,size);
    else if(source==0x400000+ffx2Rva(Ffx2Only::BattlePhase) && size==1) std::memcpy(out,&battlePhase,size);
    else if(source==0x400000+ffx2Rva(Ffx2Only::FieldController) && size==1) std::memcpy(out,&fieldControl,size);
    else if(source==0x400000+ffx2Rva(Ffx2Only::FieldController)+0x1a && size==2) std::memcpy(out,&fieldHold,size);
    else if(source==0x400000+ffx2Rva(Ffx2Only::ControlledActor) && size==sizeof fieldActor) std::memcpy(out,&fieldActor,size);
    else check(false,"unexpected game memory read");
    return true;
}
unsigned generation() {return epoch;}
void invalidate(const char*) {++epoch;}
void interruptSpeechForInput() {}
bool output(const wchar_t* text,bool,const char* producer) {
    if(!std::strcmp(producer,"x2-boot")) {
        check(std::wcsstr(text,L"FFX-2") && std::wcsstr(text,L"F8"),"startup names the game and settings key");
        ++announcements;
    }
    return true;
}
void installTextPlans() {}
void installInput() {++started;}
void installModMenu() {}
void resetModInput() {++resets;}
void resetDirectInput() {++directResets;}
void resetModMenu() {++menuResets;}
void configureOwnerReset(void(*fn)(),void(*arrival)(unsigned,unsigned)) {
    check(!arrival,"no FFX room reader");reset=fn;
}
bool serviceOwnerReset(bool) noexcept {reset();return true;}
bool hook(unsigned id,Handler before,Handler after) {
    check(!after,"load callbacks never read native mode on a loader thread");
    if(id==0x46fed0) request=before;
    else if(id==0x5093b0) load=before;
    else check(false,"unexpected map hook");
    return true;
}
bool enableHooks() {return enabled;}
bool nativeGameThread() {return true;}
bool nativeReaderResourcesReady() noexcept {return resources;}
bool ffx2TitleAcceptsInput() {return titleInput;}
bool ffx2NativeMenuAcceptsInput() {return menuInput;}
unsigned readerInstalls=0;
bool installFfx2TopMenu() {++readerInstalls;return false;}
bool installFfx2Title() {++readerInstalls;return false;}
bool installFfx2Config() {++readerInstalls;return false;}
bool installFfx2Shop() {++readerInstalls;return false;}
bool installFfx2Items() {++readerInstalls;return false;}
bool installFfx2Abilities() {++readerInstalls;return false;}
bool installFfx2Grid() {++readerInstalls;return false;}
bool installFfx2Party() {++readerInstalls;return false;}
bool gameFocused() {return focused;}
bool modMenuActive() {return modMenuOpen;}
bool installFfx2Battle() {++readerInstalls;return battleInstalls;}
void ffx2battle::observeBattleOutcome(unsigned) {check(battleInstalls,"unavailable battle reader never observes results");++observations;}
bool installFfx2Dialogue() {++readerInstalls;return false;}
bool installFfx2Navigation() {check(readerInstalls%14==10,"navigation follows dialogue");++readerInstalls;return false;}
namespace celsius {
bool installMap() {check(readerInstalls%14==11,"Mission Select follows navigation");++readerInstalls;return false;}
}
namespace x2gagazet {
bool install() {check(readerInstalls%14==12,"mission HUD follows Mission Select");++readerInstalls;return false;}
void observe(bool) {}
}
bool installFfx2LastMission() {check(readerInstalls%14==13,"Last Mission follows mission HUD");++readerInstalls;return false;}
bool lmBrowserAvailable() {return false;}
void observeLmDungeon() {++lmUpdates;}
bool systemMenu=false;unsigned dialogueFrames=0;
bool ffx2SystemMenuOpen() {return systemMenu;}
void ffx2DialogueFrame() {++dialogueFrames;}
void pumpLmBrowserName() {check(lmUpdates==++lmPumps,"input observes dungeon transitions before pumping the browser");}
bool x2nav::fieldWorld() {return ffx2MainStory();}
void pumpFfx2Navigation() {}
}
int main() {
    using namespace ffx;
    constexpr auto digest="6ea7f142f129a43bdaea7eaabda4477a9057e60d12fdae367530c63e9a14cd69";
    check(matchesFfx2Profile(L"demo\\fFx-2.ExE",digest),"exact X-2 identity");
    for(auto path:{L"FFX.exe",L"FFX2.exe",L"FFX&X-2_Will.exe",L"other.exe"})
        check(!matchesFfx2Profile(path,digest),"reject renamed executable");
    check(!matchesFfx2Profile(L"FFX-2.exe",std::string(64,'0')),"reject unknown digest");
    check(!matchesFfx2Profile(L"FFX-2.exe","18e1b899a091a1a21f0732eab8a49f7067e5347cb442dc35d5910bb23652d123"),
          "Will captions stay separate");
    check(ffx2Mode()==Ffx2Mode::Unknown && !reads,"other profiles never read mode bytes");
    nativeProfile=NativeProfile::Ffx2;
    check(!profileRva(0) && profileRva(0x225930)==0x6b50a0 && profileRva(0x22d770)==0x6bcea0 &&
        profileRva(0x46fed0)==0x32a970 && profileRva(0x5093b0)==0x3ba3b0,"input and map bindings");
    extendedAddresses[0x241290]=1;
    try {profileRva(0x241290);check(false,"reject FFX extensions");} catch(const std::out_of_range&) {}
    check(ffx2Mode()==Ffx2Mode::Story,"main story");
    mission=1;check(ffx2Mode()==Ffx2Mode::LastMission,"Last Mission can share story value zero");
    mission=2;check(ffx2Mode()==Ffx2Mode::Unknown,"unknown mode byte");
    mission=0;story=1;check(ffx2Mode()==Ffx2Mode::Unknown,"other story state");
    readable=false;check(ffx2Mode()==Ffx2Mode::Unknown,"unreadable mode");
    readable=true;story=0;reads=0;
    bool initialized=false;
    enabled=false;startFfx2(initialized);
    check(initialized && !announcements && !modToggleOnOwner && !reads,"failed batch stays silent");
    enabled=true;startFfx2(initialized);
    check(started==2 && announcements==1 && request && load && reset && !reads,"boot once after hook success");
    check(readerInstalls==28,"menu, title, Config, shop, items, abilities, garment grid, party, battle, dialogue, navigation, Mission Select, mission HUD and Last Mission readers are offered before each hook batch");
    check(modToggleOnOwner.load()!=nullptr,"toggle uses input owner");
    Event e;
    serviceModToggle();
    check(!reads,"startup mode is not ready before the first load");
    check(!ffx2ModMenuAvailable() && !reads,"F8 unavailable before the first title or field");
    titleInput=true;check(ffx2ModMenuAvailable(),"interactive title allows F8");
    resources=false;check(!ffx2ModMenuAvailable(),"loading overrides the title context");
    resources=true;titleInput=false;
    modToggleRequests=1;serviceModToggle();
    check(!modEnabled && resets && menuResets && directResets,"off retires modal input");
    const auto before=generation();
    e.rva=0x46fed0;request(e);
    e.rva=0x5093b0;load(e);
    check(generation()==before+2 && !reads,"loads invalidate even while disabled");
    modToggleRequests=1;serviceModToggle();
    check(modEnabled && modResumeEpoch==generation(),"resume publishes the new epoch");
    check(reads==2,"first enabled owner update after loading observes mode");
    {
        const auto counted=dialogueFrames;
        systemMenu=true;serviceModToggle();systemMenu=false;
        check(dialogueFrames==counted,"paused Escape menu updates do not count as dialogue gap frames");
        serviceModToggle();check(dialogueFrames==counted+1,"unpaused input update counts one dialogue frame");
    }
    modToggleRequests=2;serviceModToggle();
    check(modEnabled && modResumeEpoch==generation() && announcements==1,"rapid off/on preserves final state");
    menuInput=true;check(ffx2ModMenuAvailable(),"supported native menu allows F8");
    menuInput=false;
    fieldControl=3;
    check(!ffx2ModMenuAvailable(),"control bits with no actor leave F8 with the game");
    fieldActor=0x700000;check(ffx2ModMenuAvailable(),"controllable story field allows F8");
    fieldHold=1;check(!ffx2ModMenuAvailable(),"scripted hold disables F8");
    fieldHold=0;battlePhase=1;check(!ffx2ModMenuAvailable(),"battle remains outside the opt-in menu contexts");
    reads=0;check(ffx2RepeatAvailable() && !reads,"F11 repeats battle help without reading menu contexts");
    battlePhase=0;fieldHold=1;check(ffx2RepeatAvailable(),"F11 repeats field dialogue during a scripted hold");
    resources=false;check(!ffx2RepeatAvailable(),"loading leaves F11 with the game");
    resources=true;fieldHold=0;
    battleInstalls=true;startFfx2(initialized);
    serviceModToggle();check(observations==1,"focused input observes a battle defeat");
    focused=false;serviceModToggle();check(observations==1,"background input never submits Game Over");
    focused=true;modMenuOpen=true;serviceModToggle();check(observations==1,"open mod menu holds Game Over");
    modMenuOpen=false;serviceModToggle();check(observations==2,"returning focus resumes the defeat observation");
    std::printf("FFX-2 boot fixture: %u checks, 0 failures.\n",checks);
}
