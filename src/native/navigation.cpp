#include "navigation.hpp"
#include "floor_panels.hpp"
#include "navigation_order.hpp"
#include "nav_resume.hpp"
#include "airship_map.hpp"
#include "navigation_scene.hpp"
#include "navigation_targets.hpp"
#include "navigation_observations.hpp"
#include "navigation_intents.hpp"
#include "navigation_cancel.hpp"
#include "intent_cancel_text.hpp"
#include "route_text_cap.hpp"
#include "camera_direction.hpp"
#include "process_storage.hpp"
#include "reachability.hpp"
#include "reachability_shared.hpp"
#include "nav_format.hpp"
#include "nav_audio.hpp"
#include "bevelle_rail.hpp"
#include "auto_walk.hpp"
#include "sphere_grid.hpp"
#include "settings.hpp"
#include "pedestal.hpp"
#include "butterfly_navigation.hpp"
#include "swimming_navigation.hpp"
#include "map_transition.hpp"
#include "wall_cues.hpp"
#include "pedestal_rvas.hpp"
#include "controller.hpp"
#include "field_controls.hpp"
#include "movement_slide.hpp"
#include "text_plan.hpp"
#include "puzzle_guide_owned.hpp"
#include "puzzle_guide_targets.hpp"
#include "utilities.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <deque>
#include <map>
#include <optional>
namespace ffx {
namespace nav {
void stageFieldPassages(const Scene& copiedScene,const Mesh& mesh,std::vector<Entity>& entities) {
    if(nativeGameThread() || copiedScene.epoch!=generation() || copiedScene.count>SceneWorkers || copiedScene.partCount>SceneParts ||
        !copiedScene.allowed || !copiedScene.control || !copiedScene.controlled || (mesh.triangles.empty() && !mesh.openPlane)) return;
    struct Context {const Scene& scene;const Mesh& mesh;std::vector<Entity>& entities;unsigned part;};
    for(unsigned part=0;part<copiedScene.partCount;++part) {
        Context context{copiedScene,mesh,entities,part};
        visitReadyAtelScript(copiedScene.parts[part].span,[](const AtelScript& script,void* opaque) {
            auto& c=*static_cast<Context*>(opaque);if(!navigationCatalog(script)) return;
            auto& rows=c.entities;
            const bool feather=script.name=="nagi0000";
            const bool statue=script.name=="kino0000";
            unsigned destinationLocal,viaLocal;
            if(feather) {destinationLocal=101;viaLocal=26;}
            else if(statue) {destinationLocal=46;viaLocal=44;}
            else if(script.name=="hiku0000") {destinationLocal=25;viaLocal=29;}
            else if(script.name=="hiku2000") {destinationLocal=13;viaLocal=17;}
            else return;
            const auto findRow=[&](unsigned local,const wchar_t* category) {
                return std::find_if(rows.begin(),rows.end(),[&](const Entity& e) {
                    if(e.worker<0 || static_cast<unsigned>(e.worker)>=c.scene.count || e.inactive || !e.zone.valid || e.category!=category) return false;
                    const auto& w=c.scene.workers[e.worker];
                    return w.valid && w.global==static_cast<unsigned>(e.worker) && w.part==c.part && w.local==local;
                });
            };
            const auto destination=findRow(destinationLocal,statue?L"Object":L"Exit");
            const auto via=findRow(viaLocal,statue?L"Event":feather?L"Object":L"Exit");
            if(destination==rows.end() || via==rows.end() || (feather && !via->zone.talk)) return;
            // Keep the direct target whenever it is reachable. Otherwise
            // route every consumer to the actual, reachable boarding action.
            if(!navigationRouteOwned(c.mesh,c.scene.player,*destination,rows).empty() ||
                navigationRouteOwned(c.mesh,c.scene.player,*via,rows).empty()) return;
            if(statue || feather) {
                Entity staged=*via;
                staged.name=destination->name;
                staged.category=destination->category;
                staged.id=destination->id;
                staged.viaForWorker=destination->worker;
                staged.onwardInstruction=statue?L"Press Confirm at the lift to ride up. Then request the route again.":
                    L"Press Confirm at the chocobo feather to jump. Then request the route again.";
                *destination=std::move(staged);
            } else {
                via->name=L"Elevator up toward the deck. Confirm to ride, then select the deck exit again";
                rows.erase(destination);
            }
        },&context);
    }
}
}
namespace {
constexpr double UnitsPerStep=11.13;
// Destination readouts use compass words, or a camera clock position with height
// when Clock directions is on. Route legs always keep compass words. After a
// distance the clock reads "at 2 o'clock" so the hour is not heard as a number.
std::wstring destinationDirection(Point from,Point to,unsigned language,bool withDistance=true) {
    const Point delta{to.x-from.x,to.y-from.y,to.z-from.z};
    if(!setting(Setting::ClockDirections)) return direction({delta.x,0,delta.z});
    Point forward,right;const bool valid=cameraBasis(forward,right);
    return destinationClockText(delta,forward,valid,language,withDistance);
}
const wchar_t* categories[]={L"All",L"Exit",L"Event",L"Save Sphere",L"Treasure Chest",L"Shop",L"NPC",L"Object"};
struct EntityKey {
    bool valid=false,workerKind=false;int index=-1;unsigned id=0,pushControl=0;
    bool operator==(const EntityKey& b) const {return valid==b.valid && (!valid || (workerKind==b.workerKind && index==b.index && id==b.id && pushControl==b.pushControl));}
    bool operator<(const EntityKey& b) const {return std::tie(valid,workerKind,index,id,pushControl)<std::tie(b.valid,b.workerKind,b.index,b.id,b.pushControl);}
};
EntityKey key(const Entity& e) {
    // Cid's dedicated model identifies one live actor in the scene. Retain
    // selection when native story staging transfers him to another worker or
    // actor slot; route/intention ownership still revalidates the fresh worker.
    if(e.actor>=0 && e.id==0x2101 && e.category==L"NPC") return {true,false,-1,e.id,0};
    // Keep the selected destination as its boarding region gives way to the
    // far-bank control. The steering intent still validates the physical worker.
    const int worker=e.viaForWorker>=0?e.viaForWorker:e.worker;
    return {true,worker>=0,worker>=0?worker:e.actor,e.id,e.pushControl};
}
struct Pending {speechq::Header header;nav::QueryObservation query;std::optional<QueuedPuzzleTarget> direct;};
struct Owned {
    speechq::Header header{};
    nav::Scene observation;Mesh mesh;std::vector<Entity> entities;std::deque<Pending> pending;
    std::map<int,std::wstring> areas;nav::AreaNameDemand names;
    nav::ListStability list;EntityKey selection;unsigned epoch=0,revision=0,requested=0,category=0,selected=0;int step=1;bool ready=false,haveMesh=false;
    nav::NativeGeometryContext meshContext;
    std::array<bool,nav::SceneActors> moving{};
    int activeHuntStarter=-1;
};
ProcessStorage<Owned> storage;
std::atomic<bool> interested{false};
bool blocked=false,refusedWalkStep=false,walkMoved=false;
unsigned walkInput=0;
std::atomic<unsigned> canceledWalkInput{~0u};
Owned& owned() {return storage.get();}
bool visible(const Entity& e) {
    const auto& s=owned();
    if(s.category && e.category!=categories[s.category]) return false;
    if((!e.unreachable && !e.progressionBlocked) || !setting(Setting::HideUnreachable)) return true;
    return !nav::hiddenAsUnreachable(e,true,!e.progressionBlocked && ownedGuideStepTarget(s.observation,e));
}
std::vector<const Entity*> filtered() {
    std::vector<const Entity*> rows;for(const auto& e:owned().entities) if(visible(e)) rows.push_back(&e);
    return rows;
}
std::wstring label(const Entity& e) {return e.name.empty()?e.category:e.name;}
std::wstring decimal(double value) {wchar_t text[40]{};swprintf_s(text,L"%.1f",value);return text;}
void emit(const Pending& event,std::wstring text,const char* producer,bool interrupt=true) {speechq::emitOwned(std::move(text),event.header,producer,false,interrupt);}
// Runs on the game thread (updateAutoWalk from native input): no lock, no allocation.
nav::ResumeMailbox resumeTarget;
bool resumeAutoWalk(const NativeRouteTarget& target) {
    resumeTarget.publish(target);
    interested.store(true,std::memory_order_release);
    return nav::submitNavigationQuery(nav::Query::Resume);
}
void lockSelected() {
    auto& s=owned();const auto rows=filtered();s.selection=s.selected<rows.size()?key(*rows[s.selected]):EntityKey{};interested.store(true,std::memory_order_release);
}
// A selected guide sphere step routes the pedestal to the socket face it
// names, using the sphere recess zone, instead of to a push position. A
// selected reset tile step lets auto walk reach the tile.
void guideTargets(const nav::Scene& observation,std::vector<Entity>& found) {
    for(auto& e:found) {
        if(e.inactive && ownedGuideTargetsTile(observation,e)) {
            // Djose's inactive reset tile row (worker 67) has no valid entry
            // region. Stepping on the tile works, so aim at a small circle
            // on the tile itself.
            if(!e.zone.valid) e.zone=guideTileZone(e);
            if(e.zone.valid) e.inactive=false;
            continue;
        }
        Point face;if(!e.pushControl || !ownedGuidePedestalFace(observation,e,face)) continue;
        const auto recess=std::find_if(found.begin(),found.end(),[&](const Entity& r) {return r.worker==e.worker && !r.pushControl && r.name==L"Pedestal sphere recess";});
        if(recess==found.end() || !recess->zone.valid) continue;
        if(face.x!=0 || face.z!=0) recess->zone.approach=face;
        // A Djose recess zone without the pedestal obstacle lets a walk to
        // the east socket touch the west push face and transfer control.
        // Keep the pedestal body out of the route.
        const auto obstacle=e.zone.obstacle;const double radius=e.zone.obstacleRadius;
        e.zone=recess->zone;e.inactive=recess->inactive;
        if(radius>0 && !(e.zone.obstacleRadius>0)) {e.zone.obstacle=obstacle;e.zone.obstacleRadius=radius;}
    }
}
std::wstring instruction(const Entity& target) {
    if(auto guided=ownedGuidePedestalStep(owned().observation,target);!guided.empty()) return guided;
    auto& s=owned();PedestalPlan plan;if(!nav::scenePedestalPlan(s.observation,target,plan)) return L"The current pedestal state is unavailable.";
    return ownedPedestalInstruction(s.observation,target,plan);
}
void announce(const Pending& event,bool interrupt=true,bool index=true) {
    auto& s=owned();const auto rows=filtered();if(rows.empty()) return;if(s.selected>=rows.size()) s.selected=0;
    const auto& target=*rows[s.selected];const auto player=s.observation.player;
    auto text=label(target)+(target.swimDepth?L". "+nav::sceneSwimmingInstruction(s.observation):(index?L", ":L": ")+decimal(distanceXZ(player,target.position)/UnitsPerStep)+L" steps "+destinationDirection(player,target.position,s.observation.languageIndex));
    if(target.inactive) text+=L", currently inactive";text+=nav::reachabilityNote(target,setting(Setting::HideUnreachable)!=0);if(target.pushControl) {const auto side=describePedestalSide(target.position,player);if(!side.empty()) text+=L". "+side;}
    // Totals wait until the room's destination set and reachability verdicts have settled.
    if(index && s.list.totals(setting(Setting::HideUnreachable)!=0,ownedReachabilityChecking()))
        text+=menuIndex(s.selected,static_cast<unsigned>(rows.size()));
    emit(event,std::move(text),"navigation-selection",interrupt);
}
void intent(const Pending& event,const Entity& target,nav::Intent kind) {
    const auto refusal=nav::intentRefusalText(owned().observation.controlled);
    if(refusal && kind!=nav::Intent::AssistFailed) {emit(event,refusal,"navigation-action-refused",false);return;}
    bool busy=false;
    if(!nav::submitNavigationIntent(owned().observation,target,kind,event.query.manual,event.query.intentRevision,&busy))
        emit(event,busy?L"Navigation busy. Press again.":L"Navigation action unavailable. Request the route again.",
            busy?"navigation-pressure":"navigation-action-refused",false);
}
void beacon(const Pending&) {
    auto& s=owned();if(!setting(Setting::Beacon) || navRouteKnown() || !s.selection.valid || !s.observation.allowed) return;
    const auto rows=filtered();if(s.selected>=rows.size()) return;const auto& target=*rows[s.selected];if(target.inactive) return;
    const auto points=navigationRouteOwned(s.mesh,s.observation.player,target,s.entities);if(!points.empty()) routeNavAudio(points,target);
}
void pathfind(const Pending& event,bool assist=false) {
    auto& s=owned();const auto rows=filtered();const Entity* selected=nullptr;
    if(assist) {for(const auto& e:s.entities) if(s.observation.pedestal.armed && e.worker==s.observation.pedestal.worker && e.id==s.observation.pedestal.id && e.pushControl==s.observation.pedestal.control && e.pushLocal==s.observation.pedestal.local) {selected=&e;break;}}
    else if(s.selected<rows.size()) selected=rows[s.selected];
    if(!selected) {if(!assist) emit(event,L"No entity selected","navigation-path");return;}
    const auto target=*selected;const auto player=s.observation.player;
    if(s.mesh.panels.required && !panelFactsUsable(s.mesh.panels,GetTickCount64())) {resetNavAudio();emit(event,noSafePanelRoute,"navigation-action-refused");return;}
    if(!s.mesh.events.ready) {resetNavAudio();emit(event,L"Navigation data is unavailable. Waiting for the field to become ready.","navigation-data-unavailable");return;}
    if(!assist) {
        const auto& o=s.observation;
        if(const auto refusal=nav::routeStartRefusal(setting(Setting::AutoWalk)!=0,o.allowed,o.control,o.controlled,o.message,o.visibleMessage)) {
            recordLog("auto walk refused before route: window=%d message=%d visible-message=%d allowed=%d control=%d controlled=%d battle=%d age-ms=%llu",o.window,o.message?1:0,o.visibleMessage?1:0,o.allowed?1:0,o.control?1:0,o.controlled?1:0,o.battle?1:0,GetTickCount64()-o.capturedAt);
            emit(event,refusal,"navigation-action-refused");return;
        }
    }
    if(!assist) lockSelected();if(target.hazardous) {emit(event,label(target)+L": avoid this butterfly","navigation-path");return;}
    const bool movingWalk=!assist && target.category==L"NPC" && !target.inactive && setting(Setting::AutoWalk) && target.actor>=0 &&
        static_cast<unsigned>(target.actor)<s.moving.size() && s.moving[target.actor];
    const bool inactiveWalk=!assist && target.inactive && setting(Setting::AutoWalk);
    if(target.swimDepth) {
        const auto points=navigationRouteOwned(s.mesh,player,target,s.entities);auto text=nav::sceneSwimmingInstruction(s.observation);
        if(!points.empty()) {routeNavAudio(points,target);const auto directions=routeDirectionsText(points,UnitsPerStep,setting(Setting::PartialSteps)!=0);if(!directions.empty()) text+=L". "+directions;}
        else {resetNavAudio();if(target.swimReady) text+=L". No connected underwater route is available";}
        emit(event,std::move(text),"navigation-path");if(setting(Setting::AutoWalk) && !points.empty()) intent(event,target,nav::Intent::Start);return;
    }
    if(target.pushControl && !target.zone.valid) {if(!assist) emit(event,label(target)+L": pedestal collision data unavailable","navigation-path");else intent(event,target,nav::Intent::AssistFailed);return;}
    if(target.zone.valid && !target.zone.crossing && navigationTargetReached(target,player)) {
        if(assist) return;
        if(target.butterfly) {emit(event,label(target)+(target.butterflyStart?L": within start range":L": within catching range"),"navigation-facing");return;}
        if(setting(Setting::AutoWalk) && !inactiveWalk) intent(event,target,target.pushControl?nav::Intent::ArmAndFace:nav::Intent::Face);
        if(target.pushControl) {const auto guided=ownedGuidePedestalStep(s.observation,target);
            emit(event,label(target)+(guided.empty()?(target.pushControl==3?L": route destination reached. ":L": at the push position. ")+instruction(target):L": "+guided),"navigation-facing");return;}
        const auto facing=direction({target.zone.center.x-player.x,0,target.zone.center.z-player.z});
        if(target.onwardInstruction) {
            std::wstring text;
            if(facing!=L"here" && facing!=L"unknown") text=L"Face "+destinationDirection(player,target.zone.center,s.observation.languageIndex,false)+L". ";
            text+=target.onwardInstruction;emit(event,std::move(text),"navigation-facing");return;
        }
        if(facing==L"here" || facing==L"unknown") emit(event,label(target)+L": within interaction range. Facing direction is unavailable at this position","navigation-facing");
        else emit(event,label(target)+L": within interaction range. "+(target.inactive?L"Currently inactive. ":L"")+
            L"Face "+destinationDirection(player,target.zone.center,s.observation.languageIndex,false),"navigation-facing");return;
    }
    if(s.mesh.triangles.empty() && !s.mesh.openPlane) {
        resetNavAudio();emit(event,label(target)+L": collision data unavailable. Direct distance "+routeSegmentText(distanceXZ(player,target.position)/UnitsPerStep,
            destinationDirection(player,target.position,s.observation.languageIndex),setting(Setting::PartialSteps)!=0),"navigation-path");
        if(assist) intent(event,target,nav::Intent::AssistFailed);return;
    }
    const int start=findTriangle(s.mesh,player),end=target.zone.valid?start:findTriangle(s.mesh,target.position);
    if(start<0 || end<0) {resetNavAudio();emit(event,label(target)+(start<0?L": player is outside the mapped floor":L": destination is outside the mapped floor"),"navigation-path");if(assist) intent(event,target,nav::Intent::AssistFailed);return;}
    auto points=navigationRouteOwned(s.mesh,player,target,s.entities);
    if(movingWalk) {
        emit(event,nav::movingRouteText(routeDirectionsText(points,UnitsPerStep,setting(Setting::PartialSteps)!=0)),"navigation-action-refused");return;
    }
    if(inactiveWalk) {
        recordLog("auto walk refused: destination inactive worker=%d id=%u",target.worker,target.id);
        emit(event,nav::inactiveRouteText(label(target),routeDirectionsText(points,UnitsPerStep,setting(Setting::PartialSteps)!=0)),"navigation-action-refused");return;
    }
    if(points.empty() && s.mesh.panels.required) {resetNavAudio();emit(event,noSafePanelRoute,"navigation-action-refused");return;}
    if(points.empty()) {resetNavAudio();emit(event,label(target)+(target.zone.valid?L": no reachable interaction zone on the connected floor":L": no connected collision route"),"navigation-path");if(assist) intent(event,target,nav::Intent::AssistFailed);return;}
    // A panel route already ends at a checked stop; an extension could cross an active panel.
    if(!assist && setting(Setting::AutoWalk) && !s.mesh.panels.required) extendInteractionApproach(s.mesh,target,points);
    routeNavAudio(points,target);
    // Butterfly routes guide manual movement. Their touch zones can move
    // between the route observation and a native movement request.
    const bool walk=setting(Setting::AutoWalk) && !target.butterfly;
    if(!assist && (!walk || setting(Setting::AutoWalkPath) || target.onwardInstruction)) {auto directions=routeDirectionsText(points,UnitsPerStep,setting(Setting::PartialSteps)!=0);
        if(walk) directions=nav::capRouteText(directions);
        auto text=target.onwardInstruction?(directions.empty()?std::wstring(target.onwardInstruction):directions+L". "+target.onwardInstruction):
            target.viaForWorker>=0?(directions.empty()?target.name:directions+L". "+target.name):directions.empty()?std::wstring(L"Inside the trigger zone"):directions;
        if(target.butterfly && setting(Setting::AutoWalk)) text+=L". Follow the butterfly route manually";
        emit(event,std::move(text),"navigation-path");}
    if(walk) intent(event,target,assist?nav::Intent::AssistStart:target.pushControl?nav::Intent::ArmAndStart:nav::Intent::Start);
}
void execute(const Pending& event) {
    auto& s=owned();const auto query=event.query.query;
    // Log the exact unresolved Baaj state only for explicit list/distance/path
    // commands. Background pose/resource refreshes never produce this dump.
    // All data is already owned; no getter or native pointer is used here.
    if(s.observation.room==196 && (query==nav::Query::Scan || query==nav::Query::Next || query==nav::Query::Previous ||
        query==nav::Query::Distance || query==nav::Query::Path || query==nav::Query::Filter)) {
        const auto& observation=s.observation;
        recordLog("Baaj state query=%u epoch=%u copied-bank=%u copied-flags=%d native-ready=%u native-flags=%d activated-count=%d",
            event.query.serial,observation.epoch,observation.saved.valid,observation.saved.valid?static_cast<int>(observation.saved.bytes[0xa70]):-1,
            observation.baajFactsReady,observation.baajTreasureFlags,observation.baajActivatedCount);
        for(const auto& entity:s.entities) if(entity.worker>=0 && static_cast<unsigned>(entity.worker)<observation.count) {
            const auto& fact=observation.workers[entity.worker];if(fact.type!=6 || fact.local<30 || fact.local>35) continue;
            recordLog("Baaj seal local=%u global=%u captured-channels=%u inactive=%u zone-valid=%u x=%.3f y=%.3f z=%.3f",
                fact.local,fact.global,fact.interactions.channels,entity.inactive,entity.zone.valid,entity.position.x,entity.position.y,entity.position.z);
        }
    }
    switch(query) {
    case nav::Query::Scan: {
        s.selection={};s.selected=0;clearNavRoute();nav::orderEntities(s.entities,{},key,false);
        if(nav::reachabilityRefreshAllowed(s.observation.allowed,s.observation.control,s.observation.message)) requestOwnedReachability(s.observation,s.entities,true);
        const auto rows=filtered();
        emit(event,std::to_wstring(rows.size())+L" "+categories[s.category]+(s.category?L"s":L""),"navigation-scan");
        if(!rows.empty()) {announce(event,false);lockSelected();beacon(event);}break;
    }
    case nav::Query::Next:case nav::Query::Previous: {
        const int delta=event.query.query==nav::Query::Next?1:-1;clearNavRoute();
        if(event.query.shift) {s.category=(s.category+delta+_countof(categories))%_countof(categories);s.selected=0;const auto rows=filtered();emit(event,L"category: "+std::wstring(categories[s.category])+L", "+std::to_wstring(rows.size()),"navigation-category");if(!rows.empty()) announce(event,false);}
        else {const auto rows=filtered();if(rows.empty()) break;s.step=delta;s.selected=(s.selected+delta+rows.size())%rows.size();announce(event);}
        lockSelected();beacon(event);break;
    }
    case nav::Query::Distance:announce(event,true,false);break;
    case nav::Query::Path:pathfind(event);break;
    case nav::Query::Resume: {
        if(event.query.manual!=autoWalkInputRevision() || event.query.intentRevision!=nav::navigationIntentRevision()) break;
        nav::ResumeRequest request;
        if(!resumeTarget.take(request)) {emit(event,L"Auto walk not resumed","navigation-path",false);break;}
        const std::wstring name=request.name.data();
        const int found=nav::resumeRow(s.entities,request,label);
        const auto rows=filtered();unsigned row=0;
        while(found>=0 && row<rows.size() && rows[row]!=&s.entities[found]) ++row;
        if(found<0 || row==rows.size()) {emit(event,L"Auto walk not resumed: "+name+L" not found","navigation-path",false);break;}
        s.selected=row;lockSelected();pathfind(event);break;
    }
    case nav::Query::Filter:
        adjustSetting(Setting::HideUnreachable,1);requestOwnedReachability(s.observation,s.entities);
        // The row index counts visible rows only; find the selected destination again so "N of M"
        // and the locked selection follow it rather than whatever row now has its old number.
        if(s.selection.valid) {
            int row=nav::visibleRowOf(s.entities,s.selection,key,visible);
            if(row<0) row=nav::rowAfterLoss(s.entities,s.selection,key,visible,s.step);
            s.selected=row<0?0u:static_cast<unsigned>(row);
        }else if(s.selected>=filtered().size()) s.selected=0;
        emit(event,L"Hide unreachable destinations: "+settingValue(Setting::HideUnreachable)+(setting(Setting::HideUnreachable)?(ownedReachabilityChecking()?L". Checking reachability":L". Reachability unavailable; destinations remain listed"):L". "+std::to_wstring(filtered().size())+L" destinations"),"navigation-filter");
        if(!filtered().empty()) {announce(event,false);lockSelected();}break;
    case nav::Query::Beacon:beacon(event);break;
    case nav::Query::AssistRoute:pathfind(event,true);break;
    case nav::Query::AssistInstruction: {
        for(const auto& e:s.entities) if(e.worker==s.observation.pedestal.worker && e.pushControl==s.observation.pedestal.control && e.id==s.observation.pedestal.id) {emit(event,instruction(e),"pedestal-push-turn",false);break;}break;
    }
    case nav::Query::GuideStep:case nav::Query::GuideNext:case nav::Query::GuidePrevious:case nav::Query::GuideExpected:case nav::Query::GuidePath:case nav::Query::GuideCompleted:case nav::Query::GuideTileCompleted: {
        if(event.query.policyRevision!=ownedPuzzleGuideRevision()) break;
        const auto action=static_cast<OwnedGuideAction>(static_cast<unsigned>(event.query.query)-static_cast<unsigned>(nav::Query::GuideStep));
        // A guide row in the open mod menu is captured with ModalOpen, and the
        // queue drops non-menu speech while the menu is open. Answer as the
        // menu; game-driven completion refreshes keep the utility producer.
        const bool asked=event.query.query!=nav::Query::GuideCompleted && event.query.query!=nav::Query::GuideTileCompleted;
        const char* producer=asked && (event.header.context&speechq::ModalOpen)?"mod-menu":"utility-reply";
        try {const auto text=puzzleGuideOwned(action,s.observation,s.mesh,s.entities,event.header,event.query.manual,event.query.intentRevision,event.query.local,event.query.chunk,event.query.resourceSerial);if(!text.empty()) {consoleReplyReady(text.c_str(),text.size());emit(event,text,producer);}}
        catch(const std::exception& error) {const auto* reason=error.what();emit(event,L"Utility stopped: "+std::wstring(reason,reason+std::strlen(reason))+L".",producer);}
        break;
    }
    case nav::Query::GuideTarget: {
        if(!event.direct || event.query.policyRevision!=ownedPuzzleGuideRevision()) break;
        bool matching=false;for(unsigned part=0;part<s.observation.partCount;++part) if(s.observation.parts[part].span.chunk==event.direct->chunk && s.observation.parts[part].span.serial==event.direct->serial) {matching=true;break;}
        if(!matching) {emit(event,L"Command cancelled because the field script changed.","utility-reply");break;}
        const auto route=puzzleTargetPathOwned(s.observation,s.mesh,s.entities,event.direct->target,event.direct->finish,event.query.manual,event.query.intentRevision);
        const auto text=event.direct->prefix.empty()?route:event.direct->prefix+(route.empty()?L"":L" ")+route;
        if(!text.empty()) {consoleReplyReady(text.c_str(),text.size());emit(event,text,"utility-reply");}break;
    }
    default:break;
    }
}
void processPending() {
    auto& s=owned();if(!s.ready) return;
    if(s.observation.collisionSerial!=navCollisionSerial()) {nav::requestNavigationScene();nav::navigationWaitingForData(true);return;}
    nav::CameraScope camera(s.observation.forward,s.observation.right,s.observation.cameraValid);
    nav::ComputationScope computation(nav::navigationRevisionCounter(),s.revision);
    for(unsigned count=0;count<128 && !s.pending.empty();++count) {
        const auto event=s.pending.front();if(event.query.epoch!=generation() || event.query.revision!=nav::navigationObservationRevision()) {s.pending.pop_front();continue;}
        if(event.query.requested>s.requested) break;s.pending.pop_front();execute(event);
    }
    nav::navigationWaitingForData(!s.pending.empty());
}
void resetOwned(unsigned) {
    releaseOwnedGuideRefresh();
    if(!storage.ready()) return;auto& s=owned();s.entities.clear();s.pending.erase(std::remove_if(s.pending.begin(),s.pending.end(),[&](const Pending& event) {return event.query.epoch!=generation() || event.query.revision!=nav::navigationObservationRevision();}),s.pending.end());s.areas.clear();s.names={};s.selection={};s.list={};s.epoch=0;s.revision=0;s.ready=s.haveMesh=false;s.selected=0;s.mesh={};interested=false;retireOwnedReachability();
    s.activeHuntStarter=-1;
}
void receiveQuery(const speechq::Header& header,const nav::QueryObservation& query) {
    auto& s=owned();if(s.pending.size()>=128) {if(query.query==nav::Query::GuideTarget) {QueuedPuzzleTarget retired;takePuzzleGuideTarget(query.local,query.resourceSerial,retired);}speechq::emitOwned(L"Navigation busy. Press again.",header,"navigation-pressure",false,false);return;}
    Pending event{header,query,{}};
    if(query.query==nav::Query::GuideTarget) {event.direct.emplace();if(!takePuzzleGuideTarget(query.local,query.resourceSerial,*event.direct)) {speechq::emitOwned(L"Navigation action is unavailable or retired. Request the route again.",header,"utility-reply",false,false);return;}}
    s.pending.push_back(std::move(event));processPending();
}
unsigned actorModel(const nav::Scene& s,unsigned i) {uint16_t model=0;std::memcpy(&model,s.actors[i].bytes.data(),2);return model;}
Point actorPoint(const nav::Scene& s,unsigned i) {float p[3]{};std::memcpy(p,s.actors[i].bytes.data()+0xc,sizeof(p));return {p[0],p[1],p[2]};}
void observeMotion(const nav::Scene& before,const nav::Scene& now,std::array<bool,nav::SceneActors>& moving) {
    moving.fill(false);
    if(before.epoch!=now.epoch || before.revision!=now.revision || before.controller!=now.controller || before.primary!=now.primary ||
        before.observationSerial==now.observationSerial) return;
    for(unsigned i=0;i<std::min(before.count,now.count);++i) {
        const auto& a=before.workers[i];const auto& b=now.workers[i];
        if(!a.valid || !b.valid || a.actor<0 || a.actor!=b.actor || a.global!=b.global || a.local!=b.local || a.header!=b.header ||
            a.part>=before.partCount || b.part>=now.partCount || static_cast<unsigned>(a.actor)>=std::min(before.actorCount,now.actorCount)) continue;
        const auto& x=before.parts[a.part].span;const auto& y=now.parts[b.part].span;
        if(x.chunk!=y.chunk || x.serial!=y.serial) continue;
        moving[b.actor]=nav::destinationMoving(actorModel(before,a.actor),actorPoint(before,a.actor),before.capturedAt,
            actorModel(now,b.actor),actorPoint(now,b.actor),now.capturedAt);
    }
}
void receiveScene(const speechq::Header& header,const nav::SceneObservation& captured) {
    auto& s=owned();const auto& observation=captured.scene;
    if(observation.collisionSerial!=navCollisionSerial()) {nav::requestNavigationScene();return;}
    if((s.revision && s.revision!=observation.revision) || (s.epoch && s.epoch!=observation.epoch)) resetOwned(observation.epoch);
    observeMotion(s.observation,observation,s.moving);
    s.header=header;s.observation=observation;s.epoch=observation.epoch;s.revision=observation.revision;s.requested=captured.requested;s.ready=false;
    for(unsigned part=0;part<observation.partCount;++part) {
        const auto& fact=observation.parts[part];AtelIdentity identity;
        if(fact.bindingsExpected && !fact.identityReady && readyAtelIdentity(fact.span.chunk,identity) && identity.span.serial==fact.span.serial) {nav::requestNavigationScene();nav::navigationWaitingForData(true);return;}
    }
    nav::ComputationScope computation(nav::navigationRevisionCounter(),observation.revision);
    nav::CameraScope camera(observation.forward,observation.right,observation.cameraValid);const auto controls=copiedControlContext(observation.controls);
    for(unsigned i=0;i<observation.areaNameCount;++i) {const auto& name=observation.areaNames[i];const auto text=decodeOwnedBytes(name.bytes.data(),name.length,OwnedTextMode::Terminated,controls);s.areas[name.index]=text.empty()?std::wstring{}:text.front();}
    bool missing=false,overflow=false;auto names=s.names;names.epoch=s.epoch;names.revision=s.revision;
    std::vector<Entity> found;int activeHuntStarter=-1;
    const bool ready=nav::scanNavigationScene(observation,found,[&](int index) {
        if(index<0) return std::wstring{};const auto present=s.areas.find(index);if(present!=s.areas.end()) return present->second;
        missing=true;for(unsigned i=0;i<names.count;++i) if(names.indices[i]==index) return std::wstring{};
        if(names.count<names.indices.size()) names.indices[names.count++]=index;else overflow=true;return std::wstring{};
    },[&](int index) {return nav::scenePersonName(observation,index,controls);},&activeHuntStarter);
    if(!ready) {nav::navigationWaitingForData(true);return;}
    if(overflow) {for(const auto& event:s.pending) emit(event,L"Navigation names exceed the supported observation capacity. The command is unavailable.","navigation-data-unavailable",false);s.pending.clear();nav::navigationWaitingForData(false);return;}
    if(missing) {if(names.count!=s.names.count) {s.names=names;nav::requestNavigationAreaNames(names);}nav::navigationWaitingForData(true);return;}
    refreshOwnedPuzzleGuide(observation);guideTargets(observation,found);
    const auto& geometry=observation.geometry;
    const bool sameMesh=s.haveMesh && reach::sameGeometry(s.meshContext.geometry,geometry.geometry) && s.meshContext.swimming==geometry.swimming && s.meshContext.waterBake==geometry.waterBake && s.meshContext.waterCrossings==geometry.waterCrossings && nav::sameRouteEvents(s.meshContext.events,geometry.events) &&
        s.meshContext.collision.actorFlags==geometry.collision.actorFlags && s.meshContext.collision.actorIsControlled==geometry.collision.actorIsControlled &&
        s.meshContext.collision.remaps==geometry.collision.remaps && (!geometry.swimming || (s.meshContext.floor==geometry.floor && s.meshContext.player.y==geometry.player.y));
    if(!sameMesh) {s.mesh=nav::decodeNavigationSceneMesh(observation);s.haveMesh=true;}
    s.mesh.panels=readFloorPanels(observation);
    s.mesh.player=geometry.player;s.mesh.playerTriangle=geometry.floor;
    nav::stageFieldPassages(observation,s.mesh,found);nav::collapseInactiveDuplicates(found);
    if(activeHuntStarter!=s.activeHuntStarter && activeHuntStarter>=0 && s.selection.workerKind && s.selection.index==activeHuntStarter) s.selection={};
    s.activeHuntStarter=activeHuntStarter;
    nav::orderEntities(found,s.entities,key,s.selection.valid);
    const bool sameRows=found.size()==s.entities.size() && std::equal(found.begin(),found.end(),s.entities.begin(),
        [](const Entity& a,const Entity& b) {return key(a)==key(b);});
    const bool checkingAllowed=nav::reachabilityRefreshAllowed(observation.allowed,observation.control,observation.message);
    if(checkingAllowed) {
        s.list.observe(observation.epoch,sameRows);
        if(s.list.requestConfirmation()) nav::requestNavigationScene();
    }
    const bool sameFacts=reach::sameContext(s.meshContext,geometry);
    const bool samePausedRoom=!checkingAllowed && s.meshContext.roomState==geometry.roomState &&
        reach::sameGeometry(s.meshContext.geometry,geometry.geometry) && nav::sameRouteEvents(s.meshContext.events,geometry.events) &&
        s.meshContext.collision.remaps==geometry.collision.remaps;
    nav::keepVerdicts(found,s.entities,key,sameFacts || samePausedRoom);
    s.entities=std::move(found);s.selected=0;
    s.meshContext=geometry;
    if(checkingAllowed) requestOwnedReachability(observation,s.entities);
    else retireOwnedReachability();
    auto rows=filtered();bool kept=false;for(unsigned i=0;i<rows.size();++i) if(s.selection.valid && key(*rows[i])==s.selection) {s.selected=i;kept=true;break;}
    const bool lostSelection=s.selection.valid && !kept && nav::selectionLossSpoken(observation.allowed,observation.control);
    const bool absent=lostSelection && std::none_of(s.entities.begin(),s.entities.end(),[&](const Entity& e) {return key(e)==s.selection;});
    s.ready=true;
    const std::wstring pedestal=s.selected<rows.size() && rows[s.selected]->pushControl?instruction(*rows[s.selected]):std::wstring{};
    const bool hadRoute=navRouteKnown();updateOwnedNavAudio(observation,s.mesh,s.entities,header,pedestal,activeHuntStarter);
    if(lostSelection && !(hadRoute && absent && navRouteKnown())) {
        s.selection={};
        if(hadRoute && navRouteKnown()) loseNavRoute(L"destination unavailable");
        else if(!hadRoute) speechq::emitOwned(L"Target lost: destination unavailable",header,"navigation-target-lost",false,false);
    }
    if(observation.pedestal.armed && observation.control) for(const auto& e:s.entities) if(e.worker==observation.pedestal.worker && e.id==observation.pedestal.id && e.pushControl==observation.pedestal.control) {nav::submitNavigationIntent(observation,e,nav::Intent::UpdatePedestal,autoWalkInputRevision(),nav::navigationIntentRevision());break;}
    processPending();
}
void maintenance() {
    retirePuzzleGuideTargets();
    if(!storage.ready()) return;auto& s=owned();if(s.revision && s.revision!=nav::navigationObservationRevision()) {resetOwned(generation());return;}
    if(s.ready && applyOwnedReachability(s.observation,s.entities)) {
        const auto rows=filtered();s.selected=0;bool kept=false;for(unsigned i=0;i<rows.size();++i) if(s.selection.valid && key(*rows[i])==s.selection) {s.selected=i;kept=true;break;}
        if(s.selection.valid && !kept && !nav::selectionLossSpoken(s.observation.allowed,s.observation.control)) recordLog("navigation selection hidden while the game holds the field; kept until control returns");
        else if(s.selection.valid && !kept) {
            // Keep the list order so the verdict stays matched to its row, and move to the neighbour in the direction of travel.
            std::wstring name;for(const auto& e:s.entities) if(key(e)==s.selection) {name=label(e);break;}
            const int next=nav::rowAfterLoss(s.entities,s.selection,key,visible,s.step);s.selection={};
            if(navRouteKnown()) loseNavRoute(L"destination unreachable");
            else speechq::emitOwned(name.empty()?L"Target lost: destination unreachable":name+L" is unreachable",s.header,"navigation-target-lost",false,false);
            if(next>=0) {const Pending event{s.header,{},{}};s.selected=static_cast<unsigned>(next);announce(event,false);lockSelected();beacon(event);}
        }
    }
}
void enqueue(nav::Query query,bool shift=false,bool cancel=false) {
    if(cancel) {nav::invalidateNavigationIntents();cancelPedestal();clearNavRoute();stopAutoWalk();}
    nav::submitNavigationQuery(query,shift);
}
void pathKey(bool shift) {
    // Backslash again during a walk stops it rather than re-reading and restarting the route.
    if(!shift && toggleAutoWalkOff()) {
        // Momentum can still issue moves until the next physical input poll.
        nav::invalidateNavigationIntents();cancelPedestal();clearNavRoute();
        // Canceling an active push can retire a second movement mask.
        canceledWalkInput.store(autoWalkInputRevision(),std::memory_order_release);return;
    }
    if(inBattle()) output(L"Field navigation is unavailable in battle",true,"navigation-path");
    else if(!interested.load(std::memory_order_acquire) && !nav::navigationDataPending()) output(L"No entity selected",true,"navigation-path");
    else if(scene && setting(Setting::AutoWalk))
        output(nav::routeStartRefusal(true,false,false,false,false,false),true,"navigation-action-refused");
    else enqueue(nav::Query::Path,shift,true);
}
void gilKey(bool) {using Getter=unsigned(__cdecl*)();const auto value=reinterpret_cast<Getter>(address(0x384f40))();TextPlan plan;prepareTextPlan(plan,"current-gil");plan.headline=planConcat(plan,planInteger(plan,value),planLiteral(plan,L" Gil"));commitTextPlan(plan);}
void capture(Event&) {
    // The same free-search flag used by M owns movement on every entry route.
    // Field loops cannot use its cursor as a walking actor. Other mod sounds
    // (including explicit F8 previews) retain their independent event gates.
    const bool now=airshipNavigationUiActive();
    setFieldAudioAllowed(!now);
    if(now) return;
    captureNavCamera();
    nav::captureRequestedNavigationScene(true);captureWallCues();nav::dispatchNavigationIntents();
}
bool observationNeeded() {return interested.load(std::memory_order_acquire) || nav::navigationDataPending() || navRouteKnown() || ownedGuideRefreshDeferred();}
void actorEvent(Event&) {finishMapArrival();if(observationNeeded()) nav::requestNavigationScene();}
#include "movement_contact.inc"
void movementBefore(Event& e) {
    slide.player=0;
    e.before[3]=slide.contacts.hits;
    slide.contacts.hits=0;
    if(inBattle() || scene || airshipNavigationUiActive()) return;const auto player=playerActor();if(!player || !read<uint16_t>(player+2)) return;
    e.before[0]=player;e.values[0]=read<float>(player+0xc);e.values[1]=read<float>(player+0x10);e.values[2]=read<float>(player+0x14);e.values[3]=read<float>(player+0x4c);e.values[4]=read<float>(player+0x54);
    e.before[2]=read<unsigned>(player+0x194);e.before[1]=(e.before[2]&0x200)!=0;
    if(slideHook && player==read<uintptr_t>(address(0xf00740))) slide.player=player;
}
void movementAfter(Event& e) {
    slide.player=0;
    if(inBattle() || scene || airshipNavigationUiActive() || !e.before[0] || static_cast<uintptr_t>(e.before[0])!=playerActor()) return;
    const auto player=playerPosition();const double requested=std::hypot(e.values[3],e.values[4]),accepted=distanceXZ(player,{e.values[0],e.values[1],e.values[2]});
    const bool obstructed=e.before[1] && requested>.05 && accepted<std::min(.05,requested*.02);
    const bool walking=autoWalkActive();
    if(walkMoved && !walking) canceledWalkInput.store(walkInput,std::memory_order_release);
    walkMoved=walking;
    if(walking) walkInput=autoWalkInputRevision();
    const bool coasting=!walking && canceledWalkInput.load(std::memory_order_acquire)==autoWalkInputRevision();
    // The native push owns feedback. Read only the held bit here.
    const bool pedestal=pedestalMovementHeld();
    const bool manual=!walking && !coasting && !pedestal;
    if(!manual) {manualBlock.reset();pinnedHold.count=0;}
    const bool sustained=walking && obstructed && !pedestal && refusedWalkStep;
    refusedWalkStep=walking && obstructed && !pedestal;
    bool cue=manual && manualMovementBlocked(e,player,requested,obstructed);
    if(sustained && !blocked) {
        NavLeg leg;
        cue=!(navLeg(leg) && (leg.arrived || leg.pendingObservation) && inInteractionZone(leg.target.zone,player));
    }
    blocked=sustained;
    if(cue) output(L"Movement blocked",false,"navigation-blocked");
    if(observationNeeded()) nav::requestNavigationScene();captureWallCues();
}
void wallBefore(Event& e) {if(e.args[0]>64) return;using Getter=unsigned(__cdecl*)(unsigned);e.before[0]=reinterpret_cast<Getter>(address(0x43e960))(static_cast<unsigned>(e.args[0]));e.before[1]=1;}
void collisionChanged(Event&) {
    // Invalidate copied legs before another input poll can reuse their mask.
    // Only a fresh scene can publish a route for this new collision state.
    navCollisionRevision.fetch_add(1,std::memory_order_acq_rel);pauseNavRouteAudio();refreshNavCollision();
}
void wallAfter(Event& e) {if(!e.before[1] || inBattle()) return;using Getter=unsigned(__cdecl*)(unsigned);if(static_cast<unsigned>(e.before[0])!=reinterpret_cast<Getter>(address(0x43e960))(static_cast<unsigned>(e.args[0]))) collisionChanged(e);}
void panelScriptBefore(Event& e) {
    if(!nativeGameThread()) return;
    // The first Dome scene can be captured inside a call that began before
    // its chunk was known. Mark the scope even then, without reading a worker.
    e.before[0]=1;e.before[1]=floorPanelScriptActive.exchange(true);
    const auto chunk=floorPanelChunk.load(std::memory_order_acquire);
    if(!chunk) return;
    uintptr_t owner=0;uint16_t local=0;
    const bool known=copy(e.args[0]+4,&owner,sizeof(owner)) && owner &&
        (owner!=chunk || copy(e.args[0]+0x2e,&local,sizeof(local)));
    // Other callers, including the pedestal scripts, can change the same
    // pattern bindings.
    e.before[2]=chunk;e.before[3]=known;
}
void panelScriptAfter(Event& e) {
    if(!e.before[0]) return;
    // The native input gate stays closed through the entire nested call.
    // Compare the current state once before later movement can use it.
    if(e.before[2]) nav::panelScriptFinished(e.before[3]!=0);
    floorPanelScriptActive.store(e.before[1]!=0,std::memory_order_release);
}
void interactionBefore(Event& e) {e.before[0]=read<uint8_t>(e.args[0]+0xab);}
void interactionAfter(Event& e) {if(observationNeeded() && e.before[0]!=read<uint8_t>(e.args[0]+0xab)) {
    const auto chunk=floorPanelChunk.load(std::memory_order_acquire);
    if(chunk && ((e.before[0]^read<uint8_t>(e.args[0]+0xab))&0x20) && read<uintptr_t>(e.args[0]+4)==chunk)
        floorPanelRevision.fetch_add(1,std::memory_order_acq_rel);
    nav::requestNavigationScene();
}}
}
void navigationReachabilityChanged() {if(interested.load()) nav::requestNavigationScene();}
void refreshNavigation() {enqueue(nav::Query::Refresh);}
void refreshSelectedBeacon() {enqueue(nav::Query::Beacon);}
bool requestNavigationAssistRoute() {return nav::submitNavigationQuery(nav::Query::AssistRoute);}
void requestNavigationAssistInstruction() {enqueue(nav::Query::AssistInstruction);}
void resetNavigation() {resetMovementContact();blocked=refusedWalkStep=walkMoved=false;canceledWalkInput=~0u;if(floorPanelChunk.exchange(0)) floorPanelRevision.fetch_add(1);floorPanelScriptActive=false;floorPanelScriptDirty=false;nav::invalidateNavigationIntents();nav::resetNavigationObservations();resetReachability();cancelPedestal();suspendAutoWalk();resetNavigationScripts();resetNavAudio();interested=false;}
void prepareNavigationScriptRetirement();void prepareNavRetirement();
void installNavigation() {
    storage.prepare();startPuzzleGuideTargets();prepareNavigationScriptRetirement();prepareNavRetirement();installReachability();installAutoWalk();setAutoWalkResume(resumeAutoWalk);installPedestal();installBevelleRail();nav::startNavigationIntents();
    nav::startNavigationObservations(receiveQuery,receiveScene,resetOwned);speechq::registerDomainMaintenance(12,maintenance);onReachabilityPrepared(speechq::notifyPreparation);
    hotkey('U',[](bool shift) {enqueue(nav::Query::Filter,shift);});hotkey('G',gilKey);hotkey('M',[](bool) {announceCurrentMap();});
    hook(map_transition::EnableControl,nullptr,actorEvent);hook(0x225930,nullptr,capture);
    for(unsigned rva:{0x425010u,0x42b500u,0x426770u}) hook(rva,nullptr,actorEvent);
    hook(0x382730,nullptr,[](Event&) {setFieldAudioAllowed(!inBattle() && !airshipNavigationUiActive());resetBattle();if(interested.load()) nav::requestNavigationScene();});
    hook(0x471d10,nullptr,fieldMovementInput);
    hook(0x43e9e0,wallBefore,wallAfter);hook(0x43d3b0,movementBefore,movementAfter);hook(0x45bf70,interactionBefore,interactionAfter);hook(0x45c140,interactionBefore,interactionAfter);
    slideHook=nativeProfile==NativeProfile::Installed && extendedAddresses.count(slide_rva::Enter) &&
        hook(slide_rva::Enter,[](Event& e){slide.enter(e);},nullptr);
    recordLog("navigation wall contact: native-slide=%d",slideHook);
    hook(0x43ea00,nullptr,collisionChanged);hook(0x464180,panelScriptBefore,panelScriptAfter);
    hotkey(VK_OEM_3,[](bool shift) {enqueue(nav::Query::Scan,shift,true);});hotkey(VK_OEM_6,[](bool shift) {if(!inBattle()) enqueue(nav::Query::Next,shift,true);});hotkey(VK_OEM_4,[](bool shift) {if(!inBattle()) enqueue(nav::Query::Previous,shift,true);});
    hotkey('P',[](bool shift) {if(!inBattle()) enqueue(nav::Query::Distance,shift);});hotkey(VK_OEM_5,[](bool shift) {if(sphereGridOpen()) spherePathKey(shift);else pathKey(shift);});
}
#ifdef FFX_READER_TEST
bool navigationSelectedForTest(Entity& target) {if(nativeGameThread() || !owned().ready) return false;const auto rows=filtered();if(owned().selected>=rows.size()) return false;target=*rows[owned().selected];return true;}
unsigned navigationPendingForTest() {return static_cast<unsigned>(owned().pending.size());}
// Synthetic destinations on the captured field; execute and maintenance stay real.
bool navigationResumeForTest(const NativeRouteTarget& target,const std::vector<Entity>& entities,bool routeReady) {
    if(nativeGameThread() || !owned().ready || entities.empty()) return false;
    auto& s=owned();s.entities=entities;s.selected=0;lockSelected();
    s.mesh={};s.mesh.openPlane=true;s.mesh.events=s.observation.geometry.events;s.mesh.events.ready=routeReady;
    s.observation.geometryValid=true;retireOwnedReachability();requestOwnedReachability(s.observation,s.entities);
    resumeTarget.publish(target);
    Pending event{s.header,{},{}};event.query.query=nav::Query::Resume;
    event.query.manual=autoWalkInputRevision();event.query.intentRevision=nav::navigationIntentRevision();
    execute(event);return true;
}
#endif
}
