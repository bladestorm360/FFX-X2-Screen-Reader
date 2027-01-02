#include "ffx2_nav_walk.hpp"
#include "ffx2_nav.hpp"
#include "ffx2_celsius_lift.hpp"
#include "log_capture.hpp"
#include "nonblocking_snapshots.hpp"
#include "mod_menu.hpp"
#include "mod_state.hpp"
#include "settings.hpp"
#include "process_storage.hpp"
#include "field_controls.hpp"
#include "walk_octant.hpp"
#include "walk_arrival.hpp"
#include "walk_progress.hpp"
#include "nav_field.hpp"
#include <algorithm>

#if FFX2_SUPPORT
namespace ffx::x2nav {
namespace {
struct Plan {
    unsigned request=0,epoch=0,room=0,count=0,update=0;
    ULONGLONG at=0;
    uintptr_t actor=0,root=0,triangles=0,vertices=0;
    unsigned triangleCount=0;
    float scale=0;
    int floorId=-1;
    nav::CollisionSnapshot collision;
    Target target;
    std::array<Point,96> points;
};
async::AtomicSnapshot<Plan> offered;
struct Update {
    unsigned request=0,serial=0,epoch=0;
    ULONGLONG at=0;
    Pose pose;
    Target target;
};
struct RouteContext {unsigned request=0,completedUpdate=0;Floor floor;InteractionZone zone;};
ProcessStorage<RouteContext> routeContext; // Preparation owner only; never read native pointers here.
std::atomic<unsigned> wanted{0};
std::atomic<unsigned> revision{1};
// Serial, active plan and progress belong exclusively to the field/input owner.
unsigned serial=0,fieldEpoch=0,leg=0,fieldRoom=0,roomVisit=0;
uintptr_t fieldActor=0;
ULONGLONG lastField=0,updateSince=0;
PoseFailure gapFailure=PoseFailure::None; // Last missed pose of the active walk.
bool liftTransition=false;
unsigned pendingUpdate=0;
Plan active;
Point lastPlayer;
unsigned completed=0;
bool completedOnPad=false;
TalkArrival arrival;
WalkProgress progress;
WalkOctant steering;
unsigned firstLeg(const Plan& plan,Point player) {
    unsigned next=1;
    // Re-adopting an already reached waypoint is not new player progress.
    while(next+1<plan.count && distanceXZ(plan.points[next],player)<=ArrivalCloseUnits) ++next;
    return next;
}
void stop(const wchar_t* why) {
    if(cancelWalk()) output(why,false,"ffx2-auto-walk");
}
void arrive(unsigned request) {
    completed=request;stop(L"Arrived.");
}
const char* changedFloor(const Plan& walk,TargetChange& change) {
    std::array<uint32_t,16> remaps;
    if(change.differs("floor root",walk.root,read<uintptr_t>(fieldAddress(Ffx2Only::FloorRoot))) ||
       change.differs("floor triangles",walk.triangles,read<uintptr_t>(fieldAddress(Ffx2Only::FloorTriangles))) ||
       change.differs("floor vertices",walk.vertices,read<uintptr_t>(fieldAddress(Ffx2Only::FloorVertices))) ||
       change.differs("floor triangle count",walk.triangleCount,read<unsigned>(fieldAddress(Ffx2Only::FloorCount))) ||
       change.differs("floor scale",walk.scale,read<float>(fieldAddress(Ffx2Only::FloorScale)))) return "floor";
    if(change.differs("collision groups available",1,
        copy(fieldAddress(Ffx2Only::CollisionGroups)+48*4,remaps.data(),sizeof remaps))) return "collision groups";
    for(unsigned i=0;i<remaps.size();++i)
        if(change.differs("collision group remap",walk.collision.remaps[i],remaps[i])) return "collision groups";
    const auto flags=read<unsigned>(walk.actor+0x1a4,~walk.collision.actorFlags);
    return ((flags ^ walk.collision.actorFlags)&nav::Group13BlockedFlag) &&
        change.differs("actor flags",walk.collision.actorFlags,flags)?"actor flags":nullptr;
}
}
bool recentField(unsigned epoch) {
    const auto limit=wanted.load() && gapFailure!=PoseFailure::None?WalkFieldGapMs:250;
    return lastField && fieldEpoch==epoch && GetTickCount64()-lastField<=limit;
}
unsigned fieldRevision() {return revision.load();}
const std::atomic<unsigned>& fieldRevisionCounter() {return revision;}
unsigned fieldRoomVisit() {return roomVisit;} // Native owner only.
namespace {
const char* poseFailureName(PoseFailure failure) {
    switch(failure) {
    case PoseFailure::Controller: return "controller";
    case PoseFailure::NullActor: return "controlled actor null";
    case PoseFailure::PlayerWorker: return "player worker unavailable";
    case PoseFailure::InactiveActor: return "controlled actor not live";
    case PoseFailure::Position: return "position";
    case PoseFailure::Yaw: return "yaw";
    case PoseFailure::Room: return "room";
    case PoseFailure::Unavailable: return "reader unavailable";
    case PoseFailure::ControlTransition: return "field control transition";
    default: return "none";
    }
}
void controlStop(const char* site,unsigned epoch,const TargetChange& change,PoseFailure failure,bool expired=false) {
    if(wanted.load()) {
        const auto ctrl=fieldAddress(Ffx2Only::FieldController);
        recordLog("FFX-2 auto walk stop: %s field=%s old=%.17g new=%.17g epoch=%u field-epoch=%u field-age-ms=%llu controller-state=%u controller-flags=%u pose-test=%s room=%u destination-id=%u pilot=%u",
            site,change.field,change.before,change.after,epoch,fieldEpoch,GetTickCount64()-lastField,
            read<uint8_t>(ctrl,0xff),read<uint16_t>(ctrl+0x1a,0xffff),poseFailureName(failure),fieldRoom,
            active.request?active.target.local:~0u,static_cast<unsigned>(active.request && active.target.bridgePilot));
        stop(expired?L"Auto walk stopped: player control disabled":L"Auto walk stopped. Field control changed.");
    }
}
// The Bridge pad interrupted the last approach at 4.5 steps from Brother.
// Live round 13 saw controller 139 there and round 14 saw 137, the same value
// as the Gagazet tutorial, so the state cannot tell them apart. Only the
// Brother target in its own room within five steps counts. This is not a
// talk radius.
bool finishPilotApproach(const Pose* pose,unsigned epoch,const char* site) {
    if(!active.request || !active.target.bridgePilot) return false;
    const unsigned controller=read<uint8_t>(fieldAddress(Ffx2Only::FieldController));
    double steps=-1;
    TargetChange change;
    // Once per walk. The caller retires this request immediately on decline.
    const auto decline=[&](const char* reason) {
        recordLog("FFX-2 pilot pad declined: reason=%s controller=%u steps=%.2f site=%s field-age-ms=%llu destination-id=%u source=%s old=%.17g new=%.17g",
            reason,controller,steps,site,GetTickCount64()-lastField,active.target.local,
            !pose?"unavailable":pose->viaPlayerWorker?"player-worker":"controlled",change.before,change.after);
        return false;
    };
    if(gapFailure!=PoseFailure::Controller) return decline(poseFailureName(gapFailure));
    if(active.request!=wanted.load()) return decline("request");
    if(active.epoch!=epoch) return decline("epoch");
    if(active.room!=fieldRoom) return decline("room");
    if(!gameFocused()) return decline("focus");
    if(modMenuActive()) return decline("menu");
    if(!setting(Setting::AutoWalk)) return decline("AutoWalk");
    if(controller!=137 && controller!=139) return decline("controller state");
    // The pump can reach the deadline before movement. Never use lastPlayer
    // or the old failure reason as evidence of the player's current location.
    // At 137 the pad holds control, so read the live pose without it.
    Pose fresh;
    if(!pose) {
        PoseFailure failure;
        if(!fieldPose(fresh,&failure,PoseUse::PilotPad)) return decline(poseFailureName(failure));
        pose=&fresh;
    }
    if(!pose->camera) return decline("camera");
    if(pose->actor!=fieldActor || pose->actor!=active.actor) return decline("player changed");
    if(pose->room!=fieldRoom) return decline("pose room");
    PilotTalkState talk;
    if(changedFloor(active,change) || !pilotPadTarget(*pose,active.target,change,talk)) return decline(change.field);
    steps=distanceXZ(pose->player,active.target.position)/nav::UnitsPerStep;
    if(steps>5) return decline("distance");
    recordLog("FFX-2 pilot pad arrival: field-age-ms=%llu controller-state=%u destination-id=%u steps=%.2f site=%s source=%s "
        "talk-state=0x%04x flags36=0x%02x aa=0x%02x ab=0x%02x",
        GetTickCount64()-lastField,controller,active.target.local,steps,site,pose->viaPlayerWorker?"player-worker":"controlled",
        talk.state,talk.flags36,talk.aa,talk.ab);
    completedOnPad=true;
    arrive(active.request);
    lastField=0; // Only a movement tick may restore field availability.
    // State 137 cannot reach the normal movement cue capture. Hand the
    // validated final position to the same worker without resuming control.
    // A null ControlledActor also blocks ordinary movement at 139.
    // Even with control back at 139 the talk worker can still be disabled.
    nav::FieldTrack track;
    if(nav::readFieldTrack(track) && track.walk==completed && track.epoch==epoch &&
       track.visit==roomVisit && track.revision==fieldRevision())
        nav::captureFieldMotion(track,*pose,active.target,true);
    return true;
}
// The Bridge can withdraw control while leaving the pilot area for the
// elevator. A controller value alone also occurs in tutorials elsewhere.
bool bridgeLiftTransition() {
    if(fieldRoom!=182 || !active.request || active.request!=wanted.load() || active.target.kind!=5) return false;
    const auto& t=active.target;
    const auto lift=celsius::findScript(t.script,t.scriptLength,t.scriptWorkers);
    const auto ctrl=fieldAddress(Ffx2Only::FieldController);
    return lift && lift->elevator==t.local && read<uint8_t>(ctrl)==137 && read<uint16_t>(ctrl+0x1a,0xffff)==0;
}
// hiku2900 crossing 54 withdraws control, runs player entry 10 and
// restores control beyond the usual two-step drift window. Match both
// ends of this specific jump. The old route must never steer the landing.
bool pilotExit(const Pose& pose) {
    return scriptIs(active.target,"hiku2900",84310,56) && active.target.local==37 &&
        distanceXZ(lastPlayer,{-15.70,0,-94.72})<=5 && std::abs(lastPlayer.y-18.98)<=3 &&
        distanceXZ(pose.player,{-16.735,0,-62.891})<=2 && std::abs(pose.player.y-15.082)<=2;
}
// Both native callbacks can see the first missing or recovered pose. Measure
// from the last verified movement tick. A failed sample never supplies axes.
enum class WalkSite { Movement,Pad,Pump };
bool walkPoseReady(const Pose* pose,unsigned epoch,PoseFailure failure,WalkSite source,unsigned* replan=nullptr) {
    const bool pad=source==WalkSite::Pad;
    const char* site=pad?"sampleWalkAxis":source==WalkSite::Pump?"checkWalkGap":"observeFieldTick";
    const bool canWait=failure!=PoseFailure::None && failure!=PoseFailure::Unavailable && failure!=PoseFailure::Room;
    const bool tracking=lastField && wanted.load();
    const auto room=pose?pose->room:(tracking && canWait?read<uint16_t>(fieldAddress(Ffx2Only::FieldSave),0xffff):fieldRoom);
    const bool same=lastField && fieldEpoch==epoch && generation()==epoch && fieldRoom==room;
    // The controller can regain bit 1 before the player is attached.
    // Preserve a witnessed controller gap across that null-actor interval.
    const bool reattaching=(active.target.bridgePilot || liftTransition) && gapFailure==PoseFailure::Controller && failure==PoseFailure::NullActor;
    if(!pose && tracking && same && canWait && !reattaching) {
        gapFailure=failure;
        if(source!=WalkSite::Pump) liftTransition=failure==PoseFailure::Controller && bridgeLiftTransition();
    }
    const bool gap=tracking && same && gapFailure!=PoseFailure::None && (pose || canWait);
    const auto age=GetTickCount64()-lastField;
    const bool expired=gap && age>WalkFieldGapMs;
    if(!pose && gap && !expired) return false;
    // Never steer on a stale plan. Retain only the user's request for up
    // to the existing encounter arm bound. Require a fresh movement tick,
    // the original actor, floor and destination, then rebuild on the worker.
    const bool landed=gap && liftTransition && pose && pilotExit(*pose);
    if((expired || landed) && liftTransition && age<=ArmMs && gameFocused() && !modMenuActive() && setting(Setting::AutoWalk)) {
        if(!pose || pad) return false;
        TargetChange verify;
        if(replan && pose->camera && pose->actor==fieldActor && (landed || distanceXZ(lastPlayer,pose->player)<=2*nav::UnitsPerStep) &&
           !changedFloor(active,verify) && currentTarget(*pose,active.target)) {
            *replan=active.request;cancelWalk();return false;
        }
    }
    if(landed) {
        stop(L"Auto walk stopped. The destination or floor changed.");return false;
    }
    if(expired && finishPilotApproach(pose,epoch,site)) return false;

    TargetChange change;
    if((tracking && change.differs("epoch",epoch,generation())) ||
       (lastField && (change.differs("epoch",fieldEpoch,epoch) || change.differs("room",fieldRoom,room))) ||
       change.differs("pose",1,pose!=nullptr && !expired) ||
       (pose && lastField && change.differs("actor",fieldActor,pose->actor)) ||
       ((pad || lastField) && !gap && change.differs("recentField",1,recentField(epoch)))) {
        if(tracking && active.request && gameFocused() && !modMenuActive() && setting(Setting::AutoWalk))
            nav::interruptFieldWalk(active.request,fieldRoom,lastPlayer);
        controlStop(site,epoch,change,expired?gapFailure:failure,expired);
        if(lastField) ++revision;
        lastField=0;gapFailure=PoseFailure::None;
        return false;
    }
    // The withdrawal hook runs before the native setter. A pad read can
    // still see the old actor. Only a fresh movement tick may resume steering.
    return pose!=nullptr && !(pad && gap);
}
}
void checkWalkGap(unsigned epoch) {
    // The input pump continues even if the field stops calling both hooks.
    if(wanted.load() && gapFailure!=PoseFailure::None)
        walkPoseReady(nullptr,epoch,gapFailure,WalkSite::Pump);
}
unsigned observeFieldTick(const Pose* pose,unsigned epoch,PoseFailure failure) {
    unsigned replan=0;
    walkPoseReady(pose,epoch,failure,WalkSite::Movement,&replan);
    if(pose) {
        gapFailure=PoseFailure::None;liftTransition=false;
        if(fieldEpoch!=epoch || fieldRoom!=pose->room) ++roomVisit;
        fieldEpoch=epoch;fieldRoom=pose->room;fieldActor=pose->actor;lastPlayer=pose->player;lastField=GetTickCount64();
    }
    return replan;
}
unsigned requestWalk() {
    nav::forgetFieldWalk();completed=0;completedOnPad=false;
    if(!++serial) ++serial;
    gapFailure=PoseFailure::None;liftTransition=false;wanted.store(serial);return serial;
}
unsigned currentWalk() {return wanted.load();}
unsigned arrivedWalk() {return completed;}
bool arrivedOnPilotPad() {return completedOnPad;}
bool cancelWalk() {active.request=0;gapFailure=PoseFailure::None;return wanted.exchange(0)!=0;}
void rejectWalk(unsigned request) {if(request) wanted.compare_exchange_strong(request,0);}
namespace {
bool publishWalk(unsigned request,unsigned update,unsigned epoch,ULONGLONG at,const Pose& pose,const Target& target,
                 const Floor& floor,const std::vector<Point>& points) {
    Plan plan{};
    if(nativeGameThread() || !request || wanted.load()!=request || points.size()<2 || points.size()>plan.points.size() ||
       GetTickCount64()-at>250 || generation()!=epoch) return false;
    plan.request=request;plan.update=update;plan.epoch=epoch;plan.room=pose.room;plan.actor=pose.actor;plan.root=floor.root;
    plan.triangles=floor.triangleSource;plan.vertices=floor.vertexSource;
    plan.triangleCount=floor.triangleCount;plan.scale=floor.scale;
    plan.floorId=pose.floor;
    plan.at=at;plan.target=target;plan.collision=floor.collision;plan.count=static_cast<unsigned>(points.size());
    std::copy(points.begin(),points.end(),plan.points.begin());offered.publish(plan);return true;
}
}
bool offerWalk(unsigned request,unsigned epoch,ULONGLONG at,const Pose& pose,const Target& target,
               const Floor& floor,const std::vector<Point>& points,const InteractionZone& zone) {
    if(!publishWalk(request,0,epoch,at,pose,target,floor,points)) return false;
    routeContext.prepare();auto& context=routeContext.get();
    context.request=request;context.completedUpdate=0;context.floor=floor;context.zone=zone;
    return true;
}
bool prepareWalkUpdate(const speechq::Header& h,const std::wstring& bytes) {
    if(bytes.size()*sizeof(wchar_t)!=sizeof(Update)) return false;
    if(nativeGameThread() || !routeContext.ready()) return true;
    Update update;std::memcpy(&update,bytes.data(),sizeof update);
    auto& context=routeContext.get();
    if(update.request!=wanted.load() || update.request!=context.request || update.serial<=context.completedUpdate ||
       update.epoch!=h.generation || update.epoch!=generation() || GetTickCount64()-update.at>250) return true;
    auto mesh=decodeFloor(context.floor,update.pose.floor,update.pose.player);
    auto zone=context.zone;zone.center=update.target.talkCenter;
    auto points=interactionRoute(mesh,update.pose.player,zone);
    // Reaching a moved talk zone still needs the native facing/range check.
    if(inInteractionZone(zone,update.pose.player)) points={update.pose.player,update.pose.player};
    if(publishWalk(update.request,update.serial,update.epoch,update.at,update.pose,update.target,context.floor,points))
        context.completedUpdate=update.serial;
    return true;
}
namespace {
bool fieldControl(unsigned epoch,Pose& pose) {
    TargetChange control;
    if(control.differs("AutoWalk",1,!!setting(Setting::AutoWalk)) ||
       control.differs("gameFocused",1,gameFocused()) || control.differs("modMenuActive",0,modMenuActive())) {
        controlStop("sampleWalkAxis",epoch,control,PoseFailure::None);return false;
    }
    float angleOffset=0;
    if(control.differs("angle override",0,read<uint8_t>(fieldAddress(Ffx2Only::FieldAngleOverride),1)) ||
       (!(std::abs(angleOffset=read<float>(fieldAddress(Ffx2Only::FieldAngleOffset),NAN))<.01) &&
        control.differs("angle offset",0,angleOffset))) {
        controlStop("sampleWalkAxis",epoch,control,PoseFailure::None);return false;
    }
    PoseFailure failure;
    const bool valid=fieldPose(pose,&failure);
    if(!walkPoseReady(valid?&pose:nullptr,epoch,failure,WalkSite::Pad)) return false;
    if(control.differs("camera",1,pose.camera)) {
        controlStop("sampleWalkAxis",epoch,control,PoseFailure::None);return false;
    }
    return true;
}
bool adoptRoute(unsigned request,const Pose& pose,uint64_t now) {
    if(active.request!=request) {
        Plan p;
        if(!offered.tryRead(p) || p.request!=request) return false;
        if(now-p.at>250 || distanceXZ(p.points[0],pose.player)>2) {
            stop(L"Route expired. Request the route again.");return false;
        }
        active=p;leg=firstLeg(p,pose.player);
        arrival={};steering={};progress.start(p.points[leg],pose.player,now);
        pendingUpdate=0;updateSince=0;
    } else if(pendingUpdate) {
        Plan p;
        if(offered.tryRead(p) && p.request==request && p.update==pendingUpdate && now-p.at<=250 &&
           distanceXZ(p.points[0],pose.player)<=2) {
            // FFX measures player advance toward the previous goal before
            // rebasing progress. Target motion alone must not reset the timer.
            const unsigned next=firstLeg(p,pose.player);
            progress.adopt(pose.player,p.points[next],now);
            // A replacement leg may turn immediately. Its first sample selects
            // a new octant before hysteresis applies to subsequent samples.
            active=p;leg=next;pendingUpdate=0;updateSince=0;steering={};
            arrival.followingCenter=false;
        }
    }
    return true;
}
bool refreshRoute(unsigned request,unsigned epoch,const Pose& pose,const Target& refreshed,bool moved,bool steeringNeeded,uint64_t now) {
    if(moved || pendingUpdate) {
        if(!updateSince) updateSince=now;
        // A neutral settle uses only the freshly checked target. Keep the
        // original deadline so an expired route can never resume steering.
        if(steeringNeeded && now-updateSince>250) {stop(L"Auto walk stopped. Destination update unavailable.");return false;}
        if(!pendingUpdate) {
            Update update;update.request=request;update.serial=active.update+1;update.epoch=epoch;
            update.at=now;update.pose=pose;update.target=refreshed;
            if(speechq::captureDomain(speechq::Ffx2WalkDomain,update,epoch)) pendingUpdate=update.serial;
        }
    } else updateSince=0;
    return true;
}
TalkStep talkStep(const Pose& pose,const Target& target,bool final,Point endpoint,bool moved,uint64_t now) {
    // A static endpoint belongs to the selected target even where talk zones overlap.
    const bool eligible=moved || pendingUpdate || distanceXZ(pose.player,endpoint)<=ArrivalCloseUnits;
    double distance=distanceXZ(pose.player,target.talkCenter);
    const double height=std::abs(pose.player.y-target.talkCenter.y);
    if(target.talkHeight<0) distance=std::hypot(distance,height);
    const bool inZone=final && target.kind==1 && distance<target.talkRange &&
        (target.talkHeight<0 || height<target.talkHeight);
    const bool facing=inZone && (arrival.followingCenter || eligible) && talkFacing(captureTalkView(),target)!=Facing::Away;
    return arrival.step(pose.player,inZone,eligible,distance<target.talkRange-ArrivalHomeUnits,facing,now);
}
}
// Both bytes have just been sampled from the native pad. The only reader of
// this pair is field movement. The next sample replaces both unconditionally.
void sampleWalkAxis(Event& e) {
    const auto request=wanted.load();
    if(!nativeGameThread() || e.epoch!=generation() || !modEnabled.load() || (!request && !nav::awaitingFieldWalk())) return;
    const auto axes=fieldAddress(Ffx2Only::FieldAxes);
    const unsigned input=read<uint16_t>(axes);
    const int horizontal=input>>8,vertical=input&255;
    if(!wanted.load()) {
        if(battleState()==BattleState::Field && (std::abs(horizontal-128)>16 || std::abs(vertical-128)>16))
            nav::forgetFieldWalk();
        return;
    }
    if(read<unsigned>(fieldAddress(Ffx2Only::FieldButtons),~0u)!=0 ||
       std::abs(horizontal-128)>16 || std::abs(vertical-128)>16) {
        stop(L"Auto walk stopped.");return;
    }
    Pose pose;
    if(!fieldControl(e.epoch,pose)) return;
    const auto now=GetTickCount64();
    if(!adoptRoute(request,pose,now)) return;
    TargetChange change;
    const char* changed=change.differs("epoch",active.epoch,e.epoch)?"epoch":
        change.differs("room",active.room,pose.room)?"room":
        change.differs("actor",active.actor,pose.actor)?"actor":changedFloor(active,change);
    Target refreshed;
    if(changed || !currentTarget(pose,active.target,&changed,&change,&refreshed)) {
        recordLog("FFX-2 auto walk stop: %s field=%s old=%.17g new=%.17g destination-worker=%u destination-id=%u floor-id=%d->%d",
            changed,change.field,change.before,change.after,active.target.worker,active.target.local,active.floorId,pose.floor);
        stop(L"Auto walk stopped. The destination or floor changed.");return;
    }
    const bool moved=distanceXZ(active.target.position,refreshed.position)>.1 ||
        distanceXZ(active.target.talkCenter,refreshed.talkCenter)>.1;
    const bool final=leg+1==active.count;
    auto goal=active.points[leg];
    const bool following=arrival.followingCenter && arrival.episode;
    const auto talk=talkStep(pose,refreshed,final,goal,moved,now);
    if(talk==TalkStep::Home) {
        goal=refreshed.talkCenter;
        if(!following) progress.adopt(pose.player,goal,now);
        else progress.goal=goal;
    } else if(talk==TalkStep::FollowRoute && following) {
        progress.adopt(pose.player,goal,now);
    }
    if(talk==TalkStep::Arrived) {arrive(request);return;}
    if(!refreshRoute(request,e.epoch,pose,refreshed,moved,talk!=TalkStep::Hold,now)) return;
    if(talk==TalkStep::Hold) return; // Leave the fresh native pad sample unassisted.
    const double d=distanceXZ(pose.player,goal);
    const auto side=[&](Point p) {const auto& t=active.target;
        return (p.x-t.position.x)*(t.end.z-t.position.z)-(p.z-t.position.z)*(t.end.x-t.position.x);};
    bool reached=d<=ArrivalCloseUnits && talk==TalkStep::FollowRoute;
    if(reached && final) {
        const auto& t=active.target;
        if(t.kind!=1) {
            const auto before=side(active.points[leg-1]),nowSide=side(pose.player);
            reached=before*nowSide<0 || (std::abs(before)<1e-8 && nowSide*side(goal)>0);
        } else reached=false; // Talk arrival is decided only by the live zone check above.
    }
    if(reached) {
        if(++leg==active.count) {arrive(request);return;}
        progress.nextWaypoint(pose.player,active.points[leg],now);return;
    }
    if(progress.fieldBlocked(pose.player,d,now)) {stop(L"Auto walk stopped. Movement blocked.");return;}
    const double dx=goal.x-pose.player.x,dz=goal.z-pose.player.z;
    const auto octant=steering.choose(std::atan2(dx*pose.forward.z-dz*pose.forward.x,
        dx*pose.forward.x+dz*pose.forward.z)*180/3.141592653589793,now);
    constexpr int right[]={0,1,1,1,0,-1,-1,-1},front[]={1,1,0,-1,-1,-1,0,1};
    const auto pair=static_cast<uint16_t>(((128+right[octant]*80)<<8) | (128-front[octant]*80));
    if(!write<uint16_t>(axes,pair)) stop(L"Auto walk stopped. Field input unavailable.");
}
}
#endif
