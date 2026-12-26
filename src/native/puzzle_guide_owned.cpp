#include "puzzle_guide_owned.hpp"
#include "game_bindings.hpp"
#include "puzzle_guide.hpp"
#include "puzzle_guide_data.hpp"
#include "puzzle_guide_progress.hpp"
#include "puzzle_tiles.hpp"
#include "puzzle_tiles_data.hpp"
#include "floor_panels.hpp"
#include "zanarkand_patterns.hpp"
#include "utility_trials_data.hpp"
#include "bevelle_boarding.hpp"
#include "bevelle_rail.hpp"
#include "navigation_intents.hpp"
#include "nav_audio.hpp"
#include "nav_format.hpp"
#include "butterfly_navigation.hpp"
#include "settings.hpp"
#include "process_storage.hpp"
#include "navigation_cancel.hpp"
#include "camera_direction.hpp"
#include "log_capture.hpp"
#include "navigation_order.hpp"
#include <atomic>
#include <cmath>
#include <set>
#include <limits>
#include <stdexcept>
#include <cstring>
namespace ffx {
namespace {
// read: the step the guide last spoke. Play can move step on without a word.
struct State {unsigned epoch=0,revision=0,step=0,expected=0,part=0,begin=0,end=0,refreshFailures=0,read=0;bool bridgePending=false;const PuzzleRoute* route=nullptr;int pattern=-1,progress=-1;std::uint64_t placed=0,removed=0;};
ProcessStorage<State> storage;
std::atomic<unsigned> revision{1};std::atomic<bool> enabled{false};
// Queue admission is separate from work deferred until a usable observation.
std::atomic<bool> refreshPending{false},refreshDeferred{false};
// Keep deferred selection across disallowed scenes without sustaining capture.
std::atomic<bool> refreshAllowed{false};
struct MissingGuideObservation : std::runtime_error {using std::runtime_error::runtime_error;};
std::optional<int> copiedValue(const nav::Scene& observation,const State& state,unsigned low,unsigned high=1,unsigned element=0) {
    const auto& facts=observation.parts[state.part];if(!facts.guideReady) return {};
    for(unsigned i=0;i<facts.bindings.count;++i) {const auto& row=facts.bindings.rows[i];if(row.binding==low && row.high==high && row.element==element) return row.value;}
    return {};
}
int value(const nav::Scene& observation,const State& state,unsigned low,unsigned high=1,unsigned element=0) {
    if(!observation.parts[state.part].guideReady) throw MissingGuideObservation("The puzzle observations are unavailable");
    if(const auto current=copiedValue(observation,state,low,high,element)) return *current;
    throw MissingGuideObservation("Required puzzle observation is missing");
}
// djyt0600 has no flag for step 10 (reset tile 67 writes only 0xd9=0, which
// is already 0 there) or step 28 (the central lift). Native witnesses: the
// lower pedestal W1 away from the charger (the step 9 push leaves it at
// x 70, pedestal_rules; the reset returns it to x 0, and later it only moves
// along x 0 into the gap or up with the lift), and the player on the upper
// floor (y -65; the lower floor is -18), which only the lift reaches.
bool djoseWitness(const nav::Scene& observation,const State& state,const PuzzleStep& step) {
    if(step.worker==63) return observation.player.y<-40;
    if(step.worker!=67) return false;
    for(unsigned i=0;i<observation.count;++i) {const auto& worker=observation.workers[i];
        if(worker.valid && worker.part==state.part && worker.local==1) return worker.position.x<35;}
    return false;
}
// W29 waits for W18 entry 27 before setting 0xca at e36d/e4f1. W0 can
// also start with it set. Only announce a change seen in the same guide.
void observeBridgePending(const nav::Scene& observation,State& state) {
    if(!state.route || std::strcmp(state.route->script,"mcyt0500")) return;
    if(const auto flag=copiedValue(observation,state,0x0c0000ca);flag && *flag==0)
        state.bridgePending=true;
}
bool bridgeRestored(const nav::Scene& observation,State& state) {
    if(!observation.allowed || !state.route || std::strcmp(state.route->script,"mcyt0500")) return false;
    const auto flag=copiedValue(observation,state,0x0c0000ca);
    if(!flag) return false;
    const bool restored=state.bridgePending && *flag==1;
    state.bridgePending=*flag==0;
    return restored;
}
std::wstring guideInstruction(const nav::Scene& observation,const State& state,const PuzzleStep& step) {
    std::wstring text=step.instruction;
    if(step.worker==1 && !std::strcmp(state.route->script,"mcyt0500")) {
        const auto face=text.find(L"south face");
        if(face!=std::wstring::npos) {
            const auto phase=copiedValue(observation,state,0x0c0000a3);
            const auto side=phase && observation.cameraValid?cameraDirectionLabel(macalaniaSocketFace(*phase),observation.forward,true):L"socket";
            text.replace(face,5,side);
        }
    }
    return text;
}
// W53 calls the pedestal to the upper platform (15) before the optional ride.
bool bevelleFinalLanding(const nav::Scene& observation,const State& state) {
    const int node=value(observation,state,0x0c000008);
    const int pedestal=value(observation,state,0x0c000009);
    return (node==64 && (pedestal==14 || pedestal==15)) || (pedestal==16 && node>=64 && node<=69) || (pedestal==17 && node==69);
}
bool done(const nav::Scene& observation,const State& state,const PuzzleStep& step) {if(!step.check) return false;
    if(!step.done.low) {
        if(!std::strcmp(state.route->script,"djyt0600")) return djoseWitness(observation,state,step);
        if(std::strcmp(state.route->script,"klyt1000") || step.worker!=41) return false;
        for(unsigned i=0;i<observation.count;++i) {const auto& worker=observation.workers[i];
            if(worker.valid && worker.part==state.part && worker.local==6) return kilikaResetReached(worker.position);}
        return false;
    }
    const auto current=value(observation,state,step.done.low,step.done.high,step.done.element);
    // A collected chest may skip the rail objectives only after native arrival.
    // The prize persists across visits. The landing evidence is room-local.
    if(step.worker==16 && !std::strcmp(state.route->script,"bvyt1100"))
        return (current&step.done.value)!=0 && bevelleFinalLanding(observation,state);
    if(step.also.low && value(observation,state,step.also.low,step.also.high,step.also.element)!=step.also.value) return false;
    // bvyt1100 starts at node 0 (W0 pc f4). The entrance push writes 1
    // (W13 pc 4b00), then riding writes 19 (4c7d) and later rail nodes.
    // follow() may miss 1 while settling; any nonzero node proves departure.
    if(!std::strcmp(state.route->script,"bvyt1100") && step.done.low==0x0c000008 && step.done.value==1) return current!=0;
    return step.done.low==0x01000a70?(current&step.done.value)!=0:current==step.done.value;}
// Hold automatic selection and undo recovery while native scripts own control.
bool settling(const nav::Scene& observation) {return !observation.allowed || !observation.control || !observation.controlled || observation.message || observation.visibleMessage || (observation.pedestal.armed && observation.pedestal.held);}
bool advance(const nav::Scene& observation,State& state) {
    const std::string_view script=state.route->script;
    const auto read=[&](unsigned key) {return copiedValue(observation,state,key);};
    // Upstream owns Besaid and the two entry sequences. Later route tracking
    // must not reinterpret these exact source/socket facts as generic undo.
    if(script=="bsyt0100" || (script=="klyt1000" && state.expected<3) || (script=="djyt0600" && state.expected<4)) {
        for(unsigned i=state.expected;i+1<state.end;++i) if(state.route->steps[i].checkpoint && done(observation,state,state.route->steps[i])) state.expected=i+1;
        while(state.expected+1<state.end && done(observation,state,state.route->steps[state.expected])) ++state.expected;
        if(!observation.allowed || !observation.control || !observation.controlled || observation.message) return false;
    }
    if(script=="bsyt0100") {
        if(const auto expected=nav::besaidSphereStep(state.expected,read)) {state.expected=*expected;return true;}
        return false;
    }
    unsigned begin=state.begin;
    if(script=="klyt1000") {
        begin=3;
        if(state.expected<begin) {
            if(const auto expected=nav::kilikaEntryStep(read)) {state.expected=*expected;return true;}
            const auto stage=read(nav::kilikaDoorStage);if(!stage || *stage==0) return false;
            state.expected=begin;
        }
    } else if(script=="djyt0600") {
        begin=4;
        if(state.expected<begin) {
            if(const auto expected=nav::djoseEntryStep(read)) {state.expected=*expected;return true;}
            if(read(nav::djoseDoorOpen)!=1) return false;
            state.expected=begin;
        }
    }
    PuzzleProgress progress{state.expected,state.placed,state.removed};
    advancePuzzleProgress(*state.route,begin,state.end,progress,[&](const PuzzleStep& step) {return done(observation,state,step);},
        [&](const PuzzleStep& step) {if(!step.done.low) return false;const auto current=value(observation,state,step.done.low,step.done.high,step.done.element);
            return step.done.low==0x01000a70?(current&step.done.value)==0:current==0;},!settling(observation));
    state.expected=progress.expected;state.placed=progress.placed;state.removed=progress.removed;
    // Kilika W36 keeps 0x63=3 after the first removal, but reinsertion fills
    // 0x62 and relights the door. This final clearance is not a durable pass.
    if(script=="klyt1000" && !settling(observation)) for(unsigned i=state.begin;i<state.end && i<64;++i) {
        const auto& step=state.route->steps[i];
        if(step.worker==36 && step.check && step.checkpoint && step.done.low==0x0c000063 && step.done.high==1 && step.done.element==0 && step.done.value==3 &&
           step.also.low==0x0c000062 && step.also.high==1 && step.also.element==0 && step.also.value==0 && state.expected==i+1 && !done(observation,state,step)) {
            state.expected=i;state.placed&=~(std::uint64_t{1}<<i);state.removed&=~(std::uint64_t{1}<<i);break;
        }
    }
    return false;
}
bool context(const nav::Scene& observation,State& state) {
    const auto current=revision.load(std::memory_order_acquire);const PuzzleRoute* route=nullptr;unsigned selected=observation.partCount;
    refreshAllowed=observation.allowed;
    // Reset before reading bindings: even a missing visit phase belongs to the
    // new epoch's retry budget. Successful refreshes do not replenish it.
    if(state.epoch!=observation.epoch || state.revision!=current) {state={};state.epoch=observation.epoch;state.revision=current;refreshDeferred=false;}
    for(unsigned part=0;part<observation.partCount;++part) {const auto& fact=observation.parts[part];if(fact.span.chunk!=observation.primary) continue;AtelIdentity identity;
        if(!readyAtelIdentity(fact.span.chunk,identity) || identity.span.serial!=fact.span.serial) continue;
        bool verified=false;for(const auto& trial:trialUtilities) if(identity.length==trial.length && identity.checksum==trial.checksum && !std::strcmp(identity.name,trial.script)) {verified=true;break;}
        if(!verified) continue;for(const auto& candidate:puzzleRoutes) if(!std::strcmp(candidate.script,identity.name)) {route=&candidate;selected=part;break;}}
    if(!route || route->steps.empty()) return false;
    state.part=selected;unsigned begin=0,end=static_cast<unsigned>(route->steps.size());
    if(route->returnStep) {
        const auto visit=zanarkandPhase(value(observation,state,0x20000a00));
        if(visit==ZanarkandPhase::FirstVisit) end=route->returnStep;
        else if(visit==ZanarkandPhase::GateOpen) {begin=route->returnStep-1;end=route->returnStep;}
        else if(visit==ZanarkandPhase::ReturnVisit) begin=route->returnStep;
        else end=0;
    }
    if(state.route!=route || state.begin!=begin || state.end!=end) {state.bridgePending=false;state.step=state.expected=state.read=begin;state.pattern=state.progress=-1;state.placed=state.removed=0;refreshDeferred=false;state.route=route;state.begin=begin;state.end=end;}
    return true;
}
void synchronizeTiles(const nav::Scene& observation,State& state) {
    const int pattern=value(observation,state,0x5c000004),progress=value(observation,state,pattern==0?0x0c000022:pattern==5?0x0c000029:0x0c000024);
    state.pattern=pattern;state.progress=progress;
}
constexpr const wchar_t* floorWalkWarning=L"Walk manually around other active panels. A wrong panel resets the pattern.";
bool activeFloorPanel(const nav::WorkerFact& worker) {
    return worker.type==6 && (worker.interactions.channels&0x20) && worker.interactions.entries[5]==2;
}
bool tile(const nav::Scene& observation,State& state,Point& point,std::wstring& label,unsigned& local) {
    if(std::strcmp(state.route->script,"dome0700")) return false;synchronizeTiles(observation,state);const PuzzleTile* target=nullptr;double best=std::numeric_limits<double>::infinity();
    // A lit floor panel turns its own touch shape off (dome0700 W58 a9a2
    // setCollisionShapeActive(0)), so the live scene shows it with no interaction
    // channel. Panels the session never saw lit (guide reset mid-pattern) are
    // skipped that way too. Use current ready facts, not completion receipts:
    // a reset can rearm a panel and restore the same count between captures.
    for(const auto& candidate:puzzleTiles) {nav::checkComputation();if(static_cast<int>(candidate.stage)!=state.pattern) continue;
        bool active=false;for(unsigned i=0;i<observation.count;++i) {const auto& fact=observation.workers[i];
            if(fact.valid && fact.part==state.part && fact.local==candidate.worker) {
                active=activeFloorPanel(fact);break;
            }}
        if(!active) continue;
        bool blocked=!candidate.blocked.empty();
        for(const auto& guard:candidate.blocked) if(value(observation,state,guard.low,guard.high,guard.element)!=guard.value) blocked=false;if(blocked) continue;
        const auto distance=distanceXZ(observation.player,candidate.point);if(distance<best) {best=distance;target=&candidate;}}
    if(!target) {label=L"No active permitted floor panel is available in the current observations. Wait for the scene to finish, then read the step again.";return false;}
    local=target->worker;point=target->point;label=L"Pattern "+std::to_wstring(state.pattern)+L". Next permitted floor panel: "+zanarkandGlyphLabel(target->worker)+L".";return true;
}
// The navigation list renames a catalogued exit from the game's own area names
// ("Exit 1 to <area>"). A guide step whose worker is that listed exit names it the same way.
const Entity* listedExit(const nav::Scene& observation,const State& state,const PuzzleStep& step,const std::vector<Entity>& entities) {
    for(const auto& found:entities) {
        if(found.category!=L"Exit" || found.name.empty() || found.viaForWorker>=0 || found.worker<0 || static_cast<unsigned>(found.worker)>=observation.count) continue;
        const auto& fact=observation.workers[found.worker];if(fact.part==state.part && fact.local==step.worker) return &found;
    }
    return nullptr;
}
std::wstring stepInstruction(const nav::Scene& observation,const State& state,const PuzzleStep& step,const std::vector<Entity>& entities) {
    std::wstring text=guideInstruction(observation,state,step);const std::wstring label=step.label;
    const auto* exit=listedExit(observation,state,step,entities);
    if(exit && !text.compare(0,label.size()+9,L"Target: "+label+L".")) text.replace(8,label.size(),exit->name);
    return text;
}
Entity target(const nav::Scene& observation,const State& state,const PuzzleStep& step,const std::vector<Entity>& entities) {
    Entity result;result.name=step.label;
    // Djose central lift: worker 63 at the back door is only a camera hint.
    // Once the lift circuit is on (0xdb=1) the lower pedestal (W1) is the
    // lift. Standing still on its north edge carries player and pedestal
    // from Y -18 to -65; walking over it does not trigger the lift.
    if(!std::strcmp(state.route->script,"djyt0600") && step.worker==63) {
        if(nav::djoseLiftTarget(observation,state.part,result)) return result;
        throw std::runtime_error("This control is not positioned yet; perform the preceding step first");
    }
    const bool push=step.platform || (!std::strcmp(state.route->script,"dome0700") && step.worker>=44 && step.worker<=47);
    if(push) configurePedestalTarget(result,state.route->script,step.worker);
    for(const auto& found:entities) {
        const int owner=found.viaForWorker>=0?found.viaForWorker:found.worker;
        if(static_cast<unsigned>(owner)>=observation.count) continue;
        const auto& fact=observation.workers[owner];if(fact.part==state.part && fact.local==step.worker && (found.pushControl!=0)==(result.pushControl!=0)) {result=found;if(found.viaForWorker<0) result.name=step.label;return result;}}
    for(unsigned i=0;i<observation.count;++i) {const auto& fact=observation.workers[i];if(!fact.valid || fact.part!=state.part || fact.local!=step.worker) continue;
        bool positioned=(fact.type>=1 && fact.type<=3) || fact.type==5 || fact.type==6;
        if(fact.type==1) {uint16_t alive=0;if(fact.actor<0) positioned=false;else std::memcpy(&alive,observation.actors[fact.actor].bytes.data()+2,2);positioned=positioned && alive;}
        const auto p=fact.position;if(positioned && std::abs(p.x)<50000 && std::abs(p.z)<50000 && (p.x || p.y || p.z)) {result.position=p;result.worker=i;result.actor=fact.actor;result.id=0xfffe;if(fact.actor>=0) {uint16_t model=0;std::memcpy(&model,observation.actors[fact.actor].bytes.data(),2);result.id=model;}result.zone=nav::sceneInteractionZone(fact,fact.interactions.channels&1,observation.extraTalkRange);return result;}}
    if(!result.pushControl && (step.fallback.x || step.fallback.y || step.fallback.z)) {result.position=step.fallback;return result;}
    throw std::runtime_error("This control is not positioned yet; perform the preceding step first");
}
// step is the guide step that wants this push; its own signal decides when
// the push is done, never the pedestal position.
std::wstring controlName(const nav::Scene& observation,unsigned raw,const wchar_t* fallback) {
    auto controls=observation.controls;controls.swap=false;const auto names=copiedControlContext(controls);
    const unsigned masks[]={0x10,0x20,0x40,0x80,4,8,1,2,0x800,0x100};std::vector<std::wstring> choices;
    for(unsigned i=0;i<_countof(masks);++i) if(raw&masks[i]) {const auto& name=names.glyphs[0x30+i];if(!name.empty() && name!=L"unassigned control") choices.push_back(name);}
    for(unsigned i=0;i<4;++i) if(raw&(0x1000u<<i)) {const auto& name=names.glyphs[0x40+(1u<<i)];if(!name.empty() && name!=L"unassigned control") choices.push_back(name);}
    return choices.empty()?std::wstring(fallback):join(choices,L" or ");
}

std::wstring instruction(const nav::Scene& observation,const Entity& target,const PuzzleStep* step=nullptr,bool stepDone=false) {
    if(!target.pushControl) return {};PedestalPlan plan;if(!nav::scenePedestalPlan(observation,target,plan)) return L"The current pedestal state is unavailable.";
    if(step) {const auto text=pedestalStepText(plan,stepDone,step->done.low==0x0c0000d9 && step->done.value==1 && target.pushControl==3);if(!text.empty()) return text;}
    return ownedPedestalInstruction(observation,target,plan);
}
// Manual F9 and F10 selection starts from the step the guide last found.
// A sphere put back where it came from. A pickup step whose `also` says its
// source recess is empty (Besaid w39) is undone when the hand is empty and the
// source holds a sphere again; the right next move leaves the source empty.
void putBack(const nav::Scene& observation,State& state) {
    const std::string_view script=state.route->script;
    if(script=="bsyt0100" || (script=="klyt1000" && state.expected<=3) || (script=="djyt0600" && state.expected<=4)) return;
    if(state.expected<=state.begin || state.expected>=state.end) return;
    const auto& pickup=state.route->steps[state.expected-1];
    if(!pickup.check || pickup.checkpoint || !pickup.also.low || pickup.also.value!=0 || pickup.done.value==0) return;
    if(value(observation,state,pickup.done.low,pickup.done.high,pickup.done.element)==pickup.done.value) return;
    if(value(observation,state,pickup.also.low,pickup.also.high,pickup.also.element)==0) return;
    --state.expected;
}
bool follow(const nav::Scene& observation,State& state) {
    const PuzzleProgress before{state.expected,state.placed,state.removed};const bool held=settling(observation);
    try {
        if(!held) putBack(observation,state);const bool exact=advance(observation,state);
        if(!held && (state.expected!=before.expected || refreshDeferred.load()) && std::strcmp(state.route->script,"bsyt0100")) state.step=state.expected;
        refreshDeferred=held;return exact;
    } catch(const MissingGuideObservation&) {
        state.expected=before.expected;state.placed=before.placed;state.removed=before.removed;
        refreshDeferred=true;throw;
    }
}
bool pushStep(const State& state,const PuzzleStep& step) {return step.platform || (!std::strcmp(state.route->script,"dome0700") && step.worker>=44 && step.worker<=47);}
std::wstring path(const nav::Scene& observation,const Mesh& mesh,const std::vector<Entity>& entities,const Entity& target,bool platform,unsigned manual,unsigned intentRevision,const std::wstring& finish={},bool describeOnly=false) {
    constexpr double UnitsPerStep=11.13;resetNavAudio();
    if(mesh.panels.required && ((mesh.triangles.empty() && !mesh.openPlane) || !panelFactsUsable(mesh.panels,GetTickCount64()))) return noSafePanelRoute;
    if(target.pushControl && !target.zone.valid) return L"The pedestal collision data is unavailable.";
    if(mesh.triangles.empty() && !mesh.openPlane) return L"The current collision map is unavailable. Read the puzzle step or use the pathfinder.";
    const auto points=navigationRouteOwned(mesh,observation.player,target,entities);
    if(mesh.panels.required && (points.empty() || !panelFactsFresh(mesh.panels.revision,mesh.panels.capturedAt,GetTickCount64()))) return noSafePanelRoute;
    if(points.empty()) return platform?L"No walking path to that platform in the current map state. Use its lift, pedestal, or rail control first.":L"No walking path in the current map state. Complete the preceding sphere or platform action first.";
    if(!describeOnly) routeNavAudio(points,target);
    if(!describeOnly && setting(Setting::AutoWalk)) {
        const bool reached=target.zone.valid && inInteractionZone(target.zone,observation.player);
        const auto kind=target.pushControl?reached?nav::Intent::ArmAndFace:nav::Intent::ArmAndStart:
            reached && target.zone.talk?nav::Intent::Face:nav::Intent::Start;
        bool busy=false;
        if(!nav::submitNavigationIntent(observation,target,kind,manual,intentRevision,&busy))
            return busy?L"Navigation busy. Press again.":L"Navigation action unavailable. Request the route again.";
    }
    double total=0;std::vector<std::wstring> segments;
    for(unsigned i=0;i+1<points.size();++i) {const double length=distanceXZ(points[i],points[i+1])/UnitsPerStep;total+=length;if(length<=.005) continue;segments.push_back(routeSegmentText(length,direction({points[i+1].x-points[i].x,points[i+1].y-points[i].y,points[i+1].z-points[i].z}),setting(Setting::PartialSteps)!=0));}
    if(target.viaForWorker>=0) {
        const auto directions=join(segments,L", then ");
        return directions.empty()?target.name:directions+L". "+target.name;
    }
    if(target.zone.valid?inInteractionZone(target.zone,observation.player):total<.05) {
        if(describeOnly) return target.name+L": within interaction range.";
        if(!target.pushControl && !finish.empty() && target.name==L"Central lift") return target.name+L": reached. "+finish;
        return target.name+(target.pushControl?L": at the push position. "+instruction(observation,target):L": within interaction range. Follow the current step.");
    }
    if(describeOnly) return join(segments,L", then ")+L".";
    if(setting(Setting::AutoWalk) && !setting(Setting::AutoWalkPath)) return {};
    if(target.pushControl) return join(segments,L", then ")+L". "+instruction(observation,target);
    return join(segments,L", then ")+L". "+(!finish.empty()?finish:platform?L"Interact with the platform control; riding is a separate step.":L"Interact with the puzzle control.");
}
const BevelleStop* bevelleStop(const nav::Scene& observation,const State& state) {
    return ffx::bevelleStop(value(observation,state,0x0c000008),value(observation,state,0x0c000009));
}
// A different stop on the same upper rail can be across a gap. W15 parks
// at 17/1 on the source side and 22/3 on the opposite side (1173f,115f6).
const wchar_t* bevelleRide(const nav::Scene& observation,const State& state,const PuzzleStep& step) {
    if(std::strcmp(state.route->script,"bvyt1100") || !observation.parts[state.part].guideReady) return nullptr;
    const auto* stop=bevelleStop(observation,state);
    const int pedestal=stop?stop->pedestal:0;
    switch(step.worker) {
    case 30: return pedestal==1?nullptr:L"Ride the rail pedestal. At the upper rail second junction, confirm left for the Bevelle Sphere source.";
    case 31: return pedestal==3?nullptr:L"Ride the rail pedestal. At the upper rail second junction, confirm right for the power recess.";
    // W15 arrival pairs 35/4, 53/10 and 58/12. W38:16 places the
    // corresponding boarding regions at Z 4.7, 364.7 and 524.7.
    // W53 parks the empty pedestal at 64/15; W38 E15 boards it from there.
    case 13: return pedestal==15?L"Board the called pedestal at the upper platform stop. It rides to the optional chest.":nullptr;
    case 32: return pedestal==4?nullptr:L"Ride the pedestal to the lower dead-end platform. Use the upper rail first junction to descend.";
    case 33: return pedestal==10?nullptr:L"Ride the pedestal to the Glyph Sphere platform at the lower rail second junction.";
    case 34: case 35: case 36:
        return pedestal==12?nullptr:L"Ride the pedestal to the lower rail power recess and Glyph Sphere barrier platform.";
    case 16: case 37:
        return bevelleFinalLanding(observation,state)?nullptr:L"Ride the final ascending rail to the upper platform.";
    default: return nullptr;
    }
}
// W53 calls the empty pedestal from stop 14 to the upper platform stop 15.
std::wstring bevelleCallText(const nav::Scene& observation,const PuzzleStep& current,OwnedGuideAction action,
    const Mesh& mesh,const std::vector<Entity>& entities,unsigned manual,unsigned intentRevision,bool held) {
    if(held) return puzzleGuideWaitText(observation.visibleMessage);
    const std::wstring call=std::wstring(current.instruction)+L" The call point is where the Destruction Sphere treasure was. Walk into it.";
    if(action!=OwnedGuideAction::Path) return call;
    for(const auto& point:entities) {
        if(point.id!=BevelleCallPointId || point.inactive || !point.zone.valid) continue;
        if(inInteractionZone(point.zone,observation.player)) return L"Wait here for the pedestal to arrive.";
        return call+L" "+path(observation,mesh,entities,point,false,manual,intentRevision,L"Stop at the call point.");
    }
    return call+L" The call point is not active yet.";
}
// W38 has one boarding handler per stop; it starts only on the stop's held direction.
std::wstring bevelleBoardingText(const nav::Scene& observation,const State& state,const wchar_t* ride,OwnedGuideAction action,
    const Mesh& mesh,const std::vector<Entity>& entities,unsigned manual,unsigned intentRevision,bool held) {
    if(held) return puzzleGuideWaitText(observation.visibleMessage);
    std::wstring text=ride;const auto* stop=bevelleStop(observation,state);
    if(action!=OwnedGuideAction::Path) {
        if(stop) text+=L" Board at the Rail pedestal boarding position by holding "+std::wstring(stop->input)+L" until the pedestal moves.";
        return text;
    }
    if(stop) for(const auto& boarding:entities) {
        if(boarding.id!=stop->targetId() || boarding.worker<0 || static_cast<unsigned>(boarding.worker)>=observation.count) continue;
        const auto& w=observation.workers[boarding.worker];
        if(!w.valid || w.local!=38 || w.part!=state.part || boarding.inactive || !boarding.zone.valid ||
            std::abs(boarding.position.y-observation.player.y)>=boarding.zone.height) continue;
        const auto input=L"Hold "+std::wstring(stop->input)+L" at the boarding position until the pedestal moves.";
        if(inInteractionZone(boarding.zone,observation.player)) return input;
        const auto approach=path(observation,mesh,entities,boarding,true,manual,intentRevision,L"Stop at the boarding position.");
        return approach.empty()?input:input+L" "+approach;
    }
    return text+L" Follow the rail direction prompts. No walking route to a boarding position is available here.";
}}
bool nav::djoseLiftTarget(const nav::Scene& observation,unsigned part,Entity& lift) {
    if(part>=observation.partCount || part>=SceneParts || observation.count>SceneWorkers) return false;
    const auto& facts=observation.parts[part];
    if(facts.span.chunk!=observation.primary || !(facts.bindingsReady || facts.guideReady) ||
       facts.bindings.count>facts.bindings.rows.size()) return false;
    bool circuitOn=false;
    for(unsigned i=0;i<facts.bindings.count;++i) {
        const auto& row=facts.bindings.rows[i];
        if(row.binding==0x0c0000db && row.high==1 && row.element==0) {circuitOn=row.value==1;break;}
    }
    if(!circuitOn) return false;
    for(unsigned i=0;i<observation.count;++i) {
        const auto& w=observation.workers[i];
        if(!w.valid || w.part!=part || w.local!=1 || w.actor<0) continue;
        const auto p=w.position;
        if(!validNativePoint(p) || std::abs(p.x)>=50000 || std::abs(p.z)>=50000) return false;
        // The lift rises while standing at its north edge. Its body blocks a
        // walk to the centre, and its push interaction is inactive here.
        lift={};lift.name=L"Central lift";lift.category=L"Object";lift.position=p;lift.position.z+=6.6;
        lift.distance=distanceXZ(observation.player,lift.position);return true;
    }
    return false;
}
std::wstring puzzleTargetPathOwned(const nav::Scene& observation,const Mesh& mesh,const std::vector<Entity>& entities,Entity target,const std::wstring& finish,unsigned manual,unsigned intentRevision) {
    if(nativeGameThread()) return {};nav::CameraScope camera(observation.forward,observation.right,observation.cameraValid);
    if(target.worker>=0) {const unsigned local=static_cast<unsigned>(target.worker);bool mapped=false,positioned=false;
        const auto name=target.name;const auto fallback=target.position;const bool talk=target.zone.talk;
        for(unsigned i=0;i<observation.count;++i) {const auto& row=observation.workers[i];if(!row.valid || row.part>=observation.partCount || row.local!=local || observation.parts[row.part].span.chunk!=observation.primary) continue;
            mapped=true;
            for(const auto& current:entities) if(current.viaForWorker==static_cast<int>(i))
                return path(observation,mesh,entities,current,false,manual,intentRevision,finish);
            for(const auto& current:entities) if(current.worker==static_cast<int>(i) && current.zone.valid && distanceXZ(current.zone.center,fallback)<75 && current.zone.talk==talk) {target=current;target.name=name;positioned=true;break;}
            if(!positioned) {
                const auto zone=nav::sceneInteractionZone(row,talk?1u:16u,observation.extraTalkRange);
                if(zone.valid && (!talk || distanceXZ(zone.center,fallback)<75)) {
                    target.position=talk?zone.center:fallback;target.zone=zone;target.worker=i;target.actor=row.actor;target.id=0xfffe;
                    if(row.actor>=0 && static_cast<unsigned>(row.actor)<observation.actorCount) {uint16_t model=0;std::memcpy(&model,observation.actors[row.actor].bytes.data(),2);target.id=model;}
                    positioned=true;
                }
            }
            break;}
        if(!mapped) return L"This control is not positioned yet; perform the preceding step first";
        // Preserve the original authored-coordinate fallback without assigning
        // it a false actor identity or stale collision shape.
        if(!positioned) {target.worker=target.actor=-1;target.id=0;target.position=fallback;target.zone={};}
    }
    return path(observation,mesh,entities,target,false,manual,intentRevision,finish);
}
std::wstring ownedPedestalInstruction(const nav::Scene& observation,const Entity& target,const PedestalPlan& plan) {
    const bool single=!plan.moves.empty() && plan.moves.front().mode==PushMode::Single;
    std::wstring action;
    if(single) action=controlName(observation,observation.confirmMask,L"Confirm");
    else {
        // Held push consumes raw 0x40, independent of the menu Confirm swap.
        auto controls=observation.controls;controls.swap=false;
        auto binding=copiedControlContext(controls).glyphs[0x32];
        if(binding==L"unassigned control") binding.clear();
        const auto push=keyboard[5];
        if(!controls.controller && controls.bindings[push.second]>=28 && controls.bindings[push.second]<128) {
            // The glyph normally returns only the first assigned slot.
            controls.bindings[push.first]=128;
            const auto alternate=copiedControlContext(controls).glyphs[0x32];
            if(!alternate.empty() && alternate!=L"unassigned control" && alternate!=binding)
                binding=binding.empty()?alternate:binding+L" or "+alternate;
        }
        action=heldPushControl(binding,controls.controller);
    }
    const auto side=describePedestalApproach(plan,target.position,observation.player);
    return (side.empty()?L"":side+L" ")+describePedestalPlan(plan,target.position,action);
}
std::wstring ownedGuidePedestalStep(const nav::Scene& observation,const Entity& pedestal) {
    if(nativeGameThread() || !pedestal.pushControl || !enabled.load(std::memory_order_acquire) || !storage.ready()) return {};
    const auto& state=storage.get();
    if(!state.route || state.epoch!=observation.epoch || state.revision!=revision.load(std::memory_order_acquire) || state.step>=state.end) return {};
    const auto& step=state.route->steps[state.step];if(step.worker!=pedestal.pushLocal || pushStep(state,step)) return {};
    Entity probe;configurePedestalTarget(probe,state.route->script,step.worker);if(probe.pushControl!=pedestal.pushControl) return {};
    std::wstring text=guideInstruction(observation,state,step);const auto tag=L"Target: "+std::wstring(step.label)+L". ";
    if(!text.compare(0,tag.size(),tag)) text.erase(0,tag.size());
    return L"Guide step "+std::to_wstring(state.step-state.begin+1)+L": "+text;
}
bool ownedGuideTargetsTile(const nav::Scene& observation,const Entity& tile) {
    if(nativeGameThread() || tile.pushControl || tile.worker<0 || static_cast<unsigned>(tile.worker)>=observation.count ||
        !enabled.load(std::memory_order_acquire) || !storage.ready()) return false;
    const auto& state=storage.get();
    if(!state.route || state.epoch!=observation.epoch || state.revision!=revision.load(std::memory_order_acquire) || state.step>=state.end) return false;
    const auto& step=state.route->steps[state.step];const auto& worker=observation.workers[tile.worker];
    if(!worker.valid || worker.part>=observation.partCount || observation.parts[worker.part].span.chunk!=observation.primary || worker.local!=step.worker) return false;
    // Only reset tiles: their step-on handler has no gate, so the row is usable.
    return std::wstring_view(step.label).find(L"reset tile")!=std::wstring_view::npos;
}
bool ownedGuidePedestalFace(const nav::Scene& observation,const Entity& pedestal,Point& face) {
    // Kilika (2), Djose (3) and Macalania (4) pedestals hold their sphere
    // recess on the pedestal worker itself. A sphere step routes to that
    // recess, at interaction range, not to the push position: touching the
    // pedestal starts the original push script, which takes control.
    if(pedestal.pushControl<2 || pedestal.pushControl>4 || ownedGuidePedestalStep(observation,pedestal).empty()) return false;
    face={};const auto& state=storage.get();
    if(std::string_view(state.route->script)=="mcyt0500") try {
        // W1 entry 2 (pc 1666) runs the sphere action only from W29 side
        // 0xc5=2, south of the pedestal, or side 8, north of it, while the
        // pedestal is on the walkway (0xa3=5).
        face=macalaniaSocketFace(value(observation,state,0x0c0000a3));return true;
    } catch(...) {return false;}
    if(std::string_view(state.route->script)!="djyt0600") return true;
    try {
        // Djose W15 owns the east socket (0x9d) and W16 the west socket (0x9e).
        // An insert goes to an empty socket, a take to a loaded one; east first.
        const auto& step=state.route->steps[state.step];
        const bool insert=step.done.low==0x0c000094 && step.done.value==0;
        const int east=value(observation,state,0x0c00009d),west=value(observation,state,0x0c00009e);
        face=djoseSocketFace(insert,east,west);return true;
    } catch(...) {return false;}
}
void resetOwnedPuzzleGuide() {enabled=false;refreshPending=false;refreshDeferred=false;revision.fetch_add(1,std::memory_order_acq_rel);}
bool ownedPuzzleGuideActive() {return enabled.load(std::memory_order_acquire);}
unsigned ownedPuzzleGuideRevision() {return revision.load(std::memory_order_acquire);}
bool ownedGuideStepTarget(const nav::Scene& observation,const Entity& e) {
    if(!enabled.load(std::memory_order_acquire) || !storage.ready() || e.worker<0 || static_cast<unsigned>(e.worker)>=observation.count) return false;
    const auto& state=storage.get();if(!state.route || state.epoch!=observation.epoch) return false;
    const auto& fact=observation.workers[e.worker];if(!fact.valid) return false;
    for(const unsigned index:{state.step,state.expected}) {
        if(index<state.begin || index>=state.end || index>=state.route->steps.size()) continue;
        const auto& step=state.route->steps[index];
        const bool push=step.platform || (!std::strcmp(state.route->script,"dome0700") && step.worker>=44 && step.worker<=47);
        if(nav::guideStepRow(fact.part,fact.local,e.pushControl!=0,state.part,step.worker,push)) return true;
    }
    return false;
}
bool claimOwnedGuideRefresh() {bool empty=false;return refreshPending.compare_exchange_strong(empty,true,std::memory_order_acq_rel);}
void releaseOwnedGuideRefresh() {refreshPending=false;}
bool ownedGuideRefreshDeferred() {return refreshDeferred.load(std::memory_order_acquire) && refreshAllowed.load(std::memory_order_acquire);}
void refreshOwnedPuzzleGuide(const nav::Scene& observation,bool completed) {
    if(nativeGameThread()) return;
    if(!enabled.load() || !storage.ready()) {return;}
    auto& state=storage.get();
    if(!completed && !refreshDeferred.load() && state.epoch==observation.epoch) return;
    try {
        if(!context(observation,state) || state.begin==state.end) {enabled=false;refreshDeferred=false;return;}
        follow(observation,state);
    } catch(const MissingGuideObservation&) {
        // Disallowed scenes are not failed retries. Three missing observations
        // while allowed in one epoch restore upstream disabled-guide behavior.
        if(observation.allowed && ++state.refreshFailures>=3) {enabled=false;refreshDeferred=false;}
        else refreshDeferred=true;
    }
    catch(...) {enabled=false;refreshDeferred=false;}
}
std::wstring puzzleGuideOwned(OwnedGuideAction action,const nav::Scene& observation,const Mesh& mesh,const std::vector<Entity>& entities,const speechq::Header&,unsigned manual,unsigned intentRevision,unsigned local,uintptr_t chunk,unsigned serial) {
    if(nativeGameThread()) return {};nav::CameraScope camera(observation.forward,observation.right,observation.cameraValid);
    if(action==OwnedGuideAction::Completed) {
        refreshPending=false;refreshOwnedPuzzleGuide(observation,true);
        if(enabled.load() && storage.ready() && bridgeRestored(observation,storage.get())) return L"Bridge restored.";
        return {};
    }
    if(!storage.ready()) storage.prepare();auto& state=storage.get();if(!context(observation,state)) {enabled=false;refreshDeferred=false;return action==OwnedGuideAction::TileCompleted?std::wstring{}:L"No supported trial is active";}
    if(state.begin==state.end) {enabled=false;refreshPending=false;refreshDeferred=false;return action==OwnedGuideAction::TileCompleted?std::wstring{}:L"Finish Zanarkand's native story and encounter sequence before the return-visit puzzle guide becomes available.";}
    if(action==OwnedGuideAction::TileCompleted) {if(!std::strcmp(state.route->script,"dome0700") && chunk==observation.parts[state.part].span.chunk && serial==observation.parts[state.part].span.serial && local>=57 && local<=83) synchronizeTiles(observation,state);return {};}
    enabled=true;bool sphereStep=false;
    observeBridgePending(observation,state);
    if((action==OwnedGuideAction::Next || action==OwnedGuideAction::Previous) && std::strcmp(state.route->script,"bsyt0100")) {
        // F9/F10 first catch up with play. When play has moved the selection
        // on since the guide last spoke (here, or in a completion observation
        // before), the press lands on the new step: moving on again skipped
        // it (dome0700 F10 from step 2 read step 4).
        follow(observation,state);
        if(state.step!=state.read) action=OwnedGuideAction::Step;
    }
    const bool domeStart=action==OwnedGuideAction::Expected && !std::strcmp(state.route->script,"dome0700");
    const unsigned chosen=state.step;
    if(action==OwnedGuideAction::Next) {if(state.step+1<state.end) ++state.step;}else if(action==OwnedGuideAction::Previous) {if(state.step>state.begin) --state.step;}else if(action==OwnedGuideAction::Expected) {sphereStep=follow(observation,state);if(!settling(observation) && std::strcmp(state.route->script,"bsyt0100")) state.step=state.expected;}
    unsigned selected=action==OwnedGuideAction::Expected?state.expected:state.step;
    // dome0700 first visit: the activation tile (step 1) has no done flag. A
    // first-pattern panel count above 0 shows the player is past it, so step
    // 2 is expected; before that, step 1 is, unless F10 already chose step 2.
    // A later manual selection keeps the unidentified-state answer below.
    const bool domeFirst=domeStart && state.begin==0 && state.expected==0 && state.end>1 && chosen<=1;
    if(domeFirst) selected=state.step=value(observation,state,0x0c000022)>0 || chosen==1?1u:0u;
    // dome0700: pedestal steps wait for the first floor pattern. Step 2 is read
    // and stays selected, so the next F9/F10 press starts from what was spoken.
    // After pedestal 1 starts, stepping a pattern-0 panel twice can clear the
    // floor counter again; that does not undo the floor pattern.
    if(!std::strcmp(state.route->script,"dome0700") && selected>=2 && selected<=5 && value(observation,state,0x5c000004)==0 &&
        value(observation,state,0x0c000022)!=6) selected=state.step=1;
    const bool entryUnknown=!settling(observation) && ((!std::strcmp(state.route->script,"klyt1000") && selected<3) || (!std::strcmp(state.route->script,"djyt0600") && selected<4));
    if(action==OwnedGuideAction::Expected && !sphereStep && !domeFirst && (entryUnknown || (!state.route->steps[selected].check && selected+1<state.end))) return L"The current trial state does not identify an exact puzzle step. Use F9 and F10 to select the step you have reached.";
    state.read=selected;
    const auto& current=state.route->steps[selected];const auto prefix=(state.route->returnStep?state.begin>=state.route->returnStep?std::wstring(L"Return-visit treasure. "):std::wstring(L"First-visit trial. "):std::wstring{})+L"Step "+std::to_wstring(selected-state.begin+1)+L" of "+std::to_wstring(state.end-state.begin)+L". ";
    if(!std::strcmp(state.route->script,"dome0700") && ((selected>0 && selected<=5) || selected==11)) {
        if(settling(observation)) return prefix+puzzleGuideWaitText(observation.visibleMessage);
        if(done(observation,state,current)) return prefix+L"This floor pattern is complete. Read the next guide step.";
        const int stage=value(observation,state,0x5c000004);
        if(selected==11 || (selected==1 && stage==0) || (selected>=2 && stage==static_cast<int>(selected-1))) {
            Point point;std::wstring label;unsigned localPanel=0;const bool available=tile(observation,state,point,label,localPanel);
            if(!available) return action==OwnedGuideAction::Path?std::wstring(noSafePanelRoute)+L" "+label:prefix+label;
            if(action==OwnedGuideAction::Path) {
                Entity panel;panel.name=L"Floor puzzle panel";panel.position=point;
                if(mesh.panels.required) {
                    if(!mesh.panels.ready) {resetNavAudio();return std::wstring(noSafePanelRoute)+L" "+label;}
                    panel.panelLocal=localPanel;panel.worker=mesh.panels.rows[localPanel-57].worker;
                    panel.position=mesh.panels.rows[localPanel-57].center;panel.name=zanarkandGlyphLabel(localPanel);
                    const auto directions=path(observation,mesh,entities,panel,false,manual,intentRevision,L"Step onto the named panel.");
                    if(directions==noSafePanelRoute) return directions+L" "+label;
                    return directions;
                }
                return std::wstring(floorWalkWarning)+L" "+prefix+label+L" "+path(observation,mesh,entities,panel,false,manual,intentRevision,{},true)+L" Step onto the named panel.";
            }
            return prefix+label+L" "+(mesh.panels.ready && panelFactsFresh(mesh.panels.revision,mesh.panels.capturedAt,GetTickCount64())?L"":floorWalkWarning)+L" Step onto it. For its path, choose Read path to current step in the Cloister of Trials menu.";
        }
    }
    if(!std::strcmp(state.route->script,"bsyt0100") && current.worker==7 && value(observation,state,0x5c0000cc)!=1) return prefix+L"The Besaid Sphere must be in the pedestal before the final push. Insert it into the pedestal sphere recess first."+(action==OwnedGuideAction::Path?L" "+path(observation,mesh,entities,target(observation,state,state.route->steps[8],entities),false,manual,intentRevision):L"");
    const bool held=settling(observation);
    if(!std::strcmp(state.route->script,"bvyt1100")) {
        const auto ride=bevelleRide(observation,state,current);
        // Keep the selected objective fixed for this ride. Merely reading or
        // tracking guide steps cannot grant consent.
        unsigned railObjective=ride?current.worker:0;
        if(selected==state.begin && value(observation,state,0x0c000008)==0) railObjective=30;
        if(current.worker==13 && !ride && value(observation,state,0x0c000009)==14) railObjective=13;
        if(action==OwnedGuideAction::Path && railObjective && local && observation.allowed &&
            !held && setting(Setting::AutoWalk)) {
            const auto& span=observation.parts[state.part].span;
            publishBevelleRailObjective({span.chunk,observation.epoch,span.serial,railObjective,
                local,intentRevision,settingRevision(Setting::AutoWalk)});
        }
        if(current.worker==13 && !ride && value(observation,state,0x0c000009)==14)
            return prefix+bevelleCallText(observation,current,action,mesh,entities,manual,intentRevision,held);
        if(ride) return prefix+bevelleBoardingText(observation,state,ride,action,mesh,entities,manual,intentRevision,held);
    }
    const bool zanarkand=!std::strcmp(state.route->script,"dome0700");
    std::wstring text=prefix+stepInstruction(observation,state,current,entities);
#ifdef FFX_DEV_UTILITIES
    if(current.worker==1 && !std::strcmp(state.route->script,"mcyt0500"))
        recordLog("trial bearing source=guide step=%u camera-valid=%d yaw-deg=%.5f forward=%.5f,%.5f",
            selected-state.begin+1,observation.cameraValid?1:0,nav::cameraYawDegrees(observation.forward),
            observation.forward.x,observation.forward.z);
#endif
    if(action==OwnedGuideAction::Path) {
        const bool describeOnly=zanarkand && !mesh.panels.required;
        if(describeOnly) text=std::wstring(floorWalkWarning)+L" "+text;
        const auto directions=path(observation,mesh,entities,target(observation,state,current,entities),current.platform,manual,intentRevision,
            !std::strcmp(state.route->script,"djyt0600") && current.worker==63?std::wstring(L"Stand still on the pedestal. It rises to the upper floor."):std::wstring{},describeOnly);
        if(mesh.panels.required && directions==noSafePanelRoute) return directions+L" "+text;
        return text+L" "+directions;
    }
    // Push advice is for the step read only; a Path never speaks it.
    std::wstring push;if(pushStep(state,current) && !held) {try {push=instruction(observation,target(observation,state,current,entities),&current,done(observation,state,current));}catch(...) {}}
    if(held) push=puzzleGuideWaitText(observation.visibleMessage);
    if(zanarkand && selected>=1 && selected<=5 && !mesh.panels.ready) text+=L" "+std::wstring(floorWalkWarning);
    if(!held && !push.empty() && !std::strcmp(state.route->script,"mcyt0500") && selected==state.begin)
        text+=L" Directions follow the camera. Use the directions at arrival.";
    return push.empty()?text:text+L" "+push;
}
}
