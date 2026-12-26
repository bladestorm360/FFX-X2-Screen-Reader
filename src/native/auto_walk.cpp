#include <cwchar>
#include "input_device.hpp"
// Port of the user's FFXII navigation/auto_walk.cpp: camera-relative input,
// same-poll manual priority, 250 ms stale mask, 600 ms interrupted field gap,
// line rejoin, octant hysteresis, bounded unstick and 15 s progress cap.
#include "auto_walk.hpp"
#include "bevelle_rail.hpp"
#include "map_transition.hpp"
#include "nav_audio.hpp"
#include "settings.hpp"
#include "mod_menu.hpp"
#include "utilities.hpp"
#include "movement_keys.hpp"
#include "pedestal.hpp"
#include "field_controls.hpp"
#include "text_plan.hpp"
#include "swimming_navigation.hpp"
#include "floor_panels.hpp"
#include "game_bindings.hpp"
#include "controller.hpp"
#include <atomic>
#include <cstring>
#include <cmath>
#include <algorithm>
namespace ffx {
#ifdef FFX_READER_TEST
uint64_t autoWalkClock();
#endif
namespace {
std::atomic<NavigationKeyboardAssist> keyboardAssist{nullptr};
std::atomic<NavigationControllerAssist> controllerAssist{nullptr};
std::atomic<bool> engaged{false},cancel{false};
std::atomic<unsigned> manualRevision{1};
std::atomic<unsigned> mask{0},maskEpoch{0};
std::atomic<unsigned> maskCollisionSerial{0};
std::atomic<unsigned> maskObservationRevision{0};
std::atomic<unsigned> maskPanelRevision{0};
std::atomic<uint64_t> maskPanelAt{0},stamp{0};
uint64_t panelPendingSince=0;
unsigned epoch=0,panelDrain=0,panelPulse=0,panelBits=0;
// Floor panel legs step in bounded pulses; the stride is the longest
// observed per-update movement on this walk.
double panelStride=0;
Point panelSeen;
// The panel leg this walk started on; a later leg must keep the same target.
int panelWorker=-1;unsigned panelLocal=0,panelId=0;
constexpr unsigned PanelDrainFrames=10;
uint64_t previous=0,octantSince=0,improved=0,movingSince=0,unstickUntil=0,collisionPendingSince=0;
int octant=-1;
bool unstickRight=false,approachPressed=false;
double best=-1;
Point last,lastMoveFrom,approachFrom,approachPrevious,progressGoal;
bool progressGoalKnown=false,rerouted=false;
unsigned progressIndex=0;
unsigned waitingTicket=0;
uint64_t requestedAt=0;
FieldControlsSnapshot messageGuard;
std::array<unsigned,4> scans{0xc8,0xcb,0xd0,0xcd};
unsigned diveScan=0; int diveButton=-1;
std::array<unsigned,8> swimManualScans{};
// Screen-reader modifiers: DIK_INSERT, DIK_NUMPAD0 (Numpad Insert) and DIK_CAPITAL.
// A key first pressed while one is held belongs to the reader until released.
constexpr unsigned readerModifierScans[]={0xd2,0x52,0x3a};
constexpr unsigned cancelScans[]={0x11,0x1e,0x1f,0x20,0xc8,0xd0,0xcb,0xcd,0x1c,0x01};
std::atomic<bool> readerModifier{false};
std::array<bool,256> readerOwned{},physicalDown{}; // DirectInput poll owner only
// Common 005E stops immediately. Its saved destination is only a candidate
// until the native battle flag confirms an encounter; restored control or a
// map change retires a nonbattle takeover. After battle, request the route on
// the first safe native field update. No elapsed-time arming or settling.
enum ResumePhase : int {ResumeNone,ResumeCandidate,ResumeBattle,ResumeAfter};
std::atomic<int> resumePhase{ResumeNone};
std::atomic<bool> resumeCancel{false};
std::atomic<AutoWalkResume> resumeHandler{nullptr};
unsigned resumeEpoch=0;
// Field identity when the walk was interrupted: room id and player position. A
// battle returns the player to the same room and spot; anything else (another
// map, a cutscene or script that moved the player) drops the resume.
uint16_t resumeRoom=0;Point resumeWhere;
constexpr double ResumeDriftUnits=22.26; // two steps
uint16_t currentRoom() {return read<uint16_t>(address(0xd2ca90),0xffff);}
bool sameResumeField() {
    const auto p=playerPosition();
    return resumeRoom!=0xffff && currentRoom()==resumeRoom &&
        std::hypot(std::hypot(p.x-resumeWhere.x,p.z-resumeWhere.z),p.y-resumeWhere.y)<=ResumeDriftUnits;
}
NativeRouteTarget walking; // native thread only: the destination of the current walk
constexpr unsigned octMasks[]={1,9,8,12,4,6,2,3}; // forward, left, backward, right
uint64_t nowMs() {
#ifdef FFX_READER_TEST
    return autoWalkClock();
#else
    return GetTickCount64();
#endif
}
const wchar_t* unsafeReason() {
    // Archived 86C840 reports active dialogue, as used by trial utilities.
    // Common 005E -> 871980 clears controller bit 2 and controlled actor;
    // Common 005D -> 871A50 restores them. This includes silent cutscenes.
    if(!setting(Setting::AutoWalk)) return L"setting disabled";
    switch(gameFocusState()) {
    case GameFocusState::Unavailable:return L"game focus unavailable";
    case GameFocusState::Foreign:return L"focus lost";
    case GameFocusState::InputDialog:return L"input dialog opened";
    case GameFocusState::Game:break;
    }
    if(inBattle()) return L"battle started";
    if(scene) return L"field unavailable";
    if(modMenuActive()) return L"menu opened";
    if(utilityConsoleActive()) return L"input console opened";
    return nativeFieldControlReason();
}
bool safe() {return !unsafeReason();}
const char* stopProducer() {
    // The mod menu accepts only mod feedback. Keep the ordinary Speech
    // setting and repeat history for stops outside that modal context.
    return modMenuActive() && setting(Setting::Speech)?"mod-auto-walk-stop":"auto-walk";
}
// Correct a late coast with measured input pulses and a released pose.
// The native input ramp needs the same drain as the panel controller.
struct Precision {bool active=false;unsigned drain=0,pulse=0,bits=0,sampleFrames=0;double stride=0,fullStride=0;Point seen,goal,sampleOrigin;} precision;
unsigned precisionInput(unsigned bits,const NavLeg& leg,Point player) {
    const auto distance=distanceXZ(player,leg.goal);
    // A cold start can inherit native momentum before we observe one stride.
    if(!precision.active && distance>std::max(11.13,1+PanelDrainFrames*precision.stride)) return bits;
    if(!precision.active || distanceXZ(precision.goal,leg.goal)>.01) {
        precision.active=true;precision.goal=leg.goal;precision.drain=PanelDrainFrames;precision.pulse=0;precision.sampleFrames=0;precision.fullStride=0;
    }
    if(precision.pulse) {
        if(bits==precision.bits) {--precision.pulse;return bits;}
        precision.pulse=0;precision.drain=PanelDrainFrames;precision.sampleFrames=0;
    }
    if(precision.drain) {--precision.drain;return 0;}
    // Ordinary corrections measure the complete pulse and coast; a maximum
    // partial frame alone made their short recovery window mostly neutral.
    if(precision.sampleFrames) {
        const double travel=distanceXZ(player,precision.sampleOrigin);const auto n=precision.sampleFrames;
        if(travel>.001) precision.fullStride=std::max(precision.stride,travel*8/(n*n-2));
        precision.sampleFrames=0;
    }
    if(bits!=precision.bits) precision.fullStride=0;
    // A two-frame pulse first exceeds native deadzone (64/256). Cardinal
    // pulses have total rise+coast displacement (n*n-2)/8 full-speed frames.
    // Four times the largest observed stride bounds a partly ramped sample.
    const auto stride=std::max(.01,precision.fullStride>0?precision.fullStride:4*precision.stride);
    unsigned frames=2;
    while(precision.stride>.001 && frames<8 && ((frames+1)*(frames+1)-2)*stride/8<std::max(0.0,distance-.1)) ++frames;
    precision.sampleOrigin=player;precision.sampleFrames=frames;
    precision.bits=bits;precision.pulse=frames-1;precision.drain=PanelDrainFrames;
    return bits;
}
bool arrivalReleased=false;Point arrivalPrevious;
// A settled worker observation can still precede the last native coast.
// Recover only along the final copied leg. Route searches stay on the worker.
constexpr uint64_t InteractionHomeMs=3000,InteractionHomeDeadlineMs=15000;
struct InteractionHome {
    uint64_t began=0,progressed=0;
    double best=0;
} home;
bool canHome(const NavLeg& leg,Point player) {
    const auto& zone=leg.target.zone;
    if(distanceXZ(leg.goal,leg.final)>.01 ||
        !inInteractionZone(zone,leg.goal)) return false;
    if(std::abs(player.y-leg.goal.y)>8) return false;
    if(zone.obstacleRadius<=0) return true;
    const double x=leg.goal.x-player.x,z=leg.goal.z-player.z,length=x*x+z*z;
    const auto obstacle=zone.obstacle;
    const double t=length>1e-8?std::clamp(((obstacle.x-player.x)*x+(obstacle.z-player.z)*z)/length,0.0,1.0):0;
    return std::hypot(player.x+t*x-obstacle.x,player.z+t*z-obstacle.z)>=zone.obstacleRadius+.5;
}
bool homeInteraction(const NavLeg& leg,Point player,uint64_t now,unsigned observationRevision) {
    const double distance=distanceXZ(player,leg.goal);
    if(!home.began) {
        // A replacement arrival ticket does not grant another recovery window.
        home={now,now,distance};
        // Recalibrate on correction pulses, excluding the approach stride.
        precision={};precision.seen=player;
    }
    if(distance<home.best-.1) {home.best=distance;home.progressed=now;}
    double pan=0,front=0;
    if(canHome(leg,player) && now-home.began<InteractionHomeDeadlineMs && now-home.progressed<InteractionHomeMs &&
        distance>.001 && relativeBearing({leg.goal.x-player.x,0,leg.goal.z-player.z},pan,front)) {
        const auto octantIndex=(static_cast<int>(std::round(std::atan2(pan,front)*4/3.14159265358979323846))+8)&7;
        progressGoal=leg.goal;last=player;arrivalReleased=false;
        mask=precisionInput(octMasks[octantIndex],leg,player);stamp=now;maskObservationRevision=observationRevision;
        return true;
    }
    recordLog("auto walk arrival outside: player %.3f %.3f, destination %.3f %.3f, distance %.3f, homing-ms %llu, no-progress-ms %llu, obstacle radius %.3f",
        player.x,player.z,leg.goal.x,leg.goal.z,distance,now-home.began,now-home.progressed,leg.target.zone.obstacleRadius);
    return false;
}
void retireDrivingTicket() {
    const auto ticket=navDrivingArrivalTicket.load(std::memory_order_acquire);
    if(!ticket || navArrivalResult.load(std::memory_order_acquire)/2!=ticket) navDrivingArrivalTicket.store(0,std::memory_order_release);
}
void announceStop(const wchar_t* spokenReason) {
    TextPlan announcement;prepareTextPlan(announcement,stopProducer(),false);
    announcement.headline=planConcat(announcement,planLiteral(announcement,L"Auto walk stopped: "),planLiteral(announcement,spokenReason));
    commitTextPlan(announcement);
}
bool stop(const char* reason,const wchar_t* spokenReason=nullptr,bool routeFailure=false) {
    const bool was=engaged.exchange(false),cancelled=cancel.exchange(false); mask=0; stamp=0;messageGuard={};arrivalReleased=false;home={};
    retireDrivingTicket();
    if(waitingTicket) {
        navReplanTicket.compare_exchange_strong(waitingTicket,0,std::memory_order_acq_rel);
        waitingTicket=0;
    }
    if(was) {
        const bool dialogue=!std::strcmp(reason,"dialogue");
        const bool controlLost=!std::strcmp(reason,"native player control disabled");
        const bool battleStop=(dialogue || controlLost || !std::strcmp(reason,"context") ||
            !std::strcmp(reason,"reset") || !std::strcmp(reason,"map changed")) && inBattle();
        if(dialogue && battleStop) spokenReason=L"battle started";
        if(spokenReason) recordLog("auto walk stopped: %s (%ls)",reason,spokenReason);
        else recordLog("auto walk stopped: %s",reason);
        if(!cancelled && setting(Setting::AutoWalk) && (controlLost || battleStop)) {
            // Keep the last field position and room, not a battle actor's pose.
            resumeCancel=false;resumeWhere=last;resumeEpoch=epoch;resumePhase=battleStop?ResumeBattle:ResumeCandidate;
        }
        else resumePhase=ResumeNone;
        if(spokenReason && (!routeFailure || claimNavRouteStopSpeech()))
            announceStop(epoch==generation()?spokenReason:L"map changed");
    }
    return was;
}
// A worker can retire input but cannot read the native route or capture its
// controls. The caller supplies ready speech only for the owner that stopped it.
bool requestStop(const char* reason) {
    manualRevision.fetch_add(1,std::memory_order_acq_rel);
    if(nativeGameThread()) return stop(reason);
    const bool was=engaged.exchange(false);
    cancel=true;mask=0;stamp=0;retireDrivingTicket();
    return was;
}
const wchar_t* const ControlDisabled=L"player control disabled";
bool retireResumeCandidate() {
    if(resumePhase.load()!=ResumeCandidate) return false;
    const auto reason=nativeFieldControlReason();
    if(resumeEpoch==generation() && currentRoom()==resumeRoom &&
        (scene || (reason && std::wcscmp(reason,ControlDisabled)==0))) return false;
    resumePhase=ResumeNone;return true;
}
bool messageAllowsAssist() {
    if(!messageGuard.candidate) return true;
    const auto state=classifyFieldControls(messageGuard);
    if(state==FieldControlsClassification::Pending) return false;
    if(state==FieldControlsClassification::Blocking) {stop("dialogue",L"dialogue");return false;}
    messageGuard={};return true;
}
unsigned command() {
    if(!messageAllowsAssist() || !engaged || cancel || navRouteObservationPending.load(std::memory_order_acquire) ||
        maskEpoch!=generation() || maskCollisionSerial!=navCollisionSerial() ||
        maskObservationRevision!=navRouteObservationRevision.load(std::memory_order_acquire) || !safe() || nowMs()-stamp.load()>250) return 0;
    const auto panelRevision=maskPanelRevision.load();
    if(panelRevision && !panelMovementFresh(panelRevision,maskPanelAt.load(),GetTickCount64())) return 0;
    return mask.load();
}
void textOpened(Event& e) {
    const auto slot=static_cast<unsigned>(e.args[0]);
    if(slot<8) {
        // Messages already copied the localized page on this same return.
        // Its worker classifies that owned packet. While pending, only synthetic
        // assistance is withheld; original/manual native input stays untouched.
        const auto window=read<uintptr_t>(address(0x14676b0)+slot*4);
        messageGuard=fieldControlsForSource(slot,read<uintptr_t>(window+0x94));
        if(messageGuard.candidate) {messageAllowsAssist();return;}
    }
    stop("dialogue",L"dialogue");
}
bool destinationTookControl() {
    NavLeg leg;
    if(!navLeg(leg)) return false;
    if(leg.target.resetTile) clearNavRoute();
    // An exit can fire before the worker publishes arrival. Test the
    // actual entry region or final point, never an intermediate waypoint.
    const auto player=playerPosition();
    const auto& zone=leg.target.zone;
    // The interpreter can take control on either side of the movement update.
    // Keep just the segment that delivered the current pose.
    if(leg.target.fieldExit) {
        if(std::abs(player.y-leg.final.y)>8) return false;
        const auto from=distanceXZ(last,player)>.1?last:lastMoveFrom;
        return crossedExitBoundary(zone,from,player);
    }
    if(!zone.talk && (leg.arrived || (zone.valid && inInteractionZone(zone,player)))) return true;
    return distanceXZ(leg.goal,leg.final)<.01 && std::abs(leg.goal.y-leg.final.y)<.01 &&
        distanceXZ(player,leg.final)<=1.0 && std::abs(player.y-leg.final.y)<=8;
}
void stopForControlLoss() {
    if(autoWalkActive() && destinationTookControl()) stop("arrived");
    else stop("native player control disabled",ControlDisabled);
}
void controlDisabled(Event& event) {
    if(!autoWalkActive() || !walking.fieldExit || epoch!=generation()) {stopForControlLoss();return;}
    if(navigationExitCallback(event,walking.worker) || destinationTookControl()) {stop("exit transfer");return;}
    stop("native player control disabled",ControlDisabled);
}
void controlRestored(Event&) {if(resumePhase.load()==ResumeCandidate && !inBattle()) resumePhase=ResumeNone;}
// Battle completion can run without intervening field-input updates. Confirm
// the candidate before native completion restores control or reloads the field.
void battleFinished(Event&) {if(resumePhase.load()==ResumeCandidate && !retireResumeCandidate()) resumePhase=ResumeBattle;}
// Input before the next field update must still cancel once the native battle
// flag clears. Battle commands and result confirmation keep the destination.
void cancelFieldResume() {if(resumePhase.load()!=ResumeNone && !inBattle()) resumeCancel=true;}
}
void setNavigationInputAssist(NavigationKeyboardAssist keyAssist,NavigationControllerAssist padAssist) { keyboardAssist=keyAssist;controllerAssist=padAssist; }
void suspendAutoWalk() {
    if(requestStop("reset")) output(L"Auto walk stopped: field reset",false,stopProducer());
}
void finishPedestalApproach() {
    cancelFieldResume();
    requestStop("pedestal push");
}
void stopAutoWalk() {
    cancelFieldResume();
    // Selection, arrival and pedestal ownership changes are silent handoffs.
    requestStop("cancelled");
}
void cancelAutoWalkResume() {if(resumePhase.load()!=ResumeNone) resumeCancel=true;}
bool toggleAutoWalkOff() {
    if(!autoWalkActive() && !bevelleRailAutoActive() && resumePhase.load()==ResumeNone) return false;
    noteBevelleRailInput();
    cancelAutoWalkResume();
    requestStop("cancelled");output(L"Auto walk stopped: cancelled",true,stopProducer());return true;
}
void releaseAutoWalk() {
    if(requestStop("route lost") && claimNavRouteStopSpeech()) output(L"Auto walk stopped: route lost",false,stopProducer());
}
bool autoWalkResumePending() {const int phase=resumePhase.load();return phase==ResumeBattle || phase==ResumeAfter;}
void setAutoWalkResume(AutoWalkResume handler) {resumeHandler=handler;}
unsigned autoWalkInputRevision() {return manualRevision.load(std::memory_order_acquire);}
bool autoWalkActive() { return engaged && !cancel; }
void startAutoWalk(const NavLeg& leg) {
    resumePhase=ResumeNone;resumeCancel=false;
    stop("new route",L"new route");
    const auto unsafe=unsafeReason();
    if(unsafe || navRouteObservationPending.load(std::memory_order_acquire) ||
        leg.collisionSerial!=navCollisionSerial() || leg.epoch!=generation() ||
        leg.pendingObservation || leg.pendingCollision || leg.arrived || leg.target.inactive || leg.target.butterfly) {
        // ArmAndStart can lose the route between validation and this second read.
        // Retire an idle arm, but leave a held approach to its native owner.
        const auto push=capturePedestalNavigationState();
        if(!push.held) {
            if(push.armed) cancelPedestal();
            if(unsafe) announceStop(unsafe);
            else output(L"Auto walk unavailable: the route changed. Request the path again.",false,"auto-walk");
        }
        return;
    }
    diveScan=configuredActionKeyboardScan(5);
    for(unsigned i=0;i<4;++i) {
        const auto keys=configuredActionKeyboardScans(i+4);
        swimManualScans[i*2]=keys[0]; swimManualScans[i*2+1]=keys[1];
    }
    diveButton=configuredActionControllerButton(5);
    if(leg.target.swimDepth && ((nativeInputUsesController() && diveButton<0) || (!nativeInputUsesController() && !diveScan))) {
        output(L"Auto walk unavailable: Dive has no configured control",false,"auto-walk"); return;
    }
    if(leg.panelRevision && !panelMovementFresh(leg.panelRevision,leg.panelCapturedAt,GetTickCount64())) {output(noSafePanelRoute,false,"auto-walk");return;}
    walking=leg.target;resumeRoom=currentRoom();
    maskPanelRevision=leg.panelRevision;maskPanelAt=leg.panelCapturedAt;
    panelDrain=PanelDrainFrames;panelPulse=panelBits=0;panelPendingSince=0;
    panelStride=0;panelSeen=playerPosition();panelWorker=leg.target.worker;panelLocal=leg.target.panelLocal;panelId=leg.target.id;
    epoch=generation(); maskEpoch=epoch; previous=0; octant=-1; best=-1;collisionPendingSince=0;approachPressed=true;
    const auto now=nowMs(); improved=movingSince=now; unstickUntil=0;
    lastMoveFrom=last=approachFrom=approachPrevious=playerPosition();cancel=false;
    precision={};precision.seen=last;progressGoalKnown=rerouted=false;waitingTicket=0;
    navDrivingArrivalTicket.store(leg.arrivalTicket,std::memory_order_release);engaged=true;
    scans=movementKeys();
    if(leg.standCorrection && !leg.panelRevision) {updateAutoWalk();return;}
    TextPlan announcement;prepareTextPlan(announcement,"auto-walk",false);
    announcement.headline=planConcat(announcement,planLiteral(announcement,L"Auto walking to "),planLiteral(announcement,leg.target.name.data()));
    const bool queued=commitTextPlan(announcement);
    // A panel walk starts only after its announcement is queued, and on the
    // next native input update rather than inside this call.
    if(leg.panelRevision) {
        if(!queued) {engaged=false;maskPanelRevision=0;output(noSafePanelRoute,false,"auto-walk");}
        return;
    }
    updateAutoWalk();
}
void serviceResume() {
    const int phase=resumePhase.load();if(phase==ResumeNone) return;
    if(resumeCancel.exchange(false) || !setting(Setting::AutoWalk)) {resumePhase=ResumeNone;return;}
    if(retireResumeCandidate()) return;
    if(inBattle()) {resumePhase=ResumeBattle;return;}
    if(phase==ResumeCandidate) return;
    // A battle may reload its own field. Accept that generation at battle end;
    // any subsequent reset retires the pending request, even in the same room.
    if(phase==ResumeBattle) {resumePhase=ResumeAfter;resumeEpoch=generation();}
    if(resumeEpoch!=generation()) {resumePhase=ResumeNone;return;}
    if(!safe() || !nativeReaderResourcesReady()) return;
    if(!sameResumeField()) {resumePhase=ResumeNone;recordLog("auto walk resume dropped: room or position changed");return;}
    resumePhase=ResumeNone;
    const auto handler=resumeHandler.load();
    recordLog("auto walk resume after battle: %s",handler && handler(walking)?"requested":"unavailable");
}
void updateAutoWalk() {
    if(!engaged) serviceResume();
    // Retire before consulting dialogue guards from the previous map.
    if(engaged && epoch!=generation()) {stop("map changed",L"map changed");return;}
    if(!messageAllowsAssist()) {mask=0;return;}
    if(!engaged) return;
    const auto now=nowMs();
    if(cancel) {stop("player input",L"player input");return;}
    if(const auto reason=unsafeReason()) {
        stop(std::wcscmp(reason,ControlDisabled)==0?"native player control disabled":"context",reason);return;
    }
    if(previous && now-previous>600) {stop("field update interrupted",L"game paused");return;}
    previous=now;
    const auto observationRevision=navRouteObservationRevision.load(std::memory_order_acquire);
    if(waitingTicket && now-requestedAt>600) {stop("route update unavailable",L"route blocked",true);return;}
    if(navRouteObservationPending.load(std::memory_order_acquire)) {mask=0;arrivalReleased=false;return;}
    NavLeg leg;
    if(!navLeg(leg)) { stop("route lost",maskPanelRevision.load()?L"floor panel route unavailable. Walk manually.":L"route lost",true); return; }
    if(bool(leg.panelRevision)!=bool(maskPanelRevision.load()) || (leg.panelRevision &&
        (leg.target.worker!=panelWorker || leg.target.panelLocal!=panelLocal || leg.target.id!=panelId ||
         GetTickCount64()-leg.panelCapturedAt>250))) {
        stop("floor panel facts expired",L"floor panel state changed or unavailable. Walk manually.",true);return;
    }
    if(leg.panelRevision && floorPanelScriptActive.load()) {mask=0;panelPulse=0;panelDrain=PanelDrainFrames;return;}
    if(leg.panelRevision && leg.arrived) {stop("arrived");return;}
    if(leg.panelRevision && leg.panelRevision!=floorPanelRevision.load()) {
        if(mask.exchange(0)) {panelPulse=0;panelDrain=PanelDrainFrames;}
        else if(panelDrain) --panelDrain;
        if(!panelPendingSince) {panelPendingSince=now;refreshNavCollision();}
        else if(now-panelPendingSince>=250) stop("floor panel update pending",L"floor panel state unavailable. Walk manually.",true);
        return;
    }
    panelPendingSince=0;
    maskPanelRevision=leg.panelRevision;maskPanelAt=leg.panelCapturedAt;
    navDrivingArrivalTicket.store(leg.arrivalTicket,std::memory_order_release);
    if(waitingTicket) {
        mask=0;
        if(leg.arrivalTicket==waitingTicket || leg.pendingObservation || leg.pendingCollision) return;
        waitingTicket=0;octant=-1;unstickUntil=0;movingSince=now;progressGoalKnown=false;
    }
    if(leg.pendingObservation) {mask=0;arrivalReleased=false;return;}
    // Withhold only synthetic input while the worker rebuilds a changed gate.
    // No wait occurs on this owner. An unavailable result stops immediately;
    // a pending result has the existing600ms field-recovery bound.
    if(leg.pendingCollision) {
        mask=0;
        if(!collisionPendingSince) collisionPendingSince=now;
        else if(now-collisionPendingSince>600) stop("collision route update unavailable",L"route blocked",true);
        return;
    }
    if(collisionPendingSince) {collisionPendingSince=0;octant=-1;unstickUntil=0;movingSince=improved=now;best=-1;}
    maskCollisionSerial=leg.collisionSerial;
    if(leg.target.inactive) { stop("destination inactive",L"destination inactive",true); return; }
    if(!leg.arrived && leg.epoch!=epoch) { stop("map changed",L"map changed"); return; }
    const auto player=playerPosition();
    if(!std::isfinite(player.x) || !std::isfinite(player.y) || !std::isfinite(player.z)) { stop("unreadable player",L"player position unavailable"); return; }
    const double delta=distanceXZ(player,last);
    if(delta>55.65) { stop("player relocated",L"player relocated"); return; }
    precision.stride=std::max(precision.stride,distanceXZ(player,precision.seen));precision.seen=player;
    panelStride=std::max(panelStride,distanceXZ(player,panelSeen));panelSeen=player;
    double panelSlack=0;
    if(leg.panelRevision) {
        // The worker has already subtracted the copied collision body radius.
        // Native input uses only the certified tube around this one segment.
        const double dx=leg.goal.x-leg.start.x,dz=leg.goal.z-leg.start.z,len=dx*dx+dz*dz;
        const double t=len?std::clamp(((player.x-leg.start.x)*dx+(player.z-leg.start.z)*dz)/len,0.0,1.0):0;
        const Point nearest{leg.start.x+t*dx,player.y,leg.start.z+t*dz};
        panelSlack=leg.panelCorridor-distanceXZ(nearest,player);
        if(panelSlack<=0) {stop("floor panel clearance",L"floor panel too close. Walk manually.",true);return;}
    }
    if(leg.arrived) {
        const auto& target=leg.target;
        if(target.butterfly || target.swimDepth || !target.zone.valid || target.zone.crossing) {
            if(!target.butterfly && !target.swimDepth) faceNavigationTarget(target);
            stop("arrived");return;
        }
        mask=0;
        const bool outside=target.zone.talk && !inInteractionZone(target.zone,player);
        if(outside) {
            if(homeInteraction(leg,player,now,observationRevision)) return;
        } else {
            if(!arrivalReleased) {arrivalReleased=true;arrivalPrevious=player;return;}
            if(distanceXZ(player,arrivalPrevious)>.05) {arrivalPrevious=player;return;}
        }
        if(outside || (!faceNavigationTarget(target) && (!target.pushControl || target.zone.talk))) {
            reportNavArrival(leg,false);
            stop("arrived outside the interaction zone",L"not in interaction range");return;
        }
        reportNavArrival(leg,true);
        stop("arrived");return;
    }
    arrivalReleased=false;
    if(leg.target.swimDepth) {
        if(!swimmingGoalActive(leg.target) || player.y>250) { stop("swimming transition",L"swimming transition"); return; }
        const double depth=std::max(0.0,251-player.y)+distanceXZ(player,leg.final);
        if(best<0 || depth<best-1) { best=depth; improved=now; }
        else if(now-improved>=15000) { stop("no diving progress",L"no diving progress"); return; }
        last=player;
        if(distanceXZ(player,leg.goal)<=.1) {mask=16;stamp=now;maskObservationRevision=observationRevision;return;}

    }
    if(!leg.target.swimDepth) {
        if(delta>.1) { lastMoveFrom=last;last=player; movingSince=now; }
        // A connected detour may lead away from the destination for a
        // whole leg. Only progress toward the current waypoint counts.
        if(!progressGoalKnown || progressIndex!=leg.waypoint) {
            progressIndex=leg.waypoint;progressGoalKnown=true;best=-1;
        }
        progressGoal=leg.goal;
        const double distance=distanceXZ(player,leg.goal);
        const bool blocked=now-movingSince>1800 && now>=unstickUntil;
        if(best<0 || distance<best-1) { best=distance; improved=now; }
        // Rebuild against the owned destination itself, including a named
        // recess sharing a worker with a push. Never replay a command by name.
        if((blocked || now-improved>=15000) && !rerouted && leg.arrivalTicket && !leg.panelRevision &&
            !leg.target.butterfly && !leg.target.pushControl && leg.target.zone.valid && leg.target.zone.talk && !leg.target.zone.crossing) {
            rerouted=true;waitingTicket=leg.arrivalTicket;requestedAt=now;mask=0;
            navReplanTicket.store(waitingTicket,std::memory_order_release);
            refreshNavCollision();
            recordLog("auto walk replan ticket=%u player=%.2f,%.2f,%.2f goal=%.2f,%.2f,%.2f",
                waitingTicket,player.x,player.y,player.z,leg.goal.x,leg.goal.y,leg.goal.z);
            return;
        }
        else if(now-improved>=15000) {
#ifdef FFX_DEV_UTILITIES
            recordLog("auto walk stalled player=%.2f,%.2f,%.2f goal=%.2f,%.2f,%.2f final=%.2f,%.2f,%.2f best=%.2f",
                player.x,player.y,player.z,leg.goal.x,leg.goal.y,leg.goal.z,leg.final.x,leg.final.y,leg.final.z,best);
#endif
            stop("no progress",L"no progress");return;
        }
    }
    if(!leg.target.swimDepth && now-movingSince>1800 && now>=unstickUntil) {
        if(leg.panelRevision) {stop("floor panel route stalled",L"safe floor panel route blocked. Walk manually.",true);return;}
        if(leg.target.butterfly) { stop("butterfly route stalled",L"butterfly route stalled"); return; }
        refreshNavCollision();
        if(!navLeg(leg) || leg.arrived) { stop("replan unavailable",L"route blocked",true); return; }
        if(leg.pendingObservation || leg.pendingCollision) {mask=0;return;}
        const bool stand=leg.target.pushControl==4 || leg.target.zone.obstacleRadius>0;
        if(!stand) unstickRight=!unstickRight;
        unstickUntil=stand?0:now+700;movingSince=now;
        recordLog("auto walk %s at %.2f %.2f %.2f",stand?"pedestal replan":"bounded sidestep/replan",player.x,player.y,player.z);
    }
    Point steer=leg.goal;
    const auto x=leg.goal.x-leg.start.x,z=leg.goal.z-leg.start.z,length2=x*x+z*z;
    const auto& zone=leg.target.zone;
    const bool finalStand=(leg.target.pushControl==3 || leg.target.pushControl==4) && zone.valid && zone.shape==3 && !zone.talk &&
        distanceXZ(leg.goal,leg.final)<.01 && distanceXZ(player,leg.final)<12;
    if(finalStand) steer=zone.center;
    else if(length2>.001) {
        const auto t=std::clamp(((player.x-leg.start.x)*x+(player.z-leg.start.z)*z)/length2,0.0,1.0);
        Point nearest{leg.start.x+t*x,player.y,leg.start.z+t*z};
        if(distanceXZ(nearest,player)>.35) {
            const auto lead=std::min(1.0,t+2/std::sqrt(length2));
            steer={leg.start.x+lead*x,player.y,leg.start.z+lead*z};
        }
    }
    double pan=0,front=0;
    if(!relativeBearing({steer.x-player.x,0,steer.z-player.z},pan,front)) { stop("camera unavailable",L"camera unavailable"); return; }
    const auto degrees=std::atan2(pan,front)*180/3.14159265358979323846;
    int desired=(static_cast<int>(std::round(degrees/45))+8)&7;
    if(!finalStand && !leg.panelRevision && octant>=0 && desired!=octant) {
        auto difference=degrees-octant*45; while(difference>180) difference-=360; while(difference< -180) difference+=360;
        const int gap=std::abs(desired-octant);
        if(std::abs(difference)<=32.5 || ((gap==1 || gap==7) && now-octantSince<250)) desired=octant;
    }
    if(desired!=octant) { octant=desired; octantSince=now; }
    if(now<unstickUntil) desired=(desired+(unstickRight?2:6))&7;
    // Live Djose: a full-speed run coasts 6-10 units after release, past a
    // socket face or switch box. Near a precise talk target, step the way a
    // player taps: hold until the native pose moves, then release until it
    // rests. A press is never dropped before the game has read it.
    if((finalStand && leg.target.pushControl==4) ||
        (zone.talk && zone.preciseTalk && distanceXZ(leg.goal,leg.final)<2 && distanceXZ(player,leg.final)<12)) {
        if(!approachPressed && distanceXZ(player,approachPrevious)<=.05) {approachPressed=true;approachFrom=player;}
        else if(approachPressed && distanceXZ(player,approachFrom)>=.3) approachPressed=false;
        approachPrevious=player;
        if(!approachPressed) {mask=0;stamp=now;maskObservationRevision=observationRevision;return;}
    } else {approachPressed=true;approachFrom=approachPrevious=player;}
    // Keep movement through input polls until the copied endpoint requests a
    // release. Its subsequent stationary pose owns the socket handoff.
    if(leg.panelRevision) {
        // Native 82D180 ramps by 32/256 per field frame. Start from rest,
        // bound the whole pulse including coast, then drain before turning.
        const auto bits=octMasks[desired];
        if(panelPulse && panelBits!=bits) panelPulse=0;
        if(!panelPulse && panelDrain) {--panelDrain;mask=0;stamp=now;maskObservationRevision=observationRevision;return;}
        if(!panelPulse) {
            unsigned frames=2;
            const auto stride=4*panelStride; // A cold two-frame pulse reaches 64/256.
            const auto travel=[&](unsigned n) {return std::sqrt(2.0)*stride*(n*n-2)/8;};
            // Two frames from rest peak at 64/256. Adjacent 32/256 frames
            // stay below deadzone 48 even diagonally. 1.65 units is the
            // digital walking stride per field frame.
            const auto bound=stride>0?travel(frames):std::sqrt(2.0)*1.65*64/256;
            if(bound>=panelSlack) {stop("floor panel pulse clearance",L"floor panel too close. Walk manually.",true);return;}
            const auto room=std::min(panelSlack,distanceXZ(player,leg.goal));
            while(stride>0 && frames<8 && travel(frames+1)<room) ++frames;
            panelBits=bits;panelPulse=frames;panelDrain=PanelDrainFrames;
        }
        --panelPulse;mask=panelBits;stamp=now;maskObservationRevision=observationRevision;return;
    }
    mask=octMasks[desired] | (leg.target.swimDepth?16u:0u); stamp=now;
    maskObservationRevision=observationRevision;
}
void autoWalkReaderModifier(bool held) {readerModifier=held;}
bool autoWalkReaderChord(unsigned vk) {
    return readerModifier && (autoWalkActive() || resumePhase.load()!=ResumeNone) &&
        (vk=='W' || vk=='A' || vk=='S' || vk=='D' || vk==VK_UP || vk==VK_DOWN ||
            vk==VK_LEFT || vk==VK_RIGHT || vk==VK_ESCAPE || vk==VK_RETURN);
}
void autoWalkPlayerInput(unsigned vk) {
    pedestalPlayerInput(vk);
    if(pedestalConsentVk(vk) || readerModifier) return;
    const bool movement=vk=='W' || vk=='A' || vk=='S' || vk=='D' || vk==VK_UP || vk==VK_DOWN || vk==VK_LEFT || vk==VK_RIGHT;
    if(movement || vk==VK_ESCAPE) cancelFieldResume();
    if(movement || vk==VK_ESCAPE || vk==VK_RETURN) {
        manualRevision.fetch_add(1,std::memory_order_acq_rel);
        noteBevelleRailInput();
        cancel=true; mask=0;
    }
}
void autoWalkPlayerKeyboard(uint8_t* keys);
// A key pressed while the mod menu is open stays the menu's until it is released, so
// the Enter that picks "Read path to current step" does not cancel the walk it starts.
// Auto walk and the pedestal approach see only the player's keys.
void autoWalkKeyboard(uint8_t* keys) {
    static std::array<bool,256> menuHeld{};
    std::array<uint8_t,256> menuKeys{};
    const bool menu=modMenuActive();
    for(unsigned i=0;i<256;++i) {
        menuHeld[i]=(keys[i]&0x80) && (menuHeld[i] || menu);
        if(menuHeld[i]) {menuKeys[i]=keys[i];keys[i]=0;}
    }
    autoWalkPlayerKeyboard(keys);
    for(unsigned i=0;i<256;++i) if(menuHeld[i] && !keys[i]) keys[i]=menuKeys[i];
}
void autoWalkPlayerKeyboard(uint8_t* keys) {
    pedestalKeyboardInput(keys);
    bool modifier=false;
    for(unsigned scan:readerModifierScans) if(keys[scan]&0x80) modifier=true;
    for(unsigned i=0;i<256;++i) {
        const bool down=(keys[i]&0x80)!=0;
        readerOwned[i]=down && (readerOwned[i] || (modifier && !physicalDown[i]));
        physicalDown[i]=down;
    }
    const auto player=[&](unsigned scan) {return (keys[scan]&0x80) && !readerOwned[scan];};
    bool physical=false;
    for(unsigned scan:cancelScans) if(player(scan) && !pedestalConsentKey(scan)) physical=true;
    for(unsigned scan:scans) if(player(scan) && !pedestalConsentKey(scan)) physical=true;
    if(physical) {manualRevision.fetch_add(1,std::memory_order_acq_rel);noteBevelleRailInput();}
    bool moved=false;
    for(unsigned scan:cancelScans) if(scan!=0x1c && scan!=0x01 && player(scan)) moved=true;
    for(unsigned scan:scans) if(player(scan)) moved=true;
    if(moved || player(0x01)) cancelFieldResume();
    if(const auto assist=keyboardAssist.load()) assist(keys);
    if(!engaged) return;
    // Raw physical buffer is checked before adding configured movement bits. Held-state
    // edge tracking must retain this original buffer, never injected keys.
    for(unsigned scan:cancelScans)
        if(player(scan) && !pedestalConsentKey(scan)) { cancel=true; mask=0; return; }
    const auto bits=command();
    for(unsigned i=0;i<scans.size();++i) if(player(scans[i])) { cancel=true; mask=0; return; }
    if(mask.load()&16) for(auto scan:swimManualScans) if(scan && player(scan)) { cancel=true; mask=0; return; }
    // A reader chord such as Insert+Down must not steer the character either.
    const auto strip=[&](unsigned scan) {if(scan && readerOwned[scan]) keys[scan]=0;};
    for(unsigned scan:cancelScans) strip(scan);
    for(unsigned scan:scans) strip(scan);
    for(unsigned scan:swimManualScans) strip(scan);
    if(bits&16) {
        if(diveScan) keys[diveScan]|=0x80; else { cancel=true; mask=0; }
    }
    for(unsigned i=0;i<scans.size();++i) if(bits&(1u<<i)) keys[scans[i]]|=0x80;
}
void autoWalkController(pad::State& state) {
    const auto consent=pedestalConsentButtons();
    const bool physical=std::abs(int(state.lx))>=5000 || std::abs(int(state.ly))>=5000 ||
        std::abs(int(state.rx))>=5000 || std::abs(int(state.ry))>=5000 ||
        (state.lt>=30 && !(consent&pad::bit(pad::LT))) || (state.rt>=30 && !(consent&pad::bit(pad::RT))) || (state.held&~consent);
    if(physical) {manualRevision.fetch_add(1,std::memory_order_acq_rel);noteBevelleRailInput();}
    if(std::abs(int(state.lx))>=5000 || std::abs(int(state.ly))>=5000 ||
        (state.held&(pad::bit(pad::Up)|pad::bit(pad::Down)|pad::bit(pad::Left)|pad::bit(pad::Right)))) cancelFieldResume();
    if(const auto assist=controllerAssist.load()) assist(state);
    if(!engaged) return;
    const bool manual=std::abs(int(state.lx))>=5000 || std::abs(int(state.ly))>=5000 ||
        std::abs(int(state.rx))>=5000 || std::abs(int(state.ry))>=5000 ||
        (state.lt>=30 && !(consent&pad::bit(pad::LT))) || (state.rt>=30 && !(consent&pad::bit(pad::RT)));
    if(manual || (state.held&~consent)) { cancel=true; mask=0; return; }
    if(messageGuard.candidate && classifyFieldControls(messageGuard)==FieldControlsClassification::Pending) return;
    if(maskCollisionSerial!=navCollisionSerial()) return;
    const auto bits=command();
    if(!bits) return;
    if(bits&16) {
        if(diveButton<0) { cancel=true; mask=0; return; }
        if(diveButton==pad::LT) state.lt=255;
        else if(diveButton==pad::RT) state.rt=255;
        else state.held|=pad::bit(diveButton);
    }
    state.lx=static_cast<int16_t>((bits&8?24000:0)-(bits&2?24000:0));
    state.ly=static_cast<int16_t>((bits&1?24000:0)-(bits&4?24000:0));
}
namespace {
void movementModeBefore(Event& e) {
    e.before[0]=e.args[0]==read<uintptr_t>(address(0xf00740)) && read<uint8_t>(e.args[0]+0x185)!=e.args[1];
}
void movementModeAfter(Event& e) { if(e.before[0]) { stop("movement mode changed",L"movement mode changed"); resetNavAudio(); } }
}
void installAutoWalk() {
    hook(0x42b260,movementModeBefore,movementModeAfter);
    // Inspect the installed source after the native language selection.
    // The native dialogue/control guard already blocks injection mid-call.
    hook(0x4b8980,nullptr,textOpened);
    hook(0x471980,controlDisabled,nullptr); // verified native player-control disable
    hook(0x471a50,nullptr,controlRestored); // Common 005D ends a nonbattle takeover
    hook(0x382730,battleFinished,nullptr); // verified native battle completion
}
}
