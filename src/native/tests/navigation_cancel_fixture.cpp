// Reuse only the synthetic native/input and semantic speech adapters. Both
// route retirement and Auto walk below link their production implementations.
#define FFX_NAV_CUES_INTEGRATION_TEST
#define main autoWalkComponentFixtureEntry
#include "auto_walk_fixture.cpp"
#undef main
#include "../navigation_scene.hpp"
#include "../navigation_observations.hpp"
#include "test_speech_domains.hpp"
#include "../butterfly_navigation.hpp"

namespace ffx {
void prepareNavRetirement();
bool outputDialogue(const std::wstring& text,bool interrupt,const char* producer,bool) {return output(text,interrupt,producer);}
bool cameraBasis(Point& f,Point& right) {f=forward;right={f.z,0,-f.x};return camera;}
std::vector<Entity> butterflyTargets() {return {};}
void refreshButterflyTarget(Entity&) {}
void refreshButterflyStarter(Entity&) {}
void installWallCues() {}
void captureWallCues() {}
void cancelWallCues() {}
void publishNavAudio(const NavAudioState&) {}
void pauseNavAudio() {}
void pauseNavRouteAudio() {}
void stopNavPreview() {}
void navAudioArrival() {}
void publishPositionalCue(float,float,bool,unsigned) {}
std::wstring describePedestalSide(Point,Point) {return {};}
}
namespace ffx::speechq {void notifyPreparation() noexcept {}}
namespace ffx::nav {void requestNavigationScene() {}}

void socketArrivalFixtures() {
    Mesh mesh;mesh.openPlane=true;mesh.planeY=-18;
    static nav::Scene observation;
    observation.allowed=observation.control=observation.controlled=observation.cameraValid=true;
    observation.epoch=epoch;observation.forward={0,0,1};observation.right={1,0,0};
    observation.audioContext=navAudioContextSerial();observation.collisionSerial=navCollisionSerial();
    speechq::Header header{};header.generation=epoch;
    // The three stationary poses from Live check 12, with the copied pedestal
    // centred at the guide's reset position. This models steering, not physics.
    for(Point start:{Point{7.24,-18,16.16},Point{7.75,-18,21.94},Point{-6.72,-18,29.91}}) {
        nativeOwner=true;stopAutoWalk();player=start;forward={0,0,1};faceCalls=0;faceResult=true;
        Entity socket;socket.worker=1;socket.name=L"Pedestal";socket.position={0,-18,24};
        auto& zone=socket.zone;zone.valid=zone.talk=zone.preciseTalk=true;zone.shape=1;
        zone.center=zone.obstacle=socket.position;zone.range=9.6;zone.height=5;zone.obstacleRadius=6;
        zone.approach={start.x>0?1.0:-1.0,0,0};
        const auto observe=[&] {
            nativeOwner=false;observation.player=player;++observation.observationSerial;
            updateOwnedNavAudio(observation,mesh,{socket},header,L"");nativeOwner=true;
        };
        observe();nativeOwner=false;
        const auto route=navigationRouteOwned(mesh,player,socket,{socket});
        check(!route.empty(),"live socket pose has a collision-checked approach");
        routeNavAudio(route,socket);nativeOwner=true;startAutoWalk();
        // Starting during the input pump is followed by that pump's update.
        updateAutoWalk();speech.clear();
        for(unsigned frame=0;frame<240 && autoWalkActive();++frame) {
            observe();clockValue+=33;updateAutoWalk();updateAutoWalk();
            const auto keys=keyboard();
            const double x=(keys[0xcd]?1.0:0)-(keys[0xcb]?1.0:0);
            const double z=(keys[0xc8]?1.0:0)-(keys[0xd0]?1.0:0);
            const double length=std::hypot(x,z);
            if(length) {player.x+=x*.25/length;player.z+=z*.25/length;}
        }
        NavLeg arrived;
        check(!autoWalkActive() && navLeg(arrived) && arrived.arrived && inInteractionZone(zone,player),
            "each stalled socket pose reaches its named face within bounded native updates");
        const auto released=keyboard();pad::State pad;autoWalkController(pad);
        check(faceCalls==1 && !released[0xc8] && !released[0xcb] && !released[0xd0] && !released[0xcd] && !pad.lx && !pad.ly,
            "socket handoff faces once and releases keyboard and controller movement");
        std::array<uint8_t,256> enter{};enter[0x1c]=0x80;autoWalkKeyboard(enter.data());
        check(enter[0x1c]==0x80 && !enter[0xc8] && !enter[0xcb] && !enter[0xd0] && !enter[0xcd],
            "first fresh Enter after socket arrival reaches native input without movement");
        nativeOwner=false;clearNavRoute();nativeOwner=true;
    }
}

