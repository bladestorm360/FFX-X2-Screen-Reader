#include "ffx2_nav.hpp"
#if FFX2_SUPPORT
#include "events.hpp"
#include "ffx2_location.hpp"
#include "ffx2_lm.hpp"
#include "ffx2_celsius_lift.hpp"
#include "x2_boot.hpp"
#include "nav_field.hpp"
#include "navigation_keys.hpp"
#include "nav_gil.hpp"
#include "mod_menu.hpp"
#include "mod_state.hpp"
#include "navigation_capture.hpp"
#include "wall_cues.hpp"
#include "process_storage.hpp"
#include "settings.hpp"
#include "speech_domains.hpp"
#include <cstring>

namespace ffx::x2nav {
namespace {
using Query=nav::BrowseAction;
using Frame=nav::FieldRequest;
struct Ticket {unsigned slot,serial;};
enum class FieldCue : unsigned { LiftCrossingEnded };
constexpr unsigned LiftRoom=153;
struct LiftRide {Point from;unsigned epoch=0;bool known=false,held=false;};
LiftRide liftRide; // Native movement owner.
constexpr unsigned SlotCount=4;
ProcessStorage<std::array<Frame,SlotCount>> frames;
std::array<std::atomic<unsigned>,SlotCount> tickets{};
unsigned serial=0; // Native owner, distinct from selection state on preparation.
constexpr unsigned Writing=~0u;
bool controlled=false,previousBeacon=false;
void retire() {
    for(unsigned i=0;i<SlotCount;++i) {
        const auto t=tickets[i].load();
        if(t && t!=Writing && frames.get()[i].epoch!=generation()) tickets[i].store(0);
    }
}
void prepare(const speechq::Header& h,const std::wstring& bytes) {
    FieldCue cue;
    if(speechq::ownedSnapshot(h,bytes,cue) && cue==FieldCue::LiftCrossingEnded) {
        speechq::emitOwned(L"Lift crossing ended.",h,"ffx2-navigation");return;
    }
    if(bytes.size()*sizeof(wchar_t)==sizeof(nav::FieldMotion)) {
        nav::FieldMotion motion;std::memcpy(&motion,bytes.data(),sizeof motion);
        nav::prepareFieldMotion(motion,h);return;
    }
    if(bytes.size()*sizeof(wchar_t)!=sizeof(Ticket)) return;
    Ticket t;std::memcpy(&t,bytes.data(),sizeof t);
    if(t.slot>=SlotCount || tickets[t.slot].load()!=t.serial) return;
    struct Release {unsigned slot;~Release(){tickets[slot].store(0);}} release{t.slot};
    nav::prepareFieldRequest(frames.get()[t.slot],h);
}
bool fieldKeyAvailable() {
    // Keep scan and route dispatchable across a cut. submit still requires a
    // fresh controlled pose before it can capture a destination or arm a walk.
    return ffx2NavigationReady && nativeGameThread() && nativeReaderResourcesReady() && fieldRoomVisit() &&
        fieldWorld() && !ffx2TitleAcceptsInput() && !ffx2NativeMenuAcceptsInput() &&
        battleState()==BattleState::Field && !modMenuActive() && gameFocused();
}
bool available() {return fieldKeyAvailable() && recentField(generation());}
bool dungeonAvailable() {return lmBrowserAvailable() && !lmMenuAcceptsInput() && !ffx2TitleAcceptsInput() && gameFocused() && !modMenuActive();}
bool browseAvailable() {return available() || dungeonAvailable();}
bool scanAvailable() {return fieldKeyAvailable() || dungeonAvailable();}
bool storyAvailable() {return available() && ffx2MainStory();}
void gilKey(bool) {
    if(!available()) return;
    // The getter at 0x20c1f0 reads the wallet. Results use a separate countdown.
    const auto gil=read<unsigned>(fieldAddress(Ffx2Only::FieldGil),~0u);
    if(gil<=999999999) announceGil(gil);
    else output(L"Gil unavailable.",true,"current-gil");
}
void submit(Query q,bool refresh=false,unsigned resume=0) {
    if(!refresh && !resume && dungeonAvailable()) {submitLmBrowser(q);return;}
    if(!refresh) {
        nav::forgetFieldWalk();
        if(q!=Query::Distance && q!=Query::Position) pauseNavRouteAudio();
        if(q==Query::Route && cancelWalk()) {output(L"Auto walk stopped.",false,"ffx2-navigation");return;}
        if(q!=Query::Distance) cancelWalk();
    }
    Pose pose;
    if(!available() || !fieldPose(pose)) {output(L"Field navigation unavailable.",false,"ffx2-navigation");return;}
    for(unsigned slot=0;slot<SlotCount;++slot) {
        unsigned empty=0;
        if(!tickets[slot].compare_exchange_strong(empty,Writing)) continue;
        auto& f=frames.get()[slot];f.at=GetTickCount64();f.epoch=generation();f.pose=pose;f.query=q;f.walk=0;f.revision=fieldRevision();
        f.visit=fieldRoomVisit();f.refresh=refresh;f.resume=resume;f.context=navAudioContextSerial();
        if(q!=Query::Position && !fieldTargets(pose,f.targets)) {
            tickets[slot].store(0);output(nav::NoDestinations,false,"ffx2-navigation");return;
        }
        f.view=q==Query::Route?captureTalkView():TalkView{};
        if(q==Query::Route || q==Query::Filter || (q!=Query::Position &&
           (setting(Setting::HideUnreachable) || (setting(Setting::Beacon) && q!=Query::Distance)))) {
            captureFloor(f.floor,pose.actor);
            if(q==Query::Route && !refresh && setting(Setting::AutoWalk)) f.walk=requestWalk();
        }
        if(++serial==Writing) serial=1;
        const Ticket ticket{slot,serial};
        tickets[slot].store(serial);
        if(speechq::captureDomain(speechq::Ffx2NavigationDomain,ticket,f.epoch)) return;
        rejectWalk(f.walk);tickets[slot].store(0);break;
    }
    output(nav::NavigationBusy,false,"ffx2-navigation");
}
void suspend(unsigned epoch,PoseFailure failure=PoseFailure::None) {
    if(controlled) {controlled=false;pauseNavAudio();}
    observeFieldTick(nullptr,epoch,failure);suspendFfx2Location();
    nav::resumeFieldWalk(battleState(),nullptr);
}
void captureCues(const Pose& p,unsigned epoch) {
    const bool walls=setting(Setting::Walls)!=0,beacon=setting(Setting::Beacon)!=0;
    const bool refresh=beacon && (!controlled || !previousBeacon);
    if(previousBeacon && !beacon && !currentWalk()) pauseNavRouteAudio();
    previousBeacon=beacon;controlled=true;
    FloorFacts facts;
    const bool geometry=p.camera && (walls || beacon) && captureFloorFacts(facts,p.actor);
    if(walls && geometry) {
        nav::NativeGeometryContext c;c.actor=p.actor;c.floor=p.floor;c.player=p.player;c.collision=facts.collision;
        c.geometry={epoch,fieldRevision(),facts.triangleCount,facts.vertexCount,facts.root,
            facts.triangleSource,facts.vertexSource,facts.scale};
        captureWallCues(c,p.forward,{p.forward.z,0,-p.forward.x});
    } else cancelWallCues();
    nav::FieldTrack t;
    if(!nav::readFieldTrack(t) || t.epoch!=epoch || t.visit!=fieldRoomVisit()) return;
    const bool confirmed=t.walk && arrivedWalk()==t.walk && t.revision==fieldRevision();
    if(refresh && !confirmed && !currentWalk() && !nav::awaitingFieldWalk() &&
       (t.context!=navAudioContextSerial() || !t.floor.root)) {submit(Query::Route,true);return;}
    if(t.revision!=fieldRevision()) return;
    // A control gap silences the mixer. Only the same walk or its confirmation
    // can rebind its cues, after the live geometry and target checks below.
    const bool continuing=t.walk && currentWalk()==t.walk;
    if(t.context!=navAudioContextSerial() && !continuing && !confirmed) return;
    if((t.walk && !confirmed && currentWalk()!=t.walk) || !p.camera ||
       (beacon && t.floor.root && (!geometry || facts.root!=t.floor.root ||
        facts.triangleSource!=t.floor.triangleSource || facts.vertexSource!=t.floor.vertexSource ||
        facts.scale!=t.floor.scale || facts.triangleCount!=t.floor.triangleCount ||
        facts.vertexCount!=t.floor.vertexCount || facts.collision.remaps!=t.floor.collision.remaps ||
        ((facts.collision.actorFlags^t.floor.collision.actorFlags)&nav::Group13BlockedFlag)))) {
        pauseNavRouteAudio();return;
    }
    Target live;
    if(!currentTarget(p,t.target,nullptr,nullptr,&live)) {
        // The pad already silenced the beacon and queued its terminal pose.
        // A still-disabled talk worker must not cancel that pending chime.
        if(!confirmed || !arrivedOnPilotPad()) pauseNavRouteAudio();
        return;
    }
    nav::captureFieldMotion(t,p,live,confirmed);
}
// In room 153 the platform takes control in native state 137. Announce
// a crossing on return only if this hold moved the player across the room.
void noteLiftHold(unsigned epoch,PoseFailure failure) {
    if(!liftRide.known) return;
    if(liftRide.epoch!=epoch || (failure!=PoseFailure::Controller && failure!=PoseFailure::NullActor) ||
       read<uint16_t>(fieldAddress(Ffx2Only::FieldSave),0xffff)!=LiftRoom) {
        liftRide={};return;
    }
    if(failure==PoseFailure::Controller) {
        if(read<uint8_t>(fieldAddress(Ffx2Only::FieldController))==137) liftRide.held=true;
        else if(!liftRide.held) liftRide={};
    }
}
void liftArrival(const Pose& pose,unsigned epoch) {
    const bool here=pose.room==LiftRoom && ffx2MainStory();
    if(here && liftRide.held && liftRide.epoch==epoch && distanceXZ(liftRide.from,pose.player)>2*nav::UnitsPerStep)
        speechq::captureDomain(speechq::Ffx2NavigationDomain,FieldCue::LiftCrossingEnded,epoch);
    liftRide={pose.player,epoch,here,false};
}
void movement(Event& e) {
    if(!ffx2NavigationReady || !nativeGameThread() || e.epoch!=generation()) return;
    Pose pose;PoseFailure failure=PoseFailure::None;
    if(!modEnabled.load() || !gameFocused() || modMenuActive() || !fieldPose(pose,&failure)) {
        noteLiftHold(e.epoch,failure);suspend(e.epoch,failure);return;
    }
    const auto previous=fieldRevision();
    const auto replan=observeFieldTick(&pose,e.epoch);
    if(previous!=fieldRevision()) {controlled=false;pauseNavAudio();}
    observeFfx2Location(e.epoch,pose.room,false,ffx2LastMission());
    liftArrival(pose,e.epoch);
    const auto resume=replan?replan:nav::resumeFieldWalk(BattleState::Field,&pose);
    if(resume) submit(Query::Route,false,resume);
    captureCues(pose,e.epoch);
}
void disableNavigation(Event& e) {
    if(!ffx2NavigationReady || !nativeGameThread() || e.epoch!=generation()) return;
    // 0x32c890 starts a control transition. The before hook cannot
    // distinguish a brief actor re-selection from lasting control loss.
    const bool field=modEnabled.load() && gameFocused() && !modMenuActive() &&
        battleState()==BattleState::Field && fieldWorld();
    if(!field) liftRide={};
    suspend(e.epoch,field?PoseFailure::ControlTransition:PoseFailure::Unavailable);
}
}
}
namespace ffx {
void pumpFfx2Navigation() {
    using namespace x2nav;
    if(!ffx2NavigationReady || !nativeGameThread()) return;
    if(!modEnabled.load() || !fieldWorld()) {cancelWalk();nav::forgetFieldWalk();}
    if(!modEnabled.load() || !gameFocused() || modMenuActive() || ffx2NativeMenuAcceptsInput() || battleState()!=BattleState::Field ||
       (controlled && !recentField(generation()))) {
        liftRide={};suspend(generation());
    } else if(currentWalk()) checkWalkGap(generation());
    else if(!controlled && nav::awaitingFieldWalk()) nav::resumeFieldWalk(battleState(),nullptr);
}
bool installFfx2Navigation() {
    using namespace x2nav;
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    const auto movementRva=ffx2Rva(Ffx2Only::FieldMovement),padRva=ffx2Rva(Ffx2Only::FieldPadSample);
    const auto disable=ffx2Rva(Ffx2Only::DisableFieldControl);
    const uint8_t movementPrefix[]={0x55,0x8b,0xec,0x83,0xec,0x20},padPrefix[]={0x6a,0,0x6a,0,0x6a,0},
        disablePrefix[]={0x55,0x8b,0xec,0x83,0xec,0x10};
    uint8_t bytes[sizeof movementPrefix];
    if(!copy(address(0)+movementRva,bytes,sizeof bytes) || std::memcmp(bytes,movementPrefix,sizeof bytes) ||
       !copy(address(0)+padRva,bytes,sizeof bytes) || std::memcmp(bytes,padPrefix,sizeof bytes) ||
       !copy(address(0)+disable,bytes,sizeof bytes) || std::memcmp(bytes,disablePrefix,sizeof bytes)) return false;
    if(!celsius::readerMatches()) return false;
    frames.prepare();
    const auto base=address(0);
    const std::array<HookRequest,4> group{{
        {base+movementRva,ffx2HookId(movementRva),nullptr,movement},
        {base+padRva,ffx2HookId(padRva),nullptr,[](Event& e){if(ffx2NavigationReady) sampleWalkAxis(e);}},
        {base+disable,ffx2HookId(disable),disableNavigation,nullptr},
        celsius::readerHook(),
    }};
    if(!hookGroup(group)) return false;
    installFfx2Location();
    celsius::registerReader();
    speechq::registerDomain(speechq::Ffx2WalkDomain,[](const speechq::Header& h,const std::wstring& bytes){prepareWalkUpdate(h,bytes);},nullptr);
    speechq::registerDomain(speechq::Ffx2NavigationDomain,prepare,[](unsigned){retire();});
    speechq::registerDomainMaintenance(speechq::Ffx2NavigationDomain,retire);
    hotkeyWhen(nav::key::Position,[](bool) {
        if(dungeonAvailable()) submitLmBrowser(Query::Position);
        else {Pose p;if(fieldPose(p)) observeFfx2Location(generation(),p.room,true,ffx2LastMission());}
    },browseAvailable);
    hotkeyChordWhen(nav::key::Position,true,[](bool){
        if(dungeonAvailable()) submitLmBrowser(Query::Position,true);
        else submit(Query::Position);
    },browseAvailable);
    hotkeyWhen(nav::key::Beacon,toggleNavigationBeacon,available);
    hotkeyWhen(nav::key::Gil,gilKey,storyAvailable);
    hotkeyWhen(nav::key::Filter,[](bool){submit(Query::Filter);},available);
    hotkeyWhen(nav::key::Scan,[](bool){submit(Query::List);},scanAvailable);
    hotkeyWhen(nav::key::Previous,[](bool){submit(Query::Previous);},browseAvailable);
    hotkeyWhen(nav::key::Next,[](bool){submit(Query::Next);},browseAvailable);
    hotkeyChordWhen(nav::key::Previous,true,[](bool){submit(Query::CategoryPrevious);},browseAvailable);
    hotkeyChordWhen(nav::key::Next,true,[](bool){submit(Query::CategoryNext);},browseAvailable);
    hotkeyWhen(nav::key::Distance,[](bool){submit(Query::Distance);},browseAvailable);
    hotkeyWhen(nav::key::Route,[](bool){submit(Query::Route);},scanAvailable);
    startNavAudio();
    startWallCueWorker();
    ffx2NavigationReady=true;
    return true;
}
}
#endif
