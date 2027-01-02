#include "nav_field.hpp"
#if FFX2_SUPPORT
#include "camera_direction.hpp"
#include "ffx2_gagazet_route.hpp"
#include "nav_format.hpp"
#include "navigation_cancel.hpp"
#include "nav_filter.hpp"
#ifdef FFX_DEV_UTILITIES
#include "log_capture.hpp"
#endif
#include "nonblocking_snapshots.hpp"
#include "process_storage.hpp"
#include "settings.hpp"
#include "walk_progress.hpp"

namespace ffx::nav {
// Besaid raised clues (Ancient Road pillar) sit on a floor reached only by
// holding the action button toward its edge. The mesh still links that floor,
// so the route ends one short leg away with the control well above the player.
// Field Y grows downward: top -36.96 against ground -32.04 at Ancient Road.
std::wstring climbHint(const Entity& target,Point player,const std::vector<Point>& points) {
    constexpr double Rise=3,NearSteps=2.5;
    const auto& zone=target.zone;
    if(target.climbKey.empty() || zone.shape!=3 || !zone.talk || !(zone.center.y<player.y-Rise)) return {};
    double length=0;
    for(size_t i=1;i<points.size();++i) length+=distanceXZ(points[i-1],points[i]);
    if(length>NearSteps*UnitsPerStep) return {};
    const auto bearing=destinationDirection(player,zone.center,false);
    if(bearing==L"here") return {};
    return L"Raised. Hold "+target.climbKey+L" and move "+bearing+L" to climb";
}
// Two native crossings need the action button held while moving:
// - Besaid Beach links its ground to the clue B ledge through near-vertical
//   floor faces (Y -36 to -65.5 within 0.01 units of X/Z). Walking off the
//   ledge drops without input, so only rises need the cue.
// - Collision group 15 faces (Beach slope faces 1104/1105, Gagazet jump
//   terraces) block plain movement; holding the button carries the player
//   across (Docs/ffx2-addresses.md, group 15 branch at 0x2ec470).
namespace {
constexpr unsigned ActionGroup=15;
struct RouteClimb {size_t base=0,top=0;};
bool actionLeg(const Mesh& mesh,Point a,Point b) {
    if(distanceXZ(a,b)<=.05) return false;
    const int t=findTriangle(mesh,{(a.x+b.x)/2,(a.y+b.y)/2,(a.z+b.z)/2});
    return t>=0 && mesh.triangles[static_cast<size_t>(t)].collisionGroup==ActionGroup;
}
RouteClimb routeClimb(const Mesh& mesh,const std::vector<Point>& points) {
    constexpr double Rise=3,Wall=.5;
    for(size_t base=0;base+1<points.size();++base) {
        size_t top=base;
        while(top+1<points.size() && distanceXZ(points[top],points[top+1])<Wall && points[top+1].y<points[top].y) ++top;
        if(points[base].y-points[top].y>Rise) return {base,top};
        top=base;
        while(top+1<points.size() && actionLeg(mesh,points[top],points[top+1])) ++top;
        if(top>base) return {base,top};
    }
    return {};
}
}
std::wstring climbRouteText(const Mesh& mesh,const std::vector<Point>& points,const std::wstring& key,bool partial) {
    constexpr double Rise=3;
    const auto climb=routeClimb(mesh,points);
    if(!climb.top) return {};
    const std::vector<Point> before(points.begin(),points.begin()+static_cast<std::ptrdiff_t>(climb.base)+1);
    const std::vector<Point> after(points.begin()+static_cast<std::ptrdiff_t>(climb.top),points.end());
    const Point base=points[climb.base],top=points[climb.top];
    // A wall climb has no ground run, so it faces the first leg beyond it.
    std::wstring bearing=distanceXZ(base,top)>.05?direction({top.x-base.x,0,top.z-base.z}):L"";
    for(size_t i=1;i<after.size() && bearing.empty();++i)
        if(distanceXZ(after[i-1],after[i])>.05) bearing=direction({after[i].x-after[i-1].x,0,after[i].z-after[i-1].z});
    if(bearing.empty()) return {};
    const auto approach=routeDirectionsText(before,UnitsPerStep,partial),rest=routeDirectionsText(after,UnitsPerStep,partial);
    const auto hold=L" "+(key.empty()?std::wstring(L"the action button"):key)+L" and move "+bearing+
        (base.y-top.y>Rise?L" to climb":L" to cross");
    auto text=approach.empty()?L"Hold"+hold:approach+L". Then hold"+hold;
    if(!rest.empty()) text+=L". Then "+rest;
    return text;
}
namespace {
using namespace x2nav;
// A battle can rebuild the field actors. Keep the selected authored identity
// across that handoff so the same row index cannot select a different worker.
struct FieldBrowser : Browser {
    unsigned epoch=0,room=0,visit=0,revision=0,walk=0;
    Target identity{};
    Entity destination;
    bool finishBase=false;
};
ProcessStorage<FieldBrowser> browser;
async::AtomicSnapshot<FieldTrack> tracking;
unsigned serial=0; // Preparation owner.
BattleResume resume; // Native owner.
unsigned interrupted=0;

bool current(const FieldRequest& f) {
    return f.epoch==generation() && f.revision==fieldRevision();
}
void say(const FieldRequest& f,const speechq::Header& h,std::wstring text,bool interrupt=true) {
    if(h.generation!=f.epoch || generation()!=f.epoch) return;
    if(f.revision!=fieldRevision()) {
        if(f.refresh || f.resume) return;
        if(f.query==BrowseAction::Route) text=L"Field changed. Request the route again.";
        else if(interrupt && f.query==BrowseAction::List) text=L"Field changed. Scan again.";
        else if(interrupt && f.query==BrowseAction::Filter) text=filterStateAnnouncement();
        else return; // Drop stale destination rows.
    }
    speechq::emitOwned(std::move(text),h,"ffx2-navigation",false,interrupt);
}
void track(const FieldRequest& f,const speechq::Header& h,const Entity& e,Mesh&& mesh,const std::vector<Point>& points) {
    if(!current(f) || f.context!=navAudioContextSerial() || GetTickCount64()-f.at>250) return;
    const auto& p=f.pose;const auto& b=browser.get();
    beginFieldCues({p.player,p.forward,f.epoch,f.context,p.floor,p.camera},h,e,std::move(mesh),points,b.walk!=0);
    if(!++serial) ++serial;
    tracking.publish({b.identity,points.empty()?FloorFacts{}:static_cast<const FloorFacts&>(f.floor),
        f.epoch,f.revision,f.visit,f.context,b.walk,serial});
}
void route(const FieldRequest& f,const speechq::Header& h,bool announce) {
    struct Refuse {unsigned request;~Refuse() {rejectWalk(request);}} refused{f.walk};
    auto& b=browser.get();auto& target=b.destination;
    const auto fail=[&](const std::wstring& message){if(announce) say(f,h,message);};
    if(!f.pose.camera) {fail(L"Camera direction unavailable.");return;}
    if(const auto local=ruins::switchLocal(b.identity);local && announce) {
        // 0x321648..0x321767 evaluates the talk candidate on Confirm only.
        // Use the inscribed radius, not the outer corners of the control.
        const auto& t=b.identity;
        const auto& p=f.view.player;
        const bool inRange=f.view.valid && std::isfinite(t.talkRange) && t.talkRange>0 &&
            distanceXZ(p,t.talkCenter)<t.talkRange &&
            (t.talkHeight<=0 || std::abs(p.y-t.talkCenter.y)<t.talkHeight);
        const auto facing=talkFacing(f.view,t);
#ifdef FFX_DEV_UTILITIES
        static unsigned remaining=16; // Preparation owner, explicit route requests only.
        if(remaining) {
            --remaining;
            recordLog("FFX-2 ruins switch local=%u floor=%d view=%d player=%.2f,%.2f,%.2f center=%.2f,%.2f,%.2f "
                "range=%.2f height=%.2f yaw=%.3f angle=%.3f inside=%d facing=%u",local,f.pose.floor,
                int(f.view.valid),p.x,p.y,p.z,t.talkCenter.x,t.talkCenter.y,t.talkCenter.z,
                t.talkRange,t.talkHeight,f.view.facing,t.talkAngle,int(inRange),static_cast<unsigned>(facing));
        }
#endif
        if(inRange && facing==Facing::Toward) {fail(target.name+L". Press Confirm.");return;}
        if(inRange && facing==Facing::Away) {
            const auto bearing=destinationDirection(p,t.talkCenter,false);
            if(bearing!=L"here") {fail(target.name+L" is nearby. Turn "+bearing+L" to interact.");return;}
        }
    }
    auto mesh=decodeFloor(f.floor,f.pose.floor,f.pose.player);
    if(mesh.triangles.empty()) {fail(L"Collision data unavailable.");return;}
    const auto& guide=f.targets.rows[0];
    if(guide.kind==RuinsGuide && guide.chunk==b.identity.chunk &&
       (b.identity.kind==RuinsGuide || b.identity.local==ruins::stops[guide.entry].local))
        ruins::restrictToWalkingFloor(mesh);
    auto& zone=target.zone;
    if(zone.talk) {
        for(const auto& other:b.entities) if(other.worker!=target.worker && other.zone.talk &&
           distanceXZ(zone.center,other.zone.center)<=zone.range+other.zone.range)
            zone.competing.push_back(static_cast<const InteractionShape&>(other.zone));
        const auto player=f.view.valid && b.identity.kind==1?f.view.player:f.pose.player;
        if(inInteractionZone(zone,player)) {
            const auto bearing=destinationDirection(player,zone.center,false);
            const auto facing=talkFacing(f.view,b.identity);
            if(facing==Facing::Away && bearing!=L"here")
                fail(target.name+L" is nearby. Turn "+bearing+L" to interact.");
            else fail(target.name+L" is nearby, "+bearing+
                (facing==Facing::Toward?L". Facing "+target.name+L".":L". Facing unavailable."));
            return;
        }
    }
    const auto points=interactionRoute(mesh,f.pose.player,zone);
    if(points.size()<2) {
        auto text=L"No connected collision route to "+target.name+L".";
        if(zone.valid) if(const auto floor=separateFloor(mesh,f.pose.player,zone,b.entities);floor.found) {
            text+=L" It is on "+(floor.level.empty()?std::wstring(L"a separate"):L"a "+floor.level)+L" floor";
            text+=floor.exit.empty()?L", reached from another area.":L", reached through "+floor.exit+L".";
        }
        fail(text);return;
    }
    // A rim is a manual action, with no native crossing to steer through.
    // Rectangles also need manual approaches. The walker's line-side test
    // cannot validate entry into a box or the facing of a hidden control.
    // The walker cannot climb, so a wall climb keeps spoken directions.
    const auto climbRoute=climbRouteText(mesh,points,fieldActionKey(f.targets),setting(Setting::PartialSteps)!=0);
    const unsigned walk=b.identity.kind==RuinsGuide || zone.shape==3 || !climbRoute.empty()?0:f.walk;
    if(walk) {
        if(!current(f) || !offerWalk(f.walk,f.epoch,f.at,f.pose,b.identity,f.floor,points,zone)) {
            fail(L"Auto walk unavailable. Request the route again.");return;
        }
        refused.request=0;
    }
    b.walk=walk;
    // At a manual rim the cue owner already speaks the action and arrival.
    const bool atRim=b.identity.kind==RuinsGuide && inInteractionZone(zone,f.pose.player);
    if(announce && atRim && (!current(f) || f.context!=navAudioContextSerial() || GetTickCount64()-f.at>250)) {
        fail(L"Route expired. Request the route again.");return;
    }
    if(announce && !atRim) {
        std::wstring text=target.name+L". "+(climbRoute.empty()?routeDirectionsText(points,UnitsPerStep,setting(Setting::PartialSteps)!=0):climbRoute);
        if(b.walk) text=setting(Setting::AutoWalkPath)?L"Auto walk. "+text:L"Auto walk to "+target.name;
        else if(const auto climb=climbRoute.empty()?climbHint(target,f.pose.player,points):std::wstring{};!climb.empty()) text+=L". "+climb;
        say(f,h,std::move(text));
    }
    track(f,h,target,std::move(mesh),points);
}
void browseField(const FieldRequest& f,const speechq::Header& h,bool& filterReplyPending) {
    browser.prepare();auto& b=browser.get();
    const bool returning=f.resume && b.walk==f.resume && b.room==f.pose.room;
    if(!returning && (b.epoch!=f.epoch || b.room!=f.pose.room || b.visit!=f.visit)) {
        const auto category=b.category;b={};b.category=category;
    }
    b.epoch=f.epoch;b.room=f.pose.room;b.visit=f.visit;
    const bool sameRevision=!returning && b.revision==f.revision;
    const int worker=reidentifiedWorker(f.targets,b.identity,sameRevision);
#ifdef FFX_DEV_UTILITIES
    static unsigned remaining=16;
    if(remaining && f.query==BrowseAction::List && f.pose.room==179 && b.identity.kind==RuinsGuide &&
       (b.identity.entry==ruins::Base6 || b.identity.entry==ruins::RaceClimb ||
        (b.identity.entry>=ruins::LowerLedge && b.identity.entry<=ruins::Recovery3))) {
        --remaining;
        recordLog("FFX-2 ruins landing previous=%u floor=%d player=%.2f,%.2f,%.2f guide=%u",
            b.identity.entry,f.pose.floor,f.pose.player.x,f.pose.player.y,f.pose.player.z,
            f.targets.count && f.targets.rows[0].kind==RuinsGuide?f.targets.rows[0].entry:0u);
    }
#endif
    b.finishBase=worker==0 && b.identity.kind==RuinsGuide && b.identity.actor==f.pose.actor &&
        b.identity.chunk==f.targets.rows[0].chunk &&
        (b.finishBase || fieldApproachReached(b.destination));
    b.refresh([&]{return fieldEntities(f.pose,f.targets,b.finishBase);},
        [](const Entity& e){return std::make_pair(e.worker,e.id);},
        sameRevision && b.identity.kind && f.query!=BrowseAction::List);
    b.revision=f.revision;
    const bool filter=f.query==BrowseAction::Filter;
    if(filter) {
        toggleFilter();
        filterReplyPending=true;
    }
    const bool hide=setting(Setting::HideUnreachable)!=0;
    const auto visible=[&](const Entity& e){return b.visible(e,hide,false);};
    bool reachabilityAvailable=false;
    if(hide) {
        const auto mesh=decodeFloor(f.floor,f.pose.floor,f.pose.player);
        reachabilityAvailable=!mesh.triangles.empty();
        if(reachabilityAvailable) for(auto& row:b.entities) {
            // Manual crossings and guide steps can require a jump off this floor.
            if(row.category!=L"Event" && !interactionRow(row))
                row.unreachable=destinationUnreachable(mesh,f.pose.player,row);
        }
    }
    if(filter) {
        say(f,h,filterAnnouncement(b.rows(visible).size(),false,reachabilityAvailable));
        filterReplyPending=false;
    }
    const auto matches=[&](const Entity& e){return e.worker==worker;};
    const auto forward=f.pose.forward;
    CameraScope camera(forward,{forward.z,0,-forward.x},f.pose.camera);
    const auto remember=[&](const Entity& e){
        const auto end=f.targets.rows.begin()+f.targets.count;
        const auto target=std::find_if(f.targets.rows.begin(),end,[&](const Target& t){return static_cast<int>(t.worker)==e.worker;});
        b.identity=*target; // fieldEntities emits only captured workers.
        b.identity.bridgePilot=f.pose.room==182 && target->kind==1 && e.name==L"Brother";
        b.destination=e;
    };
    if(f.resume) {
        const auto& old=b.destination;
        ResumeRequest request;
        request.id=old.id;request.pushControl=old.pushControl;request.position=old.position;request.worker=worker;
        const auto& name=label(old);
        if(name.size()<request.name.size()) std::copy(name.begin(),name.end(),request.name.begin());
        const auto row=resumeRow(b.entities,request,label);
        if(!returning || row<0 || !matches(b.entities[row]) || !visible(b.entities[row])) {
            say(f,h,L"Auto walk not resumed: "+label(old)+L" not found",false);
            b.identity={};b.walk=0;rejectWalk(f.walk);return;
        }
    }
    const bool selected=b.browse(f.query,visible,matches,
        [&](std::wstring heading){say(f,h,std::move(heading));},
        [&](const Entity& e,unsigned count,bool interrupt,bool indexed){
            const auto previous=b.identity;
            remember(e);
            say(f,h,ruins::crossed(previous,b.identity,f.targets.rows[0])+
                b.rowLine(e,f.pose.player,count,indexed,[]{return true;},L"",L""),interrupt && !filter);
            if(f.query==BrowseAction::Distance) return;
            b.walk=0;
            if(setting(Setting::Beacon)) route(f,h,false);
            else track(f,h,e,{},{});
        },
        [&](const Entity* e,unsigned count){
            if(e) {remember(*e);route(f,h,!f.refresh);}
            else if(!f.refresh) say(f,h,count?L"Select a destination first.":NoEntitySelected);
        });
    if(!selected) {b.identity={};b.walk=0;rejectWalk(f.walk);}
}
}
void prepareFieldRequest(const FieldRequest& f,const speechq::Header& h) {
    if(h.generation!=f.epoch || !current(f)) {
        x2nav::rejectWalk(f.walk);
        say(f,h,{}); // Explicit same-generation requests can get a stale-field reply.
        return;
    }
    if(f.query==BrowseAction::Position) {
        wchar_t text[160];
        swprintf_s(text,L"Position X %.1f, Y %.1f, Z %.1f. Field heading %.0f degrees.",
            f.pose.player.x,f.pose.player.y,f.pose.player.z,
            std::fmod(f.pose.yaw*180/3.141592653589793+360.0,360.0));
        say(f,h,text);return;
    }
    bool filterReplyPending=false;
    try {
        ComputationScope scope(fieldRevisionCounter(),f.revision);
        browseField(f,h,filterReplyPending);
    } catch(const ComputationCancelled&) {
        rejectWalk(f.walk);
        if(filterReplyPending || f.query!=BrowseAction::Filter) say(f,h,{});
    }
}
bool readFieldTrack(FieldTrack& t) {return tracking.tryRead(t) && t.serial;}
void captureFieldMotion(const FieldTrack& t,const Pose& p,const Target& live,bool confirmed) {
    FieldMotion m;
    m.sample={p.player,p.forward,t.epoch,navAudioContextSerial(),p.floor,p.camera};
    m.position=live.position;m.center=live.talkCenter;m.at=GetTickCount64();
    m.revision=t.revision;m.serial=t.serial;m.confirmed=confirmed;
    if(!speechq::captureDomain(speechq::Ffx2NavigationDomain,m,t.epoch)) pauseNavRouteAudio();
}
void prepareFieldMotion(const FieldMotion& m,const speechq::Header& h) {
    if(m.serial!=serial || m.revision!=x2nav::fieldRevision() || GetTickCount64()-m.at>250) return;
    FieldTrack t;
    if(!readFieldTrack(t) || m.sample.context!=navAudioContextSerial() || t.epoch!=generation()) return;
    const bool recovered=t.context!=m.sample.context;
    if(recovered && (!t.walk || (!m.confirmed && t.walk!=x2nav::currentWalk()))) return;
    followFieldCues(m.sample,h,m.position,m.center,t.walk!=0,m.confirmed);
    // A moving actor can travel more than two steps across many valid samples.
    // Bound each displacement from the last worker-accepted pose.
    const bool moved=t.target.kind==1 && (distanceXZ(t.target.position,m.position)>.1 ||
        distanceXZ(t.target.talkCenter,m.center)>.1);
    if(moved) {t.target.position=m.position;t.target.talkCenter=m.center;}
    if(moved || recovered) {t.context=m.sample.context;tracking.publish(t);}
}
void interruptFieldWalk(unsigned request,unsigned room,Point player) {
    interrupted=request;resume.arm(GetTickCount64(),room,player,false);
}
void forgetFieldWalk() {resume.phase=x2nav::ResumeNone;}
bool awaitingFieldWalk() {return resume.phase!=x2nav::ResumeNone;}
unsigned resumeFieldWalk(x2nav::BattleState state,const x2nav::Pose* pose) {
    if(!awaitingFieldWalk()) return 0;
    if(!setting(Setting::AutoWalk) || state==x2nav::BattleState::Unknown) {forgetFieldWalk();return 0;}
    const auto decision=resume.advance(resume.phase,GetTickCount64(),state==x2nav::BattleState::Battle,generation(),
        [&]{return pose && pose->camera;},[&]{return resume.sameField(pose->room,pose->player);});
    return decision==x2nav::ResumeDecision::Request?interrupted:0;
}
}
#endif