int main() {
    using namespace ffx;
    memory=reinterpret_cast<uintptr_t>(VirtualAlloc(nullptr,0x2100000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    check(memory!=0,"isolated native field configuration");prepareNavRetirement();
    static nav::Scene observation;Mesh mesh;mesh.openPlane=mesh.fixedHeight=true;
    Entity target;target.name=L"Cancel fixture goal";target.position={0,0,100};target.worker=1;
    observation.control=observation.controlled=true;
    for(bool nativeClear:{false,true}) {
        nativeOwner=false;observation.epoch=epoch;observation.allowed=true;observation.cameraValid=true;
        observation.forward={0,0,1};observation.right={1,0,0};observation.audioContext=navAudioContextSerial();observation.collisionSerial=navCollisionSerial();
        speechq::Header header{};header.generation=epoch;
        updateOwnedNavAudio(observation,mesh,{target},header,L"");routeNavAudio({{},target.position},target);
        nativeOwner=true;begin();check(autoWalkActive(),"real route starts real Auto walk");speech.clear();
        nativeOwner=nativeClear;clearNavRoute();
        nativeOwner=true;updateAutoWalk();
        stopAutoWalk();
        check(!autoWalkActive() && speech.size()==1 && speech.back()==L"Auto walk stopped: route lost",
            "route cleared before explicit cancellation still reports one stop");
    }
    nativeOwner=false;speechq::Header header{};header.generation=epoch;
    updateOwnedNavAudio(observation,mesh,{target},header,L"");
    routeNavAudio({{},target.position},target);
    nativeOwner=true;begin();check(keyboard()[0xc8],"fresh route supplies a movement mask");
    nativeOwner=false;updateOwnedNavAudio(observation,mesh,{},header,L"");
    nativeOwner=true;check(!keyboard()[0xc8] && autoWalkActive(),"first missing observation invalidates the old mask immediately");
    pad::State smallInput;smallInput.lx=2000;autoWalkController(smallInput);
    check(smallInput.lx==2000 && !smallInput.ly,"missing observation preserves the player's original stick input");
    nativeOwner=false;updateOwnedNavAudio(observation,mesh,{target},header,L"");
    nativeOwner=true;check(!keyboard()[0xc8],"a recovered worker route does not re-enable the pre-gap mask");
    updateAutoWalk();check(keyboard()[0xc8],"fresh native steering resumes after the target returns");
    InteractionShape exitLine{};
    exitLine.valid=true;exitLine.shape=2;exitLine.height=2;exitLine.center={-5,0,0};exitLine.end={5,0,0};
    check(crossedExitBoundary(exitLine,{0,0,-2},{0,0,2}) && !crossedExitBoundary(exitLine,{6,0,-2},{6,0,2}) &&
        !crossedExitBoundary(exitLine,{0,3,-2},{0,3,2}),"exit crossing requires the actual segment and floor");
    socketArrivalFixtures();
    // Feed the two recorded poses through the ordinary (height-sensitive)
    // waypoint owner. The log does not contain the intervening movement.
    {
        const Point start{-1187.811,-4.279,-227.520},bend{-1335.261,39.736,-174.242},next{-1392.980,37.340,-138.947};
        Entity feather;feather.name=L"Chocobo feather";feather.position=next;
        Mesh terrain;speechq::Header header{};header.generation=epoch;
        stopAutoWalk();nativeOwner=false;clearNavRoute();
        observation.epoch=epoch;observation.allowed=true;observation.collisionSerial=navCollisionSerial();
        const auto observe=[&](Point pose) {
            observation.player=pose;updateOwnedNavAudio(observation,terrain,{feather},header,L"");
        };
        observe(start);routeNavAudio({start,bend,next},feather);
        const auto expectGoal=[&](Point pose,Point expected,const char* why) {
            observe(pose);NavLeg current;check(navLeg(current) && !current.arrived && distanceXZ(current.goal,expected)<.001,why);
        };
        expectGoal({-1334.749,39.773,-176.283},bend,"mounted no-progress sample remains short of the first bend");
        expectGoal({-1336.229,39.413,-171.397},bend,"reroute origin lies past the bend but outside its lateral tolerance");
        expectGoal({bend.x,bend.y+8.01,bend.z},bend,"a matching X/Z on another level cannot advance the bend");
        expectGoal(bend,next,"an observation at the bend advances to the next waypoint");
        clearNavRoute();nativeOwner=true;
    }
    VirtualFree(reinterpret_cast<void*>(memory),0,MEM_RELEASE);
    std::puts("PASS: production route-clear/Auto walk interleaving reports one stop for native and worker cancellation.");
}
