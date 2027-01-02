#include "nav_audio.hpp"
#include "floor_panels.hpp"
#include "auto_walk.hpp"
#include "field_controls.hpp"
#include "utilities.hpp"
#include "mod_menu.hpp"
#include "nav_format.hpp"
#include "navigation_scene.hpp"
#include "navigation_observations.hpp"
#include "owned_nav_target.hpp"
#include "nonblocking_snapshots.hpp"
#include "process_storage.hpp"
#include "camera_direction.hpp"
#include "navigation_events.hpp"
#include "settings.hpp"
#include "menu_list_text.hpp"
#include "butterfly_paths.hpp"
#include "butterfly_navigation.hpp"
#include "wall_cues.hpp"
#include "log_capture.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
namespace ffx {
namespace {
constexpr unsigned Domain=11,Slots=4,PointLimit=65536,Writing=0x80000000u;
constexpr unsigned MissingObservations=2;
struct RouteCapture {OwnedNavTarget target;std::array<Point,PointLimit> points;unsigned count=0,epoch=0,revision=0,collisionSerial=0;};
enum : unsigned {RoutePacket,TargetPacket,CameraPacket};
struct Packet {unsigned kind=RoutePacket,slot=0,ticket=0;};
struct CameraCapture {unsigned kind=CameraPacket;nav::CopiedCamera camera;unsigned revision=0,serial=0,audioContext=0,collisionSerial=0,epoch=0;};
std::atomic<unsigned> cameraSerial{0};
async::AtomicSnapshot<CameraCapture> latestCamera;
ProcessStorage<std::array<RouteCapture,Slots>> captures;
std::array<std::atomic<unsigned>,Slots> tickets{};
std::atomic<unsigned> nextTicket{0},clearRevision{1};
unsigned nextArrivalTicket=0; // preparation owner only
std::atomic<bool> known{false};
std::atomic<DWORD> preparationOwner{0};
bool onOwner() {return !nativeGameThread() && preparationOwner.load(std::memory_order_acquire)==GetCurrentThreadId();}
struct LegSnapshot {NavLeg leg;unsigned revision=0,valid=0;};
async::AtomicSnapshot<LegSnapshot> publishedLeg;
// The leg is about 60 KB, so a game-thread read can overlap a worker publish and fail.
// The worker skips republishing an unchanged leg, and the game thread keeps its last
// whole read until the next one. That copy may withhold input but cannot steer.
std::array<unsigned char,sizeof(LegSnapshot)> lastPublished{};
LegSnapshot heldLeg;
void publishSnapshot(LegSnapshot& p) {
    if(!std::memcmp(lastPublished.data(),&p,sizeof(p))) return;
    std::memcpy(lastPublished.data(),&p,sizeof(p));publishedLeg.publish(p);
}
void publishEmpty() {LegSnapshot p;std::memset(&p,0,sizeof(p));publishSnapshot(p);}
struct State {
    Mesh collision;
    std::vector<Entity> live;
    std::vector<Point> legs;
    size_t nextLeg=1;
    std::wstring destination,pedestal;
    Entity target;
    Point player;
    unsigned epoch=0,revision=0,routeEpoch=0,audioContext=0,collisionSerial=0,routeCollisionSerial=0;
    nav::CollisionSnapshot copiedCollision,routeCollision;
    Point settlePosition;
    unsigned observationSerial=0,settleObservation=0,heldDirection=0;
    int heldPushWorker=-1;
    bool arrived=false,arrivalReported=false,awaitingRest=false,allowed=false,ready=false;
    // The game took player control during this route, such as a floor control scene.
    bool activationContact=false;
    // Consecutive complete, controllable field observations without the target.
    unsigned missing=0,arrivalTicket=0,languageIndex=1;
    bool corrected=false,fieldAdapter=false;
    speechq::Header header{};
    nav::CopiedCamera camera;
} ;
ProcessStorage<State> state;
State& owned() {return state.get();}
void release(unsigned slot,unsigned ticket) {if(slot<Slots) tickets[slot].compare_exchange_strong(ticket,0,std::memory_order_release,std::memory_order_relaxed);}
void clearOwned() {
    auto& s=owned();s.legs.clear();s.destination.clear();s.target={};s.routeEpoch=0;s.nextLeg=1;s.arrived=s.arrivalReported=s.awaitingRest=s.activationContact=false;
    s.revision=clearRevision.load(std::memory_order_acquire);known=false;publishEmpty();navRouteObservationPending=false;
}
bool current() {return state.ready() && owned().epoch==generation() && owned().revision==clearRevision.load(std::memory_order_acquire);}
void reconcile() {if(state.ready() && !current()) {clearOwned();owned().ready=false;}}
void publishLeg() {
    auto& s=owned();if(s.fieldAdapter) return;
    LegSnapshot p;std::memset(&p,0,sizeof(p));p.revision=s.revision;
    if(s.legs.size()>1 && s.nextLeg<s.legs.size() && !s.destination.empty() && (s.routeEpoch==s.epoch || s.arrived)) {
        p.valid=1;p.leg.start=s.legs[s.nextLeg-1];p.leg.goal=s.legs[s.nextLeg];p.leg.final=s.legs.back();p.leg.epoch=s.epoch;p.leg.arrived=s.arrived;p.leg.collisionSerial=s.routeCollisionSerial;
        p.leg.arrivalTicket=s.arrivalTicket;p.leg.waypoint=static_cast<unsigned>(s.nextLeg);
        p.leg.pendingObservation=!s.allowed || s.missing!=0 || s.awaitingRest;
        if(s.collision.panels.required) {
            const auto& panels=s.collision.panels;
            if(!panels.ready || !panelFactsFresh(panels.revision,panels.capturedAt,GetTickCount64())) {publishEmpty();return;}
            p.leg.panelRevision=panels.revision;p.leg.panelCapturedAt=panels.capturedAt;
            p.leg.panelCorridor=panelLegCorridor(panels,s.target.panelLocal,p.leg.start,p.leg.goal)-panels.radius;
        }
        OwnedNavTarget copied;if(!captureOwnedNavTarget(s.target,copied)) {publishEmpty();return;}
        if(s.target.onwardInstruction) std::copy_n(s.destination.c_str(),s.destination.size()+1,copied.native.name.begin());
        p.leg.target=copied.native;
        p.leg.standCorrection=s.arrivalReported && s.target.pushControl==4;
    }
    publishSnapshot(p);
}
void emit(std::wstring text,const char* producer) {speechq::emitOwned(std::move(text),owned().header,producer,false,false);}
bool sameShape(const InteractionShape& a,const InteractionShape& b) {
    return a.valid==b.valid && a.shape==b.shape && a.crossing==b.crossing && a.talk==b.talk && a.preciseTalk==b.preciseTalk && a.worker==b.worker &&
        distanceXZ(a.center,b.center)<.1 && std::abs(a.center.y-b.center.y)<.1 && distanceXZ(a.end,b.end)<.1 &&
        std::abs(a.end.y-b.end.y)<.1 && std::abs(a.range-b.range)<.1 && std::abs(a.height-b.height)<.1 &&
        std::abs(a.width-b.width)<.1 && std::abs(a.depth-b.depth)<.1 && std::abs(a.angle-b.angle)<.0001 && std::abs(a.viewAngle-b.viewAngle)<.0001;
}
bool sameTarget(const Entity& a,const Entity& b) {
    if(a.actor!=b.actor || a.worker!=b.worker || a.id!=b.id || a.pushControl!=b.pushControl || a.pushLocal!=b.pushLocal) return false;
    const auto& x=a.zone;const auto& y=b.zone;
    bool equal=sameShape(x,y) && x.competing.size()==y.competing.size() && std::abs(x.contactRadius-y.contactRadius)<.1 &&
        x.pedestalSide==y.pedestalSide &&
        distanceXZ(x.approach,y.approach)<.1 && distanceXZ(x.obstacle,y.obstacle)<.1 && std::abs(x.obstacleRadius-y.obstacleRadius)<.1 &&
        std::abs(x.contactMinY-y.contactMinY)<.1 && std::abs(x.contactMaxY-y.contactMaxY)<.1;
    for(size_t i=0;equal && i<x.competing.size();++i) equal=sameShape(x.competing[i],y.competing[i]);
    return equal && a.swimReady==b.swimReady && std::abs(a.swimClearance-b.swimClearance)<.1 && a.swimApproach==b.swimApproach &&
        a.inactive==b.inactive && distanceXZ(a.position,b.position)<.1 && std::abs(a.position.y-b.position.y)<.1;
}
bool sameHeldStand(const State& s,const Entity& target) {
    return s.heldPushWorker>=0 && target.worker==s.heldPushWorker && (target.pushControl==3 || target.pushControl==4) && !target.zone.talk &&
        target.worker==s.target.worker && target.pushControl==s.target.pushControl && target.id==s.target.id && target.actor==s.target.actor;
}
void setRoute(const std::vector<Point>& points,const Entity& target,bool newRoute=false) {
    reconcile();auto& s=owned();if(!sameHeldStand(s,target)) s.arrivalReported=false;
    if(s.collision.panels.required || target.panelLocal) {
        auto safe=panelSafeRoute(s.collision,target,points);
        if(safe.empty()) {loseNavRoute(L"no safe route around active panels");return;}
        s.legs=std::move(safe);
    } else s.legs=points;
    s.epoch=generation();s.nextLeg=1;s.routeEpoch=s.epoch;s.arrived=false;s.activationContact=false;s.missing=0;
    s.awaitingRest=s.corrected=false;
    s.arrivalTicket=nextArrivalTicket=nextArrivalTicket%0x7fffffff+1;
#ifdef FFX_DEV_UTILITIES
    // Log only bounded route data on the preparation owner. Distance speech
    // uses X/Z, while a connected path can change decks several times.
    if(target.authoredTrialControl && s.legs.size()>1) {
        recordLog("trial route ticket=%u worker=%d direct=%.2f target=%.2f,%.2f,%.2f points=%u",
            s.arrivalTicket,target.worker,distanceXZ(s.legs.front(),target.position),
            target.position.x,target.position.y,target.position.z,static_cast<unsigned>(s.legs.size()));
        for(unsigned i=0;i<s.legs.size() && i<16;++i) {
            const auto p=s.legs[i];
            recordLog("trial waypoint ticket=%u index=%u point=%.2f,%.2f,%.2f",s.arrivalTicket,i,p.x,p.y,p.z);
        }
    }
#endif
    s.routeCollisionSerial=s.collisionSerial;s.routeCollision=s.copiedCollision;
    // The staged row retains the final selection. Arrival and Auto walk
    // speak the actual prerequisite. Remiem's feather is a talk zone and
    // the Mushroom Rock lift is a walk-in region.
    s.destination=target.onwardInstruction?(target.zone.talk?L"Chocobo feather":L"Lift up"):
        (target.name.empty()?target.category:target.name);
    s.target=target;known=!s.destination.empty();publishLeg();
    navRouteObservationPending=false;
    if(newRoute) navRouteStopReported=false;
}
bool passedLegEndpoint(Point start,Point goal,Point player) {
    const auto x=goal.x-start.x,z=goal.z-start.z,length=std::hypot(x,z);
    const auto dx=player.x-goal.x,dz=player.z-goal.z;
    return length>.001 && dx*x+dz*z>=0 && std::abs(dx*z-dz*x)/length<=1;
}
// A guide walk has no selected list row, so it has no copied push text. Push
// stands and Djose socket faces still name the side the player stands on.
std::wstring arrivalDetail(const State& s) {
#ifdef FFX_DEV_UTILITIES
    if(s.target.pushControl==4 || s.target.zone.pedestalSide) {
        const auto center=s.target.zone.obstacleRadius>0?s.target.zone.obstacle:s.target.position;
        recordLog("trial bearing source=arrival ticket=%u worker=%d camera-valid=%d yaw-deg=%.5f forward=%.5f,%.5f offset=%.3f,%.3f",
            s.arrivalTicket,s.target.worker,s.camera.valid?1:0,nav::cameraYawDegrees(s.camera.forward),
            s.camera.forward.x,s.camera.forward.z,s.player.x-center.x,s.player.z-center.z);
    }
#endif
    if(s.target.pushControl && !s.pedestal.empty()) return s.pedestal;
    const auto& z=s.target.zone;
    if(s.target.pushControl!=3 && !z.pedestalSide) return {};
    return describePedestalSide(z.obstacleRadius>0?z.obstacle:s.target.position,s.player);
}
// A moving player can cross a precise interaction zone between field poses.
bool interactionSettled(State& s) {
    const auto& target=s.target;
    const auto& zone=target.zone;
    // Ordinary talk zones can also be crossed during the last movement poll.
    // Preserve immediate trigger, swim, hunt and held-push handoffs.
    if(!setting(Setting::AutoWalk) || (!zone.preciseTalk && (!zone.valid || !zone.talk || zone.crossing ||
        target.swimDepth || target.butterfly || target.butterflyStart || target.pushControl || target.panelLocal))) return true;
    // One subsequent native pose at rest proves the coast has stopped. Worker
    // refreshes of the same captured pose cannot finish the handoff.
    if(s.awaitingRest && s.observationSerial!=s.settleObservation &&
        distanceXZ(s.player,s.settlePosition)<=.05 && std::abs(s.player.y-s.settlePosition.y)<=.05) {
        s.awaitingRest=false;return true;
    }
    s.awaitingRest=true;s.settleObservation=s.observationSerial;s.settlePosition=s.player;
    nav::requestNavigationScene();return false;
}
bool needsNativeArrival(const State& s) {
    return setting(Setting::AutoWalk) && s.target.zone.talk && !s.target.zone.crossing && !s.target.swimDepth && !s.target.butterfly &&
        (autoWalkActive() || navDrivingArrivalTicket.load(std::memory_order_acquire)==s.arrivalTicket);
}
void finishArrival(State& s) {
    if(!s.arrived || !s.routeEpoch) return;
    if(needsNativeArrival(s)) {
        const auto result=navArrivalResult.load(std::memory_order_acquire);
        if(result/2!=s.arrivalTicket) return;
        if(!(result&1)) {s.routeEpoch=0;return;}
    }
    if(!s.arrivalReported) {
        const auto detail=arrivalDetail(s);
        emit(s.destination+L": route destination reached"+(detail.empty()?L"":L". "+detail),"navigation-arrival");
        if(setting(Setting::Beacon) && setting(Setting::Arrival)) navAudioArrival();
    }
    s.arrivalReported=true;s.routeEpoch=0;
}
void advance(bool nativeArrival=false,bool confirmed=false) {
    reconcile();auto& s=owned();if(!s.ready || !s.allowed || !current() || s.collisionSerial!=navCollisionSerial()) {pauseNavRouteAudio();return;}
    nav::CameraScope camera(s.camera.forward,s.camera.right,s.camera.valid);
    NavAudioState audio;audio.contextSerial=s.audioContext;audio.active=true;
    if(confirmed) s.arrived=true;
    if(s.routeEpoch==s.epoch && s.target.butterfly && !s.arrived) {
        if(s.legs.size()<2) {loseNavRoute(L"route unavailable");return;}
        auto fresh=std::find_if(s.live.begin(),s.live.end(),[&](const Entity& e) {return e.id==s.target.id && e.actor==s.target.actor && e.worker==s.target.worker;});
        if(fresh==s.live.end() || fresh->inactive || fresh->hazardous) {loseNavRoute(fresh==s.live.end()?L"destination gone":fresh->inactive?L"destination inactive":L"destination became hazardous");return;}
        std::vector<Entity> red;for(const auto& e:s.live) if(e.hazardous) red.push_back(e);
        std::vector<Point> remaining{s.player};remaining.insert(remaining.end(),s.legs.begin()+std::min(s.nextLeg,s.legs.size()),s.legs.end());
        if(!butterflyRouteClear(remaining,red) || !butterflyInTarget(*fresh,s.legs.back())) {
            const auto route=navigationRouteOwned(s.collision,s.player,*fresh,s.live);
            if(route.empty()) {loseNavRoute(L"no safe butterfly route");return;}
            s.legs=route;s.nextLeg=1;
        }
        s.target=*fresh;
    }
    // A later pose can still drift out after the settled handoff. Select the
    // nearest reachable endpoint once and keep it stable while input pulses.
    const bool lateCoast=s.routeEpoch==s.epoch && s.arrived && !s.corrected && !s.collision.panels.required &&
        !s.target.swimApproach && s.target.zone.talk &&
        needsNativeArrival(s) && navArrivalResult.load(std::memory_order_acquire)/2!=s.arrivalTicket &&
        !inInteractionZone(s.target.zone,s.player);
    if(s.routeEpoch==s.epoch && s.legs.size()>1 && (!s.arrived || lateCoast)) {
        const bool horizontal=s.collision.fixedHeight && !s.target.swimDepth;
        while(s.nextLeg+1<s.legs.size() && (horizontal || std::abs(s.player.y-s.legs[s.nextLeg].y)<=8)) {
            const auto goal=s.legs[s.nextLeg],prior=s.legs[s.nextLeg-1];
            if(distanceXZ(s.player,goal)>1 && !passedLegEndpoint(prior,goal,s.player)) break;++s.nextLeg;
        }
        // Held push checks the live stand directly. A list walk can also
        // enter it before a copied tangent waypoint advances.
        if(s.nextLeg+1<s.legs.size() &&
            (((s.target.pushControl==3 || s.target.pushControl==4) && s.target.zone.shape==3 && !s.target.zone.talk) ||
             (s.target.zone.valid && s.target.zone.talk && !s.target.zone.crossing)) &&
            std::abs(s.player.y-s.legs.back().y)<=8 && navigationTargetReached(s.target,s.player))
            s.nextLeg=s.legs.size()-1;
        const auto goal=s.legs[s.nextLeg];const double steps=distanceXZ(s.player,goal)/11.13;
        const bool autoWalk=setting(Setting::AutoWalk)!=0;
        const auto pointRange=autoWalk?1.0:11.13;
        const bool closeEnough=!autoWalk || horizontal || !s.target.zone.valid || s.target.zone.crossing ||
            s.target.pushControl || s.target.butterfly || s.target.zone.talk || distanceXZ(s.player,goal)<=pointRange ||
            (steps<=1 && passedLegEndpoint(s.legs[s.nextLeg-1],goal,s.player));
        // A floor panel is reached once the player stands inside its trigger.
        if(s.target.panelLocal?insidePanel(s.collision.panels.rows[s.target.panelLocal-57],s.player):
            s.nextLeg+1==s.legs.size() && (s.target.swimDepth?navigationTargetReached(s.target,s.player):closeEnough &&
            (s.target.zone.valid?navigationTargetReached(s.target,s.player):distanceXZ(s.player,goal)<=pointRange) && (horizontal || std::abs(s.player.y-goal.y)<=8))) {
            // Starter contact belongs to the hunt's own start announcement.
            s.arrived=!nativeArrival && !s.target.butterflyStart && (s.fieldAdapter || interactionSettled(s));
        } else if(s.awaitingRest || lateCoast) {
            // Coast carried the player off the face. The correction must still
            // respect the pedestal body if Tidus has gone around a corner.
            auto correction=navigationRouteOwned(s.collision,s.player,s.target,s.live);
            s.awaitingRest=false;
            if(correction.size()<2) {loseNavRoute(L"no connected interaction approach");return;}
            // Resume normal waypoint steering for a detour. A direct correction
            // keeps the ticket in the native arrival phase for precision pulses.
            s.arrived=s.corrected=lateCoast && correction.size()==2;
            s.legs=std::move(correction);s.nextLeg=1;
        } else if(!s.target.swimDepth || distanceXZ(s.player,goal)>.1) {
            double pan=0,front=1;
            if(relativeBearing({goal.x-s.player.x,0,goal.z-s.player.z},pan,front)) {audio.beacon=true;audio.pan=static_cast<float>(pan);audio.front=static_cast<float>(front);audio.steps=static_cast<float>(steps);}
        }
    }
    if(!current()) return;
    publishLeg();publishNavAudio(audio);
    if(s.fieldAdapter && confirmed && s.routeEpoch) {
        if(setting(Setting::Beacon) && setting(Setting::Arrival)) navAudioArrival();
        s.arrivalReported=true;s.routeEpoch=0;
    } else finishArrival(s);
}
void process(const speechq::Header& header,const std::wstring& bytes) {
    preparationOwner.store(GetCurrentThreadId(),std::memory_order_release);
    if(bytes.size()*sizeof(wchar_t)<sizeof(unsigned)) return;
    unsigned kind;std::memcpy(&kind,bytes.data(),sizeof(kind));
    if(kind==CameraPacket) {
        if(bytes.size()*sizeof(wchar_t)!=sizeof(CameraCapture)) return;
        CameraCapture cut;std::memcpy(&cut,bytes.data(),sizeof(cut));reconcile();
        CameraCapture latest;
        if(!latestCamera.tryRead(latest) || !latest.camera.valid || latest.epoch!=header.generation ||
            latest.revision!=cut.revision || latest.serial!=cut.serial || latest.audioContext!=cut.audioContext || latest.collisionSerial!=cut.collisionSerial) return;
        cut.camera=latest.camera;
        auto& s=owned();
        if(header.generation!=generation() || cut.revision!=clearRevision.load(std::memory_order_acquire) ||
            cut.serial!=cameraSerial.load(std::memory_order_acquire) || cut.audioContext!=navAudioContextSerial() || cut.collisionSerial!=navCollisionSerial()) return;
        const bool route=s.ready && s.allowed && s.collisionSerial==cut.collisionSerial && s.audioContext==cut.audioContext &&
            s.routeEpoch==s.epoch && !s.arrived && !s.missing && s.nextLeg<s.legs.size();
        if(route) {
            s.camera=cut.camera;s.header=header;
            const auto goal=s.legs[s.nextLeg];const Point delta{goal.x-s.player.x,0,goal.z-s.player.z};
            if(distanceXZ(s.player,goal)>.1) emit(routeSegmentText(distanceXZ(s.player,goal)/11.13,
                cameraDirectionLabel(delta,s.camera.forward,s.camera.valid),setting(Setting::PartialSteps)!=0),"navigation-camera-cut");
            return;
        }
        // A route that is only briefly unusable stays silent; the cue is for a field without one.
        if(known && !s.arrived) return;
        // A native pedestal push held in this room speaks its own direction.
        if(s.ready && s.epoch==header.generation && s.heldPushWorker>=0) return;
        if(setting(Setting::CameraCuts))
            speechq::emitOwned(cameraCutText(s.languageIndex).cue,header,"navigation-camera-cut",false,false);
        return;
    }
    if(kind>TargetPacket || bytes.size()*sizeof(wchar_t)!=sizeof(Packet)) return;Packet packet;std::memcpy(&packet,bytes.data(),sizeof(packet));
    if(packet.slot>=Slots || tickets[packet.slot].load(std::memory_order_acquire)!=packet.ticket) return;
    struct Return {unsigned slot,ticket;~Return(){release(slot,ticket);}} returned{packet.slot,packet.ticket};
    const auto& c=captures.get()[packet.slot];if(c.epoch!=generation() || c.revision!=clearRevision.load(std::memory_order_acquire) || c.collisionSerial!=navCollisionSerial()) return;
    reconcile();auto& s=owned();s.header=header;Entity target;if(!restoreOwnedNavTarget(c.target,target)) return;
    if(packet.kind==RoutePacket) {std::vector<Point> points(c.points.begin(),c.points.begin()+c.count);setRoute(points,target,true);}
    else if(packet.kind==TargetPacket) updateNavTarget(target);
    if(s.ready) advance();else nav::requestNavigationScene();
}
void maintenance() {
    preparationOwner.store(GetCurrentThreadId(),std::memory_order_release);reconcile();if(!captures.ready()) return;
    for(unsigned slot=0;slot<Slots;++slot) {const auto token=tickets[slot].load(std::memory_order_acquire);if(!token || (token&Writing)) continue;
        const auto& c=captures.get()[slot];if(c.epoch!=generation() || c.revision!=clearRevision.load(std::memory_order_acquire)) release(slot,token);}
}
void reset(unsigned) {maintenance();if(state.ready()) {clearOwned();owned().collision={};owned().live.clear();owned().ready=false;}}
bool captureRoute(unsigned kind,const std::vector<Point>& points,const Entity& target) {
    if(!captures.ready() || points.size()>PointLimit) return false;
    unsigned slot=Slots,token=(nextTicket.fetch_add(1)+1)&~Writing;if(!token) token=(nextTicket.fetch_add(1)+1)&~Writing;
    for(unsigned i=0;i<Slots;++i) {unsigned empty=0;if(tickets[i].compare_exchange_strong(empty,token|Writing,std::memory_order_acquire)) {slot=i;break;}}
    if(slot==Slots) return false;auto& c=captures.get()[slot];c.epoch=generation();c.revision=clearRevision.load(std::memory_order_acquire);c.count=static_cast<unsigned>(points.size());c.collisionSerial=navCollisionSerial();
    if(!captureOwnedNavTarget(target,c.target)) {release(slot,token|Writing);return false;}
    std::copy(points.begin(),points.end(),c.points.begin());tickets[slot].store(token,std::memory_order_release);
    if(!speechq::captureDomain(Domain,Packet{kind,slot,token},c.epoch)) {release(slot,token);return false;}return true;
}
}
bool navRouteKnown() {return known.load(std::memory_order_acquire);}
bool navLeg(NavLeg& leg) {
    // tryRead writes its result only on success, so a failed native read leaves the held leg intact.
    // Live round 38: a held leg that served one overlap only reported "busy" on the
    // second overlap in a row, and that ended a walk. An overlap is no new data.
    const bool native=nativeGameThread();LegSnapshot local;
    LegSnapshot& p=native?heldLeg:local;
    const bool overlapping=!publishedLeg.tryRead(p);
    const char* reason=overlapping && !native?"busy":p.revision!=clearRevision.load(std::memory_order_acquire)?"cleared":p.leg.epoch!=generation()?"map changed":!p.valid?"no route":nullptr;
    if(reason) {if(native) recordLog("navigation leg unavailable: %s",reason);return false;}
    leg=p.leg;leg.pendingObservation=leg.pendingObservation || overlapping;
    leg.pendingCollision=leg.collisionSerial!=navCollisionSerial();return true;
}
void prepareNavRetirement() {
    captures.prepare();state.prepare();owned().revision=clearRevision.load(std::memory_order_acquire);
    speechq::registerDomain(Domain,process,reset);speechq::registerDomainMaintenance(Domain,maintenance);installWallCues();
}
// Retiring a route does not claim speech. A walk can observe the cleared leg
// before its caller cancels it. Only the actual reporter claims that stop.
void clearNavRoute() {clearRevision.fetch_add(1,std::memory_order_acq_rel);known=false;pauseNavRouteAudio();stopNavPreview();if(onOwner() && state.ready()) clearOwned();}
void loseNavRoute(const wchar_t* reason) {
    // A battle-confirmed resume speaks its own outcome ("not found" when the
    // destination is really gone). Unconfirmed control loss still reports it.
    const bool announce=onOwner() && current() && known.load(std::memory_order_acquire) &&
        (!owned().arrived || (autoWalkActive() && !owned().arrivalReported)) && !autoWalkResumePending() && claimNavRouteStopSpeech();
    releaseAutoWalk();clearNavRoute();
    if(announce) emit(L"Route lost: "+std::wstring(reason),"navigation-route-lost");
}
void captureNavCamera() {
    if(!nativeGameThread()) return;
    static nav::CopiedCamera previous;static unsigned previousRevision=0,previousEpoch=0;
    const auto revision=clearRevision.load(std::memory_order_acquire),epoch=generation();
    nav::CopiedCamera camera;
    // Sample the wider field only when the player enables the standalone cue.
    if((setting(Setting::CameraCuts) || (navRouteKnown() && !navRouteObservationPending.load(std::memory_order_acquire))) && gameFocused() && !scene && nativeReaderResourcesReady() &&
        !inBattle() && !modMenuActive() && !utilityConsoleActive() && !nativeFieldControlReason()) camera.valid=cameraBasis(camera.forward,camera.right);
    if(!camera.valid && !previous.valid) return;
    if(!camera.valid) cameraSerial.fetch_add(1,std::memory_order_acq_rel);
    const bool cut=previousRevision==revision && previousEpoch==epoch && nav::cameraCut(previous,camera);
    if(cut) cameraSerial.fetch_add(1,std::memory_order_acq_rel);
    CameraCapture sample{CameraPacket,camera,revision,cameraSerial.load(std::memory_order_acquire),navAudioContextSerial(),navCollisionSerial(),epoch};
    latestCamera.publish(sample);
    if(cut) speechq::captureDomain(Domain,sample,epoch);
    previous=camera;previousRevision=revision;previousEpoch=epoch;
}
void resetNavAudio() {pauseNavAudio();clearNavRoute();publishPositionalCue(0,0,false,generation());}
void refreshNavCollision() {nav::requestNavigationScene();captureWallCues();}
void routeNavAudio(const std::vector<Point>& points,const Entity& target) {
    if(!onOwner()) {if(!captureRoute(RoutePacket,points,target)) output(L"Navigation busy. Press again.",false,"navigation-pressure");nav::requestNavigationScene();return;}
    setRoute(points,target,true);if(owned().ready) advance();
}
void updateNavTarget(const Entity& target) {
    if(!onOwner()) {if(!captureRoute(TargetPacket,{},target)) output(L"Navigation updates delayed.",false,"navigation-pressure");return;}
    reconcile();auto& s=owned();if(!s.allowed || s.target.panelLocal || s.routeEpoch!=s.epoch || target.actor!=s.target.actor || target.worker!=s.target.worker || target.id!=s.target.id || target.pushControl!=s.target.pushControl || target.pushLocal!=s.target.pushLocal || sameTarget(s.target,target)) return;
    if(!sameHeldStand(s,target)) s.arrivalReported=false;
    s.awaitingRest=false;s.target=target;if(target.inactive) {loseNavRoute(L"destination inactive");return;}
    auto route=navigationRouteOwned(s.collision,s.player,target,s.live);
    if(setting(Setting::AutoWalk) && !s.collision.panels.required) extendInteractionApproach(s.collision,target,route);
    if(route.empty()) {loseNavRoute(L"destination outside the connected floor");}
    else {s.legs=route;s.nextLeg=1;s.arrived=false;s.routeCollisionSerial=s.collisionSerial;s.routeCollision=s.copiedCollision;publishLeg();}
}
void updateNavAudio(Point,bool) {nav::requestNavigationScene();captureWallCues();}
#if FFX2_SUPPORT
namespace {
bool applyFieldSample(const FieldCueSample& sample,const speechq::Header& header) {
    if(nativeGameThread() || sample.epoch!=generation() || sample.epoch!=header.generation ||
       sample.context!=navAudioContextSerial()) return false;
    preparationOwner.store(GetCurrentThreadId(),std::memory_order_release);
    state.prepare();reconcile();
    auto& s=owned();s.header=header;s.epoch=sample.epoch;s.player=sample.player;
    s.revision=clearRevision.load(std::memory_order_acquire);s.fieldAdapter=true;
    s.audioContext=sample.context;s.collisionSerial=navCollisionSerial();s.ready=true;s.allowed=sample.camera;
    const auto f=sample.forward;s.camera={f,{f.z,0,-f.x},sample.camera};
    return true;
}
}
bool fieldApproachReached(const Entity& target) {
    return current() && owned().arrived && !owned().routeEpoch && sameTarget(owned().target,target);
}
void beginFieldCues(const FieldCueSample& sample,const speechq::Header& header,const Entity& target,Mesh&& mesh,
                    const std::vector<Point>& points,bool assisted) {
    if(!applyFieldSample(sample,header)) return;
    clearOwned();auto& s=owned();s.collision=std::move(mesh);s.live={target};
    if(points.size()<2) return;
    setRoute(points,target,true);advance(assisted);
}
void followFieldCues(const FieldCueSample& sample,const speechq::Header& header,Point position,Point center,
                     bool assisted,bool confirmed) {
    if(!state.ready()) return;
    const auto before=owned().camera;
    if(!applyFieldSample(sample,header)) return;
    auto& s=owned();if(s.live.empty()) return;
    auto& target=s.live.front();
    if(target.zone.talk) {target.position=position;target.zone.center=center;}
    if(s.routeEpoch==s.epoch && !sameTarget(s.target,target) && !confirmed) {
        s.collision.player=sample.player;s.collision.playerTriangle=sample.floor;
        const auto points=interactionRoute(s.collision,s.player,target.zone);
        if(points.size()<2) {pauseNavRouteAudio();return;}
        setRoute(points,target);
    }
    const bool route=s.routeEpoch==s.epoch;
    if(route) advance(assisted,confirmed);
    if(confirmed || !nav::cameraCut(before,s.camera) || (!route && !setting(Setting::CameraCuts))) return;
    if(route && !s.arrived && s.nextLeg<s.legs.size()) {
        const auto goal=s.legs[s.nextLeg];
        const auto delta=Point{goal.x-s.player.x,0,goal.z-s.player.z};
        emit(L"Route to "+s.destination+L": "+routeSegmentText(distanceXZ(s.player,goal)/11.13,
            cameraDirectionLabel(delta,s.camera.forward,s.camera.valid),setting(Setting::PartialSteps)!=0),"navigation-camera-cut");
    } else if(!route) {
        const auto delta=Point{target.position.x-s.player.x,0,target.position.z-s.player.z};
        const auto label=cameraDirectionLabel(delta,s.camera.forward,s.camera.valid);
        const auto name=target.name.empty()?target.category:target.name;
        emit(std::wcscmp(label,L"here") && std::wcscmp(label,L"unknown")?
            L"Camera changed. "+name+L" now "+label+L".":L"Camera changed.","navigation-camera-cut");
    }
}
#endif

void updateOwnedNavAudio(const nav::Scene& observation,const Mesh& mesh,const std::vector<Entity>& targets,const speechq::Header& header,const std::wstring& pedestal,int activeHuntStarter) {
    if(observation.collisionSerial!=navCollisionSerial()) {nav::requestNavigationScene();return;}
    if(nativeGameThread()) return;preparationOwner.store(GetCurrentThreadId(),std::memory_order_release);reconcile();auto& s=owned();
    const bool resuming=!s.allowed;
    s.epoch=observation.epoch;s.revision=clearRevision.load(std::memory_order_acquire);s.observationSerial=observation.observationSerial;s.player=observation.player;s.audioContext=observation.audioContext;
    s.allowed=observation.allowed && observation.control && observation.controlled && !observation.message;s.ready=true;s.header=header;s.languageIndex=observation.languageIndex;s.pedestal=pedestal;
    // Only the Dome activation tile's own trigger can convert a scripted
    // control handoff into arrival. Dialogue elsewhere is just a pause.
    if(s.routeEpoch==s.epoch && s.collision.panels.ready && !observation.control &&
        !s.target.panelLocal && s.target.worker>=0 && unsigned(s.target.worker)<observation.count) {
        const auto& worker=observation.workers[s.target.worker];
        if(worker.valid && worker.type==6 && worker.local==56 && worker.part<observation.partCount &&
            observation.parts[worker.part].span.chunk==s.collision.panels.chunk &&
            inInteractionZone(s.target.zone,observation.player)) s.activationContact=true;
    }
    const auto& push=observation.pedestal;
    const int held=push.armed && push.held && push.epoch==s.epoch && (push.control==3 || push.control==4)?push.worker:-1;
    const unsigned direction=held>=0 && !push.plan.moves.empty()?push.plan.moves.front().held:0;
    if(s.heldPushWorker>=0 && (held!=s.heldPushWorker || direction!=s.heldDirection)) s.arrivalReported=false;
    s.heldPushWorker=held;s.heldDirection=direction;
    s.collisionSerial=observation.collisionSerial;s.copiedCollision=observation.geometry.collision;
    // A dispatched panel script can leave the floor unchanged. Keep input
    // fenced until the worker checks a current observation, then renew the leg.
    if(s.routeEpoch==s.epoch && mesh.panels.ready && mesh.panels.revision!=floorPanelRevision.load() &&
        GetTickCount64()-mesh.panels.capturedAt<=250) {nav::requestNavigationScene();return;}
    if(s.routeEpoch==s.epoch && (s.collision.panels.required || mesh.panels.required)) {
        const auto& previous=s.collision.panels;
        const auto& next=mesh.panels;
        if(!panelFactsFresh(next.revision,next.capturedAt,GetTickCount64()))
            loseNavRoute(L"floor panel state changed or unavailable. Walk manually.");
        else if(!sameFloorPanels(previous,next)) {
            // Stepping onto the target panel clears only its own active bit.
            const unsigned bit=s.target.panelLocal?1u<<(s.target.panelLocal-57):0;
            auto afterTouch=previous;
            afterTouch.active&=~bit;afterTouch.pattern=next.pattern;
            if((previous.active&bit) && !(next.active&bit) && sameFloorPanels(afterTouch,next) &&
                touchesPanel(previous.rows[s.target.panelLocal-57],s.player,s.player,previous.radius)) s.arrived=true;
            // A floor control target takes player control, then changes the panels.
            else if(s.activationContact && (next.active & ~previous.active)) s.arrived=true;
            else loseNavRoute(L"floor panel state changed or unavailable. Walk manually.");
        }
    }
    if(observation.control) s.activationContact=false;
    s.collision=mesh;s.live=targets;s.camera={observation.forward,observation.right,observation.cameraValid};nav::CameraScope camera(observation.forward,observation.right,observation.cameraValid);
    if(!s.allowed) {
        if(s.routeEpoch==s.epoch) {
            if(!navRouteObservationPending.exchange(true,std::memory_order_acq_rel)) navRouteObservationRevision.fetch_add(1,std::memory_order_acq_rel);
            s.awaitingRest=false;publishLeg();
        }
        pauseNavRouteAudio();return;
    }
    if(s.routeEpoch==s.epoch && !(s.target.panelLocal && s.arrived)) {
        // Once the original destination is on this bank, the native crossing
        // consumed its takeoff. A new explicit path starts the remaining walk.
        if(s.target.viaForWorker>=0 && std::any_of(targets.begin(),targets.end(),[&](const Entity& e) {return e.worker==s.target.viaForWorker;})) {
            stopAutoWalk();clearNavRoute();return;
        }
        const auto target=std::find_if(targets.begin(),targets.end(),[&](const Entity& e) {return e.actor==s.target.actor && e.worker==s.target.worker && e.id==s.target.id && e.pushControl==s.target.pushControl && e.pushLocal==s.target.pushLocal;});
        if(s.target.butterflyStart) {
            if(activeHuntStarter>=0 && s.target.worker==activeHuntStarter) {clearNavRoute();return;}
            // Both starters take field control and disable collision before the hunt flag is set.
            // Drop the leg now. Resolve the outcome on the next active or player-controlled scene.
            if(!observation.control && (target==targets.end() || target->inactive)) {
                publishEmpty();pauseNavRouteAudio();return;
            }
        }
        // Guide point routes have no entity owner; they retain their copied goal.
        // One complete field observation can miss a rebuilding entity. Block
        // synthetic input and let the next native observation confirm the loss.
        const bool hasEntity=!s.target.panelLocal && (s.target.worker>=0 || s.target.actor>=0);
        if(hasEntity && target==targets.end()) {
            if(mesh.panels.required) {loseNavRoute(L"floor panel route target unavailable");return;}
            navRouteObservationPending.store(true,std::memory_order_release);
            if(!s.missing) navRouteObservationRevision.fetch_add(1,std::memory_order_acq_rel);
            if(++s.missing>=MissingObservations) loseNavRoute(L"destination gone");
            else {publishLeg();pauseNavRouteAudio();nav::requestNavigationScene();}
            return;
        }
        if(hasEntity) {s.missing=0;updateNavTarget(*target);if(!s.routeEpoch) {advance();return;}}
        // A native ledge sequence may relocate the player or change crossing
        // ownership without moving the destination. Retire/replan the actual
        // remaining legs; never keep steering back across a returning ledge.
        // Collision gates may change without any destination movement. Rebuild
        // the complete route once for a new native serial/remap snapshot. Do
        // not scan every retained leg against every floor triangle on movement.
        const bool requested=s.arrivalTicket && navReplanTicket.load(std::memory_order_acquire)==s.arrivalTicket;
        bool valid=!requested && !resuming && s.collision.events.ready && s.routeCollisionSerial==s.collisionSerial &&
            s.routeCollision.actorFlags==s.copiedCollision.actorFlags && s.routeCollision.actorIsControlled==s.copiedCollision.actorIsControlled &&
            s.routeCollision.remaps==s.copiedCollision.remaps;
        Point previous=s.player;
        if(s.collision.events.count) for(size_t i=s.nextLeg;valid && i<s.legs.size();++i) {nav::checkComputation();valid=routeSegmentAllowed(s.collision,previous,s.legs[i]);previous=s.legs[i];}
        if(!valid) {
            auto route=navigationRouteOwned(s.collision,s.player,s.target,s.live);
            if(setting(Setting::AutoWalk) && !s.collision.panels.required) extendInteractionApproach(s.collision,s.target,route);
            if(route.empty()) {loseNavRoute(L"no connected route");return;}
            setRoute(route,s.target);
        }
    }
    advance();
    navRouteObservationPending.store(false,std::memory_order_release);
}
}
