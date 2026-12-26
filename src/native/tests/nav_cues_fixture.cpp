#include "../nav_audio.hpp"
#include "../navigation_scene.hpp"
#include "../navigation_observations.hpp"
#include "../settings.hpp"
#include "ready_speech_adapter.hpp"
#include "test_speech_domains.hpp"
#include <cstdio>
#include <cstdlib>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <thread>
namespace {thread_local bool observingLeg=false;std::atomic<unsigned> legAllocations{0},legFrees{0};}
namespace {static ffx::nav::Scene sceneFacts; static ffx::speechq::Header sceneHeader;}
void* operator new(size_t size) {if(observingLeg) ++legAllocations;auto* p=std::malloc(size?size:1);if(!p) throw std::bad_alloc();return p;}
void operator delete(void* p) noexcept {if(p && observingLeg) ++legFrees;std::free(p);}
void operator delete(void* p,size_t) noexcept {::operator delete(p);}
namespace ffx {
void prepareNavRetirement();
unsigned epoch=1,arrivals=0,publications=0,pauses=0;
unsigned floorReads=0;
unsigned autoWalkStops=0;
unsigned previewStops=0;
void stopAutoWalk() {++autoWalkStops;}
void releaseAutoWalk() {++autoWalkStops;}
bool resumePending=false;
bool autoWalkResumePending() {return resumePending;}
bool autoWalkActive() {return false;}
unsigned wallCaptures=0,fixtureWallMask=0;
std::atomic<int> scene{0};
bool focused=true,menu=false,battle=false,beacon=true,arrival=true,autoWalk=false;
thread_local bool nativeOwner=false;
Point cameraForward{1,0,0};
int dialogue=0;
uint8_t controllerFlags=2;
uintptr_t controlledActor=1;
int __cdecl fixtureDialogueMode() {return dialogue;}
uintptr_t address(unsigned rva) {
    static uintptr_t controller=reinterpret_cast<uintptr_t>(&controllerFlags);
    if(rva==0x46c840) return reinterpret_cast<uintptr_t>(fixtureDialogueMode);
    if(rva==0xf26ae8) return reinterpret_cast<uintptr_t>(&controller);
    if(rva==0xf00740) return reinterpret_cast<uintptr_t>(&controlledActor);
    std::abort();
}
bool copy(uintptr_t source,void* destination,size_t size) {
    if(!nativeOwner) std::abort();
    std::memcpy(destination,reinterpret_cast<const void*>(source),size);return true;
}
Point player;
NavAudioState published;
std::vector<std::wstring> said;
Mesh fixtureFloor;
std::vector<Entity> fixtureButterflies;
std::vector<Entity> butterflyTargets() { return fixtureButterflies; }
void refreshButterflyTarget(Entity& target) {
    for(const auto& fresh:fixtureButterflies) if(fresh.id==target.id) { target=fresh; return; }
    target.inactive=true;
}
void refreshButterflyStarter(Entity& target) { refreshButterflyTarget(target); }
unsigned generation() { return epoch; }
bool inBattle() { return battle; }
bool gameFocused() { return focused; }
bool modMenuActive() { return menu; }
bool utilityConsoleActive() { return false; }
int cameraCuts=0;
int setting(Setting id) { return id==Setting::Beacon?beacon:id==Setting::Arrival?arrival:id==Setting::AutoWalk?autoWalk:id==Setting::Walls?1:id==Setting::WallRange?2:id==Setting::CameraCuts?cameraCuts:0; }
bool output(const std::wstring& text,bool,const char*) { said.push_back(text); return true; }
bool outputDialogue(const std::wstring& text,bool interrupt,const char* producer,bool) { return output(text,interrupt,producer); }
bool hook(unsigned,Handler,Handler) { return true; }
bool nativeGameThread() { return nativeOwner; }
bool nativeReaderResourcesReady() noexcept { return true; }
Point playerPosition() { return player; }
std::wstring pedestalInstruction(const Entity&) { return L"Fixture push action"; }
std::wstring join(const std::vector<std::wstring>& parts,const wchar_t* separator) {
    std::wstring text;for(const auto& part:parts) {if(!text.empty()) text+=separator;text+=part;}return text;
}
// Fixture world axes: +x east, +z north.
std::wstring direction(Point d) { return std::abs(d.x)>=std::abs(d.z)?(d.x>0?L"east":L"west"):(d.z>0?L"north":L"south"); }
Mesh readMesh() { ++floorReads; return fixtureFloor; }
void installWallCues() { fixtureWallMask=0; }
void captureWallCues() { ++wallCaptures; fixtureWallMask=nearbyWalls(fixtureFloor,player,{1,0,0},{0,0,-1},2*11.13); }
void cancelWallCues() { fixtureWallMask=0; }
unsigned copiedWallCues() { return fixtureWallMask; }
bool cameraBasis(Point& forward,Point& right) { forward=cameraForward;right={forward.z,0,-forward.x};return true; }
bool relativeBearing(Point delta,double& pan,double& front) {
    const auto length=distanceXZ({},delta); pan=-delta.z/length; front=delta.x/length; return true;
}
void publishNavAudio(const NavAudioState& state) { published=state; published.walls|=fixtureWallMask; ++publications; }
void pauseNavAudio() { ++pauses; cancelWallCues(); }
void pauseNavRouteAudio() { ++pauses; }
void stopNavPreview() {++previewStops;}
void navAudioArrival() { ++arrivals; }
void publishPositionalCue(float,float,bool,unsigned) {}
}
namespace ffx::speechq { void notifyPreparation() noexcept {} }
namespace ffx::nav { void requestNavigationScene() {} }
using namespace ffx;
void check(bool ok,const char* message) { if(!ok) { fprintf(stderr,"FAIL: %s\n",message); exit(1); } }
namespace {
Entity fixtureTarget;
std::wstring fixturePedestal=L"Fixture push action";
void pump() {
    ++sceneFacts.observationSerial;
    sceneFacts.epoch=epoch;sceneFacts.audioContext=navAudioContextSerial();sceneFacts.collisionSerial=navCollisionSerial(); sceneFacts.player=player; sceneFacts.forward={1,0,0}; sceneFacts.right={0,0,-1};
    sceneFacts.cameraValid=true; sceneFacts.allowed=focused&&!menu&&!battle;sceneFacts.control=sceneFacts.controlled=true;
    sceneHeader={}; sceneHeader.generation=epoch; sceneHeader.cancellation=0;
    captureWallCues();
    const auto live=fixtureTarget.butterfly?fixtureButterflies:std::vector<Entity>{fixtureTarget};
    updateOwnedNavAudio(sceneFacts,fixtureFloor,live,sceneHeader,fixturePedestal);
}
void fixtureRouteNavAudio(const std::vector<Point>& points,const Entity& target) {
    fixtureTarget=target; pump(); routeNavAudio(points,target);
}
void fixtureUpdateNavTarget(const Entity& target) {
    const bool same=target.actor==fixtureTarget.actor && target.worker==fixtureTarget.worker && target.id==fixtureTarget.id &&
        target.pushControl==fixtureTarget.pushControl && target.pushLocal==fixtureTarget.pushLocal;
    if(same) fixtureTarget=target;
    pump(); updateNavTarget(target);
}
void feedbackFixtures() {
    Entity target;target.name=L"Camera goal";target.worker=3;target.id=21;target.position={45,0,5};
    fixtureRouteNavAudio({player,target.position},target);said.clear();
    for(unsigned context=0;context<3;++context) {
        cameraForward={1,0,0};nativeOwner=true;captureNavCamera();
        if(context==0) dialogue=1;if(context==1) controllerFlags=0;if(context==2) controlledActor=0;
        cameraForward={0,0,1};captureNavCamera();
        dialogue=0;controllerFlags=2;controlledActor=1;captureNavCamera();nativeOwner=false;drainSpeechDomainsForTest();
        check(said.empty(),"dialogue, disabled control and silent cutscenes suppress camera cuts and resume without a hint");
    }
    cameraForward={1,0,0};
    nativeOwner=true;captureNavCamera();cameraForward={0,0,1};captureNavCamera();
    check(said.empty(),"camera owner captures no synchronous speech");nativeOwner=false;drainSpeechDomainsForTest();
    check(said.size()==1 && said.back().find(L"east")!=std::wstring::npos &&
        said.back().find(target.name)==std::wstring::npos,"camera cut emits only the refreshed next leg");
    nativeOwner=true;captureNavCamera();nativeOwner=false;drainSpeechDomainsForTest();
    check(said.size()==1,"unchanged camera does not repeat cut hint");
    for(unsigned i=1;i<=12;++i) {
        const auto angle=(90+i*10)*3.14159265358979323846/180;cameraForward={std::cos(angle),0,std::sin(angle)};
        nativeOwner=true;captureNavCamera();nativeOwner=false;drainSpeechDomainsForTest();
    }
    check(said.size()==1,"slow pan across more than forty-five degrees never counts as a cut");
    nativeOwner=true;cameraForward={0,0,-1};captureNavCamera();cameraForward={1,0,0};captureNavCamera();nativeOwner=false;drainSpeechDomainsForTest();
    check(said.size()==2 && said.back().find(L"north")!=std::wstring::npos,"busy worker speaks only the newest queued cut orientation");
    nativeOwner=true;cameraForward={0,0,1};captureNavCamera();
    for(unsigned i=1;i<=3;++i) {
        const auto angle=(90+i*30)*3.14159265358979323846/180;cameraForward={std::cos(angle),0,std::sin(angle)};captureNavCamera();
    }
    nativeOwner=false;drainSpeechDomainsForTest();
    check(said.size()==3 && said.back().find(L"south")!=std::wstring::npos,"delayed cut uses latest copied heading after a slow pan");
    nativeOwner=true;cameraForward={0,0,1};captureNavCamera();navAudioContextRevision.fetch_add(1);nativeOwner=false;drainSpeechDomainsForTest();
    check(said.size()==3,"native context pause rejects a queued camera hint");
    nativeOwner=true;cameraForward={-1,0,0};captureNavCamera();navCollisionRevision.fetch_add(1);nativeOwner=false;drainSpeechDomainsForTest();
    check(said.size()==3,"native collision change rejects a queued camera hint");
    nativeOwner=true;cameraForward={0,0,-1};captureNavCamera();focused=false;captureNavCamera();focused=true;nativeOwner=false;drainSpeechDomainsForTest();
    check(said.size()==3,"native focus loss rejects a queued camera hint");
    nativeOwner=true;captureNavCamera();
    nativeOwner=true;cameraForward={1,0,0};captureNavCamera();clearNavRoute();nativeOwner=false;drainSpeechDomainsForTest();
    check(said.size()==3,"canceled route rejects a queued camera hint");
    cameraForward={1,0,0};fixtureRouteNavAudio({player,target.position},target);said.clear();
    const auto stops=autoWalkStops,previews=previewStops;
    nativeOwner=true;routeNavAudio({player,target.position},target);nativeOwner=false;
    sceneFacts.allowed=false;
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{},sceneHeader,L"");
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{},sceneHeader,L"");
    sceneFacts.allowed=true;
    check(navRouteKnown() && said.empty(),"a closed field does not count as a missing destination");
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{},sceneHeader,L"");
    NavLeg pending;
    check(navRouteKnown() && navLeg(pending) && pending.pendingObservation &&
        navRouteObservationPending,"one complete miss holds the route without steering");
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{target},sceneHeader,L"");
    check(said.empty() && autoWalkStops==stops && navRouteKnown() && navLeg(pending) &&
        !pending.pendingObservation && !navRouteObservationPending,"the returning native target resumes the route");
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{},sceneHeader,L"");
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{},sceneHeader,L"");
    check(said.size()==1 && said.back()==L"Route lost: destination gone" && autoWalkStops==stops+1,"missing destination speaks once and cancels Auto walk");
    // A destination still missing when a battle ends is lost, but a pending
    // battle resume reports its own outcome, so the loss stays silent.
    fixtureRouteNavAudio({player,target.position},target);said.clear();const auto pendingStops=autoWalkStops;resumePending=true;nativeOwner=true;routeNavAudio({player,target.position},target);nativeOwner=false;
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{},sceneHeader,L"");updateOwnedNavAudio(sceneFacts,fixtureFloor,{},sceneHeader,L"");resumePending=false;
    check(said.empty() && autoWalkStops==pendingStops+1,"a pending battle resume keeps route loss silent but still retires the route");
    said={L"Route lost: destination gone"};
    drainSpeechDomainsForTest();NavLeg retired;
    check(previewStops>previews && !navRouteKnown() && !navLeg(retired),"route loss cancels preview and invalidates previously queued route captures");
    fixtureRouteNavAudio({player,target.position},target);said.clear();
    check(claimNavRouteStopSpeech(),"native route timeout claims one failure announcement");
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{},sceneHeader,L"");
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{},sceneHeader,L"");
    check(said.empty(),"later worker retirement cannot repeat the native route-timeout reason");
    clearNavRoute();said.clear();
    const auto noRoutePreviews=previewStops;loseNavRoute(L"destination gone");
    check(previewStops==noRoutePreviews+1 && said.empty(),"already retired route still performs cleanup without another announcement");
}
void socketCoastFixtures() {
    autoWalk=true;
    const Mesh previousFloor=fixtureFloor;
    fixtureFloor={};fixtureFloor.openPlane=true;
    {
        Entity sphere;sphere.worker=39;sphere.name=L"Central Glyph Sphere recess";
        auto& z=sphere.zone;z.talk=z.valid=true;z.shape=1;z.range=8;z.height=5;z.viewAngle=3.14;
        player={0,0,-25};fixtureRouteNavAudio({player,{0,0,-3}},sphere);
        const auto before=arrivals;NavLeg leg;player={0,0,-3};pump();
        check(navLeg(leg) && !leg.arrived && arrivals==before,"talk arrival waits for the released pose");
        player={0,0,10};pump();
        check(navLeg(leg) && !leg.arrived && inInteractionZone(z,leg.final) && arrivals==before,
            "coast out of a sphere starts a checked correction without a false arrival");
        player=leg.final;navDrivingArrivalTicket=leg.arrivalTicket;pump();pump();
        check(navLeg(leg) && leg.arrived && arrivals==before,"a settled sphere waits for native facing");
        const auto ticket=leg.arrivalTicket;leg.arrivalTicket=ticket+1;reportNavArrival(leg,true);pump();
        check(arrivals==before,"an unrelated facing receipt cannot announce this sphere");
        leg.arrivalTicket=ticket;reportNavArrival(leg,true);pump();pump();
        check(arrivals==before+1,"successful facing reports arrival once");
        navDrivingArrivalTicket=0;
        player={0,0,-25};fixtureRouteNavAudio({player,{100,0,-25},{0,0,-3}},sphere);
        check(navLeg(leg) && leg.goal.x==100,"a fresh route starts at its first waypoint");
        navReplanTicket=leg.arrivalTicket;player={0,0,-12};pump();
        check(navLeg(leg) && leg.arrivalTicket!=navReplanTicket && leg.start.z==-12 && leg.goal.x==0,
            "replan uses the current player and the same owned destination");
        navReplanTicket=0;clearNavRoute();
    }
    for(const double face:{1.0,-1.0}) {
        InteractionZone ice;ice.talk=ice.valid=ice.preciseTalk=ice.pedestalSide=true;ice.shape=1;ice.range=9.6;ice.height=9.5;
        ice.viewAngle=3.14;ice.approach={0,0,face};ice.obstacleRadius=7.4;
        check(!inInteractionZone(ice,{0,0,face*6}) && !inInteractionZone(ice,{0,0,-face*8}) &&
            !inInteractionZone(ice,{2,0,face*8}) && inInteractionZone(ice,{0,0,face*8}),
            "the Macalania recess requires the correct face clear of pedestal contact");
        const auto iceRoute=interactionRoute(fixtureFloor,{0,0,-face*20},ice);
        check(iceRoute.size()>2 && inInteractionZone(ice,iceRoute.back()) && iceRoute.back().z*face>7.4,
            "the opposing approach routes around the Macalania pedestal to the socket");
        Entity socket;socket.worker=1;socket.name=L"Pedestal sphere recess";
        auto& z=socket.zone;z.valid=z.talk=z.preciseTalk=true;z.shape=1;z.range=10;z.height=5;
        z.approach={face,0,0};z.obstacleRadius=6;
        player={20*face,0,0};
        fixtureRouteNavAudio({player,{8.05*face,0,0}},socket);
        const auto before=arrivals;NavLeg leg;
        player={8.9*face,0,0};pump();
        check(navLeg(leg) && !leg.arrived && arrivals==before,"passing through the socket face cannot announce arrival");
        player.z=3;pump();
        check(navLeg(leg) && !leg.arrived && inInteractionZone(z,leg.final),"coasting to a corner keeps a usable correction");
        player=leg.final;pump();
        const auto firstRestSerial=sceneFacts.observationSerial;
        updateOwnedNavAudio(sceneFacts,fixtureFloor,{socket},sceneHeader,L"Fixture push action");
        check(navLeg(leg) && !leg.arrived,"reprocessing the same captured pose cannot finish the socket handoff");
        player.x-=face*.2;pump();
        check(navLeg(leg) && !leg.arrived,"a moving pose restarts the socket handoff");
        const auto movingSerial=sceneFacts.observationSerial;
        updateOwnedNavAudio(sceneFacts,fixtureFloor,{socket},sceneHeader,L"Fixture push action");
        check(sceneFacts.observationSerial==movingSerial && navLeg(leg) && !leg.arrived,
            "duplicate processing of the moving pose does not count as another observation");
        pump();
        check(sceneFacts.observationSerial!=firstRestSerial && navLeg(leg) && leg.arrived && arrivals==before+1,
            "one distinct subsequent stationary pose announces each socket face once");
        clearNavRoute();
    }
    {
        Entity npc;npc.worker=1;npc.name=L"Villager";
        auto& z=npc.zone;z.valid=z.talk=true;z.shape=1;z.range=10;z.height=5;
        player={20,0,0};fixtureRouteNavAudio({player,{5,0,0}},npc);
        const auto before=arrivals;NavLeg approach;
        player={5,0,0};pump();
        check(navLeg(approach) && !approach.arrived && approach.pendingObservation && arrivals==before,
            "a moving player cannot claim a talk-zone arrival");
        player={-12,0,0};pump();
        check(navLeg(approach) && !approach.arrived && !approach.pendingObservation && inInteractionZone(z,approach.final),
            "coasting past a talk zone schedules a connected correction");
        player=approach.final;pump();pump();
        check(navLeg(approach) && approach.arrived && arrivals==before+1,"a settled correction announces one arrival");
        clearNavRoute();
    }
    // A guide walk copies no list-row push text; the face still names its side.
    fixturePedestal.clear();said.clear();
    Entity socket;socket.worker=1;socket.name=L"Pedestal";
    auto& z=socket.zone;z.valid=z.talk=z.preciseTalk=true;z.shape=1;z.range=10;z.height=5;
    z.approach={-1,0,0};z.obstacle={4,0,0};z.obstacleRadius=6;z.pedestalSide=true;
    player={-16,0,0};fixtureRouteNavAudio({player,{-4.05,0,0}},socket);
    player={-4.05,0,0};pump();pump();NavLeg leg;
    check(navLeg(leg) && leg.arrived && !said.empty() &&
        said.back()==L"Pedestal: route destination reached. You are on the west side of the pedestal.",
        "a guide walk to a socket face names the pedestal side on arrival");
    clearNavRoute();fixturePedestal=L"Fixture push action";
    fixtureFloor=previousFloor;autoWalk=false;
}
void macalaniaStandBeforeTurn() {
    autoWalk=true;
    Entity stand;stand.worker=1;stand.pushControl=4;stand.name=L"Pedestal";stand.position={40,0,5};
    stand.zone.valid=true;stand.zone.shape=3;stand.zone.center={31.9,0,5};
    stand.zone.width=stand.zone.depth=.4;stand.zone.height=9.5;
    stand.zone.obstacle=stand.position;stand.zone.obstacleRadius=7.4;
    player={28,0,12};fixtureRouteNavAudio({player,{29,0,5},stand.zone.center},stand);
    NavLeg leg;player={31.9,0,5.5};pump();
    check(navLeg(leg) && !leg.arrived,"Macalania walk still requires the push side rectangle");
    player={31.9,9,5};pump();
    check(navLeg(leg) && !leg.arrived,"Macalania walk cannot finish from another floor");
    player=stand.zone.center;pump();
    check(navLeg(leg) && leg.arrived && distanceXZ(leg.goal,stand.zone.center)<.01,
        "Macalania list walk stops at the push stand before an outstanding detour");
    clearNavRoute();autoWalk=false;
}
void djoseStandBeforeTurn() {
    Entity stand;stand.worker=1;stand.pushControl=3;stand.name=L"Pedestal";stand.position={40,0,5};
    stand.zone.valid=true;stand.zone.shape=3;stand.zone.center={33,0,5};stand.zone.width=1;stand.zone.depth=2;stand.zone.height=9.5;
    player={48,0,5};fixtureRouteNavAudio({player,{40,0,15},stand.zone.center},stand);
    NavLeg leg;check(navLeg(leg) && !leg.arrived,"opposite push face does not finish a detour");
    player={33,9,5};pump();check(navLeg(leg) && !leg.arrived,"different floor cannot finish the stand");
    player=stand.zone.center;pump();
    check(navLeg(leg) && leg.arrived && distanceXZ(leg.goal,stand.zone.center)<.01,
        "list walk accepts the native push stand before an unvisited tangent waypoint");
    check(!said.empty() && said.back()==L"Pedestal: route destination reached. Fixture push action",
        "a list walk keeps the selected row's push text on arrival");
    clearNavRoute();
    fixturePedestal.clear();
    player={48,0,5};fixtureRouteNavAudio({player,{40,0,15},stand.zone.center},stand);
    player=stand.zone.center;pump();
    check(navLeg(leg) && leg.arrived && !said.empty() &&
        said.back()==L"Pedestal: route destination reached. You are on the west side of the pedestal.",
        "a guide walk to a push stand names the pedestal side instead of an empty push text");
    clearNavRoute();fixturePedestal=L"Fixture push action";
}
// Field camera cuts without a route: a short cue, plus the last spoken target's
// new camera-relative direction. The bearing needs the target in the room's
// current native entity list; there is no elapsed-time window.
void cutWithoutRoute() {
    nativeOwner=true;cameraForward={0,0,1};captureNavCamera();cameraForward={1,0,0};captureNavCamera();nativeOwner=false;drainSpeechDomainsForTest();
}
void cameraCueFixtures() {
    resetNavAudio();++epoch;player={0,0,0};
    Entity chest;chest.name=L"Chest";chest.worker=9;chest.id=4;chest.position={0,0,20};fixtureTarget=chest;pump();said.clear();
    cutWithoutRoute();
    check(said.empty(),"field camera cuts are quiet by default");
    cameraCuts=1;cutWithoutRoute();
    check(said==std::vector<std::wstring>{L"Camera changed."},"cut without a route or spoken target says only Camera changed");
    nativeOwner=true;captureNavCamera();nativeOwner=false;drainSpeechDomainsForTest();
    check(said.size()==1,"unchanged camera outside a route stays quiet");
    for(unsigned i=1;i<=12;++i) {
        const auto angle=i*10*3.14159265358979323846/180;cameraForward={std::cos(angle),0,std::sin(angle)};
        nativeOwner=true;captureNavCamera();nativeOwner=false;drainSpeechDomainsForTest();
    }
    check(said.size()==1,"slow pan outside a route never counts as a cut");
    said.clear();
    for(unsigned gate=0;gate<5;++gate) {
        if(gate==0) battle=true;if(gate==1) menu=true;if(gate==2) dialogue=1;if(gate==3) focused=false;
        if(gate==4) {auto& push=sceneFacts.pedestal;push.armed=push.held=true;push.epoch=epoch;push.control=3;push.worker=9;pump();}
        cutWithoutRoute();
        battle=menu=false;dialogue=0;focused=true;sceneFacts.pedestal=PedestalNavigationState{};pump();
        nativeOwner=true;captureNavCamera();nativeOwner=false;drainSpeechDomainsForTest();
    }
    check(said.empty(),"battle, menus, dialogue, focus loss and a held pedestal push keep the field camera cue quiet");
    // The movement key cancels the last scene's speech before the new camera
    // observation. A subsequent key must still cancel the cut itself.
    ++speechq::fixture::cancellation;
    cutWithoutRoute();
    check(said==std::vector<std::wstring>{L"Camera changed."},"field cut uses its own input epoch after movement");
    said.clear();nativeOwner=true;cameraForward={0,0,1};captureNavCamera();nativeOwner=false;
    ++speechq::fixture::cancellation;drainSpeechDomainsForTest();
    check(said.empty(),"a later input still cancels a queued camera cue");
    speechq::fixture::cancellation=0;
    Entity goal;goal.name=L"Camera goal";goal.worker=3;goal.id=21;goal.position={45,0,5};
    fixtureRouteNavAudio({player,goal.position},goal);said.clear();cutWithoutRoute();
    check(said.size()==1 && said.back().find(L"Camera changed")==std::wstring::npos,"an active route keeps its own hint instead of the short cue");
    resetNavAudio();pump();said.clear();cutWithoutRoute();
    check(said==std::vector<std::wstring>{L"Camera changed."},"a cleared route falls back to the cue without a stale target");
    fixtureTarget=chest;pump();++epoch;pump();said.clear();cutWithoutRoute();
    check(said==std::vector<std::wstring>{L"Camera changed."},"a room change forgets the spoken target");
    resetNavAudio();cameraCuts=0;
}
void dynamicGateFixtures() {
    // Connected two-row floor: the middle lower cell is a native mutable gate.
    // Closing it leaves a real detour through the upper row, with a fixed goal.
    Mesh grid;
    for(unsigned z=0;z<2;++z) for(unsigned x=0;x<3;++x) {
        const int a=static_cast<int>(z*4+x),b=a+1,c=a+4,d=c+1;
        for(const auto& vertices: {std::array<int,3>{a,b,c},std::array<int,3>{b,d,c}}) {
            Triangle t;t.valid=true;t.collisionGroup=x==1 && z==0?48u:0u;
            for(unsigned j=0;j<3;++j) {t.vertices[j]=vertices[j];t.neighbours[j]=-1;
                t.points[j]={double(vertices[j]%4)*10,0,double(vertices[j]/4)*10};
                t.center.x+=t.points[j].x/3;t.center.z+=t.points[j].z/3;}
            grid.triangles.push_back(t);
        }
    }
    for(auto& t:grid.triangles) for(unsigned e=0;e<3;++e) for(size_t i=0;i<grid.triangles.size();++i) {
        const auto& other=grid.triangles[i];if(&t==&other) continue;
        for(unsigned j=0;j<3;++j) if(t.vertices[e]==other.vertices[(j+1)%3] && t.vertices[(e+1)%3]==other.vertices[j]) t.neighbours[e]=static_cast<int>(i);
    }
    fixtureFloor=grid;sceneFacts.geometry.collision={};player={4,0,4};Entity goal;goal.name=L"Fixed gate goal";goal.worker=3;goal.id=47;goal.position={26,0,4};
    Entity interaction;interaction.zone.valid=true;interaction.zone.center={23,0,4};interaction.zone.range=16;interaction.zone.height=5;
    const std::vector<Point> edge{{4,0,4},{9,0,4}};
    auto approach=edge;extendInteractionApproach(grid,interaction,approach);
    check(approach.size()==3 && distanceXZ(edge.back(),approach.back())<=11.13+.00001 &&
        inInteractionZone(interaction.zone,approach.back()),"approach extends an interaction on connected floor by up to one step");
    auto closed=grid;for(auto& triangle:closed.triangles) if(triangle.collisionGroup==48) triangle.collision=1;
    approach=edge;extendInteractionApproach(closed,interaction,approach);
    check(approach.size()==2,"arrival cannot advance into a closed gate");
    interaction.pushControl=1;approach=edge;extendInteractionApproach(grid,interaction,approach);
    check(approach.size()==2,"arrival does not advance into a pedestal");
    fixtureRouteNavAudio(routePoints(fixtureFloor,player,goal.position),goal);NavLeg leg;
    check(navLeg(leg) && !leg.pendingCollision && distanceXZ(leg.goal,goal.position)<.01,"open gate uses direct leg");
    static nav::Scene oldScene;oldScene=sceneFacts;navCollisionRevision.fetch_add(1);
    check(navLeg(leg) && leg.pendingCollision,"native gate event immediately retires copied leg before worker update");
    updateOwnedNavAudio(oldScene,fixtureFloor,{goal},sceneHeader,L"");
    check(navLeg(leg) && leg.pendingCollision,"late pre-gate scene cannot republish old movement");
    check(claimNavRouteStopSpeech(),"native failure claims feedback before a successful replan");
    for(auto& t:fixtureFloor.triangles) if(t.collisionGroup==48) t.collision=1;
    sceneFacts.geometry.collision.remaps[0]=1;pump();
    check(navLeg(leg) && !leg.pendingCollision && std::abs(leg.goal.z-player.z)>1,"unchanged target replans around newly closed gate");
    check(!claimNavRouteStopSpeech(),"successful replan cannot re-arm a claimed stop announcement");
    fixtureRouteNavAudio(routePoints(fixtureFloor,player,goal.position),goal);
    // Opening and closing back to the same state is still a new native serial.
    navCollisionRevision.fetch_add(2);check(navLeg(leg) && leg.pendingCollision,"ABA gate changes cannot revive a stale leg");pump();
    check(navLeg(leg) && !leg.pendingCollision,"fresh same-state scene recovers the detour");
    for(auto& t:fixtureFloor.triangles) t.collision=0;
    sceneFacts.geometry.collision.remaps[0]=0;navCollisionRevision.fetch_add(1);pump();
    check(navLeg(leg) && !leg.pendingCollision && distanceXZ(leg.goal,goal.position)<.01,"reopened gate restores direct route without destination movement");
    // Also reconcile copied remaps even if a future writer has no hook event.
    for(auto& t:fixtureFloor.triangles) if(t.collisionGroup==48) t.collision=1;
    sceneFacts.geometry.collision.remaps[0]=1;pump();
    check(navLeg(leg) && std::abs(leg.goal.z-player.z)>1,"changed copied remap independently invalidates retained route");
    for(auto& t:fixtureFloor.triangles) if(t.center.x>10 && t.center.x<20) t.collision=1;
    const auto lossSpeech=said.size(),lossStops=autoWalkStops;
    navCollisionRevision.fetch_add(1);pump();check(!navRouteKnown() && !navLeg(leg),"fully closed connection removes synthetic steering");
    pump();check(said.size()==lossSpeech+1 && said.back()==L"Route lost: no connected route" && autoWalkStops==lossStops+1,"gate loss speaks once and retires Auto walk before its duplicate stop");
    clearNavRoute();sceneFacts.geometry.collision={};
}
}
#include "nav_cues_djose_fixture.inc"
int main(int argc,char**) {
    // Match installNavigation's bootstrap ownership setup. Retired containers
    // remain held by the fixture's prepared pools; no native-side destruction.
    prepareNavRetirement();
    if(argc==1) dynamicGateFixtures();
    Triangle a; a.valid=true; a.points[0]={0,0,0}; a.points[1]={100,0,0}; a.points[2]={0,0,100};
    a.vertices[0]=0; a.vertices[1]=1; a.vertices[2]=2; for(auto& n:a.neighbours)n=-1;
    fixtureFloor.triangles={a}; player={5,0,5}; pump();
    feedbackFixtures();
    if(argc>1) return 0;
    check(floorReads==0,"worker pump uses the copied fixture floor without Native mesh getters");
    Entity target; target.name=L"Fixture target"; target.actor=4; target.worker=3; target.id=2; target.position={45,0,5};
    fixtureRouteNavAudio({player,{20,0,5},target.position},target);
    check(published.beacon && published.front>0 && published.pan==0,"copied next route leg controls bearing");
    // Keep the target fixed while a returning edge becomes active. A stale
    // beacon/native leg must retire even though the physical floor is unchanged.
    fixtureFloor.events.kind=1;fixtureFloor.events.count=1;
    fixtureFloor.events.rows[0]={{25,0,0},{25,0,100},{5,0,5},40};
    pump();NavLeg staleCrossing;
    check(!navRouteKnown() && !navLeg(staleCrossing),"changed callback retires retained reverse ledge route with unchanged target");
    fixtureFloor.events={};fixtureRouteNavAudio({player,{20,0,5},target.position},target);
    check(navLeg(staleCrossing) && published.beacon,"disabled returning crossing permits a fresh route");
    said.clear();
    player={11,0,5}; pump(); check(published.steps<1,"a turn waypoint is not skipped one walking step early");
    player={22,0,5}; pump(); check(published.beacon && published.steps>2,"movement passing a waypoint advances without exact pixel contact");
    player={45,0,5}; pump(); pump();
    check(arrivals==1 && said.size()==1 && !published.beacon,"arrival sounds and speech happen once");
    djoseStandBeforeTurn();
    macalaniaStandBeforeTurn();
    socketCoastFixtures();
    player={5,0,5}; fixtureRouteNavAudio({player,target.position},target);
    target.position={5,0,50}; fixtureUpdateNavTarget(target); pump();
    check(published.pan<-.9f,"moving destination recomputes connected route");
    target.position={1000,0,1000}; fixtureUpdateNavTarget(target);
    check(said.back().find(L"Route lost")!=std::wstring::npos,"disconnected moving target reports route loss");
    const auto before=publications; focused=false; pump();
    check(publications==before && pauses,"foreign focus pauses cues");
    focused=true; menu=true; pump(); check(publications==before,"mod menu pauses game cues");
    menu=false; ++epoch; pump(); check(!published.beacon,"new map cannot reuse old route");
    resetNavAudio(); pump(); check(!published.beacon,"teardown clears copied route");
    const auto cachedFloorReads=floorReads,cachedWallCaptures=wallCaptures;
    clearNavRoute(); pump();
    check(published.walls && floorReads==0 && floorReads==cachedFloorReads && wallCaptures>cachedWallCaptures,"clearing selection preserves wall audio without legacy mesh reads");
    const auto beforeWallRefresh=wallCaptures;
    refreshNavCollision(); check(floorReads==0 && floorReads==cachedFloorReads && wallCaptures>beforeWallRefresh && published.walls,
        "wall-only collision refresh captures updated wall facts without reading the legacy mesh");
    target.position={40,0,5}; target.zone.valid=true; target.zone.shape=1;
    target.zone.center=target.position; target.zone.range=5; target.zone.height=2;
    player={34,0,5}; const auto priorArrival=arrivals;
    fixtureRouteNavAudio({player,{36,0,5}},target);
    check(published.beacon && arrivals==priorArrival,"one-step proximity outside actual talk zone cannot claim arrival");
    target.position={60,0,5}; target.zone.center=target.position;
    fixtureUpdateNavTarget(target); player={36,0,5}; pump();
    check(published.beacon && arrivals==priorArrival,"moving NPC updates arrival zone as well as route");
    target.zone.range=10; fixtureUpdateNavTarget(target); player={52,0,5}; pump();
    check(arrivals==priorArrival+1 && !published.beacon,"geometry-only range change refreshes the strict arrival zone");
    for(unsigned control:{3u,4u}) for(auto stand:{Point{55,0,5},Point{60,0,0}}) {
        auto push=target;push.worker=1;push.pushControl=control;push.pushLocal=1;push.position={60,0,5};
        push.zone={};push.zone.valid=true;push.zone.shape=3;push.zone.center=stand;
        push.zone.width=push.zone.depth=1;push.zone.height=2;
        auto& hold=sceneFacts.pedestal;hold={};hold.armed=true;hold.held=control==3;hold.control=control;
        hold.epoch=epoch;hold.local=1;hold.worker=1;hold.id=push.id;
        hold.plan.moves.push_back({push.position,stand.x<60?0x2000u:0x1000u});
        player=stand;const auto priorSpeechCount=said.size();const auto sounds=arrivals;
        fixtureRouteNavAudio({player,stand},push);
        hold.held=true;player.x+=3;push.position.x+=.25;push.zone.center.x+=.25;
        fixtureRouteNavAudio({player,push.zone.center},push);NavLeg correction;
        check(navLeg(correction) && !correction.arrived,"same held push can correct its stand");
        check(correction.standCorrection==(control==4),"only the announced Macalania stand omits the repeat start");
        player=stand;pump();fixtureRouteNavAudio({player,stand},push);
        check(said.size()==priorSpeechCount+1 && arrivals==sounds+1,"one arrival and one sound through held stand retries");
        hold.plan.moves.front().held^=0x3000;fixtureRouteNavAudio({player,stand},push);
        check(said.size()==priorSpeechCount+2,"a new push direction announces its own stand");
        clearNavRoute();fixtureRouteNavAudio({player,stand},push);
        check(said.size()==priorSpeechCount+3 && arrivals==sounds+3,"new explicit stand walk has its own arrival");
        hold={};fixtureRouteNavAudio({player,stand},push);
        check(said.size()==priorSpeechCount+4,"separate unheld walk announces normally");
        clearNavRoute();
    }
    const auto afterPushArrivals=arrivals;
    target.zone.range=5; player={36,0,5}; fixtureRouteNavAudio({player,{56,0,5}},target);
    player={56,0,5}; pump();
    check(arrivals==afterPushArrivals+1 && !published.beacon,"arrival occurs inside moved native interaction zone");
    target.inactive=false; player={36,0,5}; fixtureRouteNavAudio({player,{56,0,5}},target);
    target.inactive=true; fixtureUpdateNavTarget(target); NavLeg inactiveLeg;
    check(!navLeg(inactiveLeg) && said.back().find(L"destination inactive")!=std::wstring::npos,
        "availability-only changes invalidate the route instead of retaining stale push eligibility");
    target.inactive=false; target.resetTile=true;
    fixtureRouteNavAudio({player,{56,0,5}},target);
    check(navLeg(inactiveLeg) && inactiveLeg.target.resetTile,"tile route retains its identity in the native steering snapshot");
    clearNavRoute();
    const auto beforeResetRefresh=said.size(); target.inactive=true; fixtureUpdateNavTarget(target);
    check(!navLeg(inactiveLeg) && said.size()==beforeResetRefresh,"inactive tile refresh after scene takeover stays silent");
    target.resetTile=false;
    target.inactive=false;
    target.zone={}; target.position={45,0,5}; player={5,0,5};
    const auto priorSilent=arrivals; const auto priorSpeech=said.size(); beacon=false;
    fixtureRouteNavAudio({player,target.position},target);
    player=target.position; pump();
    check(arrivals==priorSilent && said.size()==priorSpeech+1,"beacon off keeps spoken arrival but suppresses arrival sound");
    beacon=true; pump();
    check(arrivals==priorSilent,"enabling after arrival cannot replay a suppressed arrival");
    player={5,0,5}; arrival=false; fixtureRouteNavAudio({player,target.position},target);
    player=target.position; pump();
    check(arrivals==priorSilent,"arrival setting off suppresses sound with beacon enabled");
    arrival=true; player={5,0,5}; fixtureRouteNavAudio({player,target.position},target);
    player=target.position; pump(); pump();
    check(arrivals==priorSilent+1,"both toggles on produce one arrival sound for a new route");
    autoWalk=true; player={5,0,5}; fixtureRouteNavAudio({player,target.position},target);
    const auto preciseArrival=said.size(); player={35,0,5}; pump();
    check(said.size()==preciseArrival,"automatic point route cannot finish a walking step before a floor control");
    player={44.5,0,5}; pump(); NavLeg leg;
    check(said.size()==preciseArrival+1 && navLeg(leg) && leg.arrived,"auto walk snapshot retains exact arrival after audio retires its epoch");
    player={5,0,5}; target.zone.valid=true; target.zone.shape=1; target.zone.center={40,0,5};
    target.zone.range=20; target.zone.height=5; target.zone.talk=true; target.position=target.zone.center;
    InteractionShape recess; recess.valid=true; recess.shape=3; recess.center={43,0,5};
    recess.width=20; recess.depth=5; recess.range=10; recess.height=5;
    target.zone.competing={recess};
    fixtureRouteNavAudio(interactionRoute(fixtureFloor,player,target.zone),target);
    check(navLeg(leg) && leg.final.x>30,"overlapping recess prevents an early pedestal arrival");
    const auto oldEndpoint=leg.final;
    target.zone.competing[0].range=5; fixtureUpdateNavTarget(target);
    check(navLeg(leg) && inInteractionZone(target.zone,leg.final) && distanceXZ(oldEndpoint,leg.final)>1 && leg.target.zone.competing[0].range==5,
        "changing only a competing control replans the selected pedestal route");
    target.actor=-1; fixtureRouteNavAudio(interactionRoute(fixtureFloor,player,target.zone),target);
    target.zone.competing[0].range=20; fixtureUpdateNavTarget(target);
    check(navLeg(leg) && leg.target.zone.competing[0].range==20,"non-actor recess routes also refresh their competing controls");
    target.pushControl=3; target.pushLocal=1;
    fixtureRouteNavAudio(interactionRoute(fixtureFloor,player,target.zone),target);
    auto socket=target; socket.pushControl=0; socket.pushLocal=0; socket.zone.competing.clear();
    fixtureUpdateNavTarget(socket);
    check(navLeg(leg) && leg.target.pushControl==3,"same actor's sphere recess cannot replace the selected push route");
    player={5,0,5}; Entity blue;
    blue.butterfly=true; blue.id=900; blue.name=L"Blue butterfly"; blue.position={70,0,5};
    blue.zone.valid=true; blue.zone.shape=1; blue.zone.center=blue.position; blue.zone.range=3;
    blue.zone.contactMinY=-1; blue.zone.contactMaxY=1;
    fixtureButterflies={blue}; fixtureRouteNavAudio({player,blue.position},blue);
    Entity red=blue; red.id=901; red.hazardous=true; red.position=red.zone.center={35,0,5}; red.zone.range=4;
    fixtureButterflies.push_back(red); pump();
    check(navLeg(leg) && (std::abs(leg.goal.z-player.z)>.1 || leg.goal.x<31),"new red hazard replans before following a retained straight leg");
    fixtureButterflies[1].zone.valid=false; pump();
    check(!navRouteKnown() && !navLeg(leg),"unknown red body bounds invalidate the butterfly route");
    fixtureButterflies={blue}; fixtureRouteNavAudio({player,blue.position},blue);
    fixtureButterflies.clear(); pump();
    check(!navRouteKnown(),"collection or color change removes a stale blue route");
    resetNavAudio();fixtureFloor.fixedHeight=true;fixtureFloor.swimmingFloor=true;fixtureFloor.planeY=-50;
    for(auto& t:fixtureFloor.triangles) {for(auto& p:t.points)p.y=-50;t.center.y=-50;}
    player={5,-50,5};refreshNavCollision();target={};target.worker=25;target.swimApproach=true;target.name=L"Swimming event";
    target.zone.valid=true;target.zone.shape=2;target.zone.center={70,-90,0};target.zone.end={70,-90,20};target.zone.range=5;target.zone.height=5;
    target.position=target.zone.center;fixtureRouteNavAudio({player,{20,-50,5},{66,-50,5}},target);
    const auto swimArrivals=arrivals;player={22,-90,5};pump();
    check(navLeg(leg) && leg.goal.x==66 && published.beacon && published.steps>2,"native swim depth changes cannot stall advancement at a cached turn waypoint");
    const auto swimSpeech=said.size();target.zone.range=6;fixtureUpdateNavTarget(target);
    check(navLeg(leg) && leg.final.y==-90 && said.size()==swimSpeech,"swim target geometry updates replan with current depth from the owned cached mesh");
    player=leg.final;player.y=-50;pump();
    check(arrivals==swimArrivals && navLeg(leg) && !leg.arrived,"swimming approach alone cannot report arrival outside native height bounds");
    player.y=-90;pump();
    check(arrivals==swimArrivals+1 && navLeg(leg) && leg.arrived,"live native trigger height controls swimming arrival despite stale waypoint height");
    resetNavAudio();fixtureFloor.fixedHeight=fixtureFloor.swimmingFloor=false;
    for(auto& t:fixtureFloor.triangles) {for(auto& p:t.points)p.y=0;t.center.y=0;}
    target={}; target.swimDepth=true; target.name=L"Depth exit"; player={5,59,5};
    fixtureRouteNavAudio({player,{5,251,5}},target);
    check(!published.beacon,"vertical target never emits misleading horizontal here beacon");
    const auto depthArrivals=arrivals; player.y=250; pump();
    check(arrivals==depthArrivals && navLeg(leg) && !leg.arrived,"depth equality and matching X/Z cannot claim arrival");
    player.y=250.01; pump();
    check(arrivals==depthArrivals+1 && navLeg(leg) && leg.arrived,"depth crossing owns arrival speech/audio");
    // Actual production navLeg copy: long UTF16 label and complete competitors.
    Entity copiedTarget;copiedTarget.name=std::wstring(600,L'x');copiedTarget.actor=3;copiedTarget.worker=7;copiedTarget.id=0x5678;
    copiedTarget.position={45,0,5};copiedTarget.zone.valid=false;copiedTarget.zone.competing.resize(500);
    for(unsigned i=0;i<500;++i) {copiedTarget.zone.competing[i].worker=static_cast<int>(i);copiedTarget.zone.competing[i].range=i+.25;}
    fixtureRouteNavAudio({{5,0,5},{45,0,5}},copiedTarget);
    NavLeg copiedLeg;const auto copiedStarted=std::chrono::steady_clock::now();observingLeg=true;
    for(unsigned i=0;i<1000;++i) check(navLeg(copiedLeg),"actual complete POD native leg");
    observingLeg=false;const auto copiedCost=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-copiedStarted).count();
    check(!legAllocations && !legFrees && std::wcslen(copiedLeg.target.name.data())==600 && copiedLeg.target.zone.competing.count==500 &&
        copiedLeg.target.zone.competing[499].worker==499 && copiedLeg.target.zone.competing[499].range==499.25,"long name/all500 competitor facts copied with Native heap0/0");
    std::printf("METRIC actual POD NavLeg1000 warm copies=%0.3fus, Native heap0/0; component fixture only.\n",copiedCost);
    // Rapid publication can withhold a leg; no read may steer with a torn goal.
    {
        // The game thread reads every frame, so it already holds a whole leg when a publish overlaps.
        NavLeg raced;nativeOwner=true;check(navLeg(raced),"native leg before worker publishes");nativeOwner=false;
        std::atomic<bool> running{true};std::atomic<unsigned> writes{0};
        std::thread worker([&] {
            for(unsigned i=0;running.load();++i) {
                fixtureRouteNavAudio({{5,0,5},{25,0,(i&1)?4.f:6.f},{45,0,5}},copiedTarget);writes.fetch_add(1);
            }
        });
        while(!writes.load()) std::this_thread::yield();
        nativeOwner=true;unsigned reads=0,ready=0,invalid=0,lost=0;
        const auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(300);
        while(std::chrono::steady_clock::now()<until) {
            ++reads;
            if(!navLeg(raced)) ++lost;
            else if(!raced.pendingObservation) {
                ++ready;if(raced.goal.x!=25 || (raced.goal.z!=4 && raced.goal.z!=6)) ++invalid;
            }
        }
        nativeOwner=false;running=false;worker.join();
        std::printf("METRIC native leg reads=%u ready=%u invalid=%u lost=%u during %u worker publishes.\n",reads,ready,invalid,lost,writes.load());
        check(writes.load()>10 && ready && !invalid,"overlapping publications only permit complete steering legs");
        // Live round 38: two overlaps in a row reported "busy" and ended a walk.
        check(!lost,"overlapping publications never lose the native leg");
    }
    gapSwitchCoastFixture();
    chargingWallCoastFixture();
    djoseRecessCoastFixtures();
    djoseCarryFixtures();
    cameraCueFixtures();
    puts("PASS: event-driven route legs, strict endpoints, moving targets, butterfly hazard deltas, depth transitions, route loss, focus and teardown.");
}
