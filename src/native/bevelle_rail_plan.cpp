// Bevelle rail turn plan: which arrow phase each junction needs per guide
// objective, the per-frame Confirm decision, and the objective handoff from
// the guide thread to the game thread. No game access.
#include "bevelle_rail.hpp"
#include "nonblocking_snapshots.hpp"
#include <atomic>
namespace ffx {
namespace {
// Single writer (guide thread), single reader (game thread).
async::AtomicSnapshot<BevelleRailObjective> published;
bool lowerTarget(unsigned t) {return t==33 || t==34 || t==35 || t==36 || t==16 || t==37;}
// An unguarded junction takes the phase of its first held frame. Confirm is
// held only on the first observed frames of a wanted phase, which lasts 12
// script frames, so the cycler cannot flip under the held input.
constexpr unsigned EdgeFrames=4,PhaseFrames=12;
// The hub press must leave the whole hold inside the hub phase, and must not
// fall in the last frames of the lower junction's phase (fork flip guard 70 ms).
constexpr unsigned HubPressFrames=PhaseFrames-EdgeFrames-1,LowerFreshFrames=PhaseFrames-3;
void age(unsigned& frames) {if(frames<BevelleRailUnseen) ++frames;}
}
int bevelleRailWanted(unsigned worker,unsigned t) {
    const bool lower=lowerTarget(t),upper=t==30 || t==31,dead=t==32,ride=lower || upper || dead;
    switch(worker) {
    // W40 tests a pressed Confirm edge (1c743) to start the circuit.
    case 40: return ride || t==13?1:-1;
    // W41 northbound, guarded g0b==1: phase 1 climbs to the hub.
    case 41: return lower || dead?1:-1;
    // W42 southbound, no guard: g0b 1 climbs to the hub, 0 U-turns north.
    case 42: return lower || dead?1:upper?0:-1;
    // W43 phases are absolute: 1 west to W30, 2 east to W31.
    case 43: return t==30?1:t==31?2:-1;
    // The W44 U-turn is never needed; the circuit restarts at the rail end.
    case 44: return -1;
    // Hub g0e: 0 dead end, 2 lower rail, 3 upper rail.
    case 45: case 46: case 47: return dead?0:lower?2:upper?3:-1;
    case 48: return t==16 || t==37?1:-1;
    case 49: return t==33?1:-1;
    case 50: return t==34 || t==35 || t==36?1:-1;
    default: return -1;
    }
}
unsigned bevelleRailPhaseBinding(unsigned worker) {
    return worker==41 || worker==42?0x0c00000b:worker==43?0x0c00000c:worker==44?0x0c00000d:
        worker>=45 && worker<=47?0x0c00000e:worker==48?0x0c00000f:worker==49?0x0c000010:worker==50?0x0c000011:0;
}
bool bevelleRailGuarded(unsigned worker) {return worker==41 || worker==44 || (worker>=48 && worker<=50);}
bool bevelleRailPrompted(unsigned worker) {return worker==40 || (worker>=45 && worker<=47);}
BevelleRailInput bevelleRailDecide(BevelleRailVisit& v,const BevelleRailFrame& f) {
    if(v.worker!=f.worker || v.objective!=f.objective) {v={};v.worker=f.worker;v.objective=f.objective;v.inputRevision=f.inputRevision;}
    // Physical input during the visit is a manual choice: stop turning here.
    if(f.inputRevision!=v.inputRevision) v.cancelled=true;
    const int previous=v.lastPhase;v.lastPhase=f.phase;
    const int wanted=bevelleRailWanted(f.worker,f.objective);
    // A value already live at region entry has an unknown age.
    if(f.phase!=wanted) v.wantedAge=BevelleRailUnseen;
    else if(previous!=f.phase) v.wantedAge=previous==-1000?BevelleRailUnseen:0;
    else age(v.wantedAge);
    if(f.lowerPhase!=v.lowerLast) {v.lowerAge=v.lowerLast==-1000?BevelleRailUnseen:0;v.lowerLast=f.lowerPhase;}
    else age(v.lowerAge);
    if(v.cancelled || wanted<0 || (f.message && !f.promptOwned) || (bevelleRailPrompted(f.worker) && f.message!=f.promptOwned)) {v.edgeFrames=0;return BevelleRailInput::None;}
    if(f.worker==40) {
        // One pressed edge, then held until the native start flag accepts it.
        // The edge waits for the verified prompt (entry 6, 1c786): entry 5
        // tests the edge only from then on, and an earlier edge is lost
        // (live 2026-12-03 and 2026-12-04).
        if(f.accepted || !f.promptOwned) return BevelleRailInput::None;
        if(v.pressed) {
            if(v.edgeFrames>=EdgeFrames) return BevelleRailInput::None;
            ++v.edgeFrames;return BevelleRailInput::Hold;
        }
        v.edgeFrames=1;v.pressed=true;return BevelleRailInput::Press;
    }
    if(bevelleRailGuarded(f.worker)) {
        // The native guard rejects Confirm in the wrong phase every frame and
        // takes it once the wanted phase arrives, so hold for the whole region.
        // The lower rail accepts only early in the region; the hub press sets
        // the phase found there.
        if(v.pressed) return BevelleRailInput::Hold;
        v.pressed=true;return BevelleRailInput::Press;
    }
    if(f.accepted || f.phase!=wanted) {v.edgeFrames=0;return BevelleRailInput::None;}
    // Unguarded: act only on an observed edge into the wanted phase. A phase
    // already live at region entry may be about to flip; wait for the next one.
    if(!v.edgeFrames) {
        if(f.lowerPhase<0) {if(v.wantedAge) return BevelleRailInput::None;}
        // Hub with a lower-rail turn ahead. The arrow cyclers freeze at the hub
        // press and resume on a fixed ride, so the lower phase on arrival
        // follows its value at the press. The fork's live W48 to W50 ride
        // times (2026-11-18) all need value 1 at the press.
        else if(v.wantedAge>HubPressFrames || f.lowerPhase!=1 || v.lowerAge>LowerFreshFrames) return BevelleRailInput::None;
        v.edgeFrames=1;v.pressed=true;return BevelleRailInput::Press;
    }
    if(v.edgeFrames>=EdgeFrames) return BevelleRailInput::None;
    ++v.edgeFrames;return BevelleRailInput::Hold;
}
const wchar_t* bevelleRailCue(unsigned worker,unsigned objective) {
    const int wanted=bevelleRailWanted(worker,objective);
    if(wanted<0) return nullptr;
    switch(worker) {
    case 40: return L"Starting the rail pedestal.";
    case 41: case 42: return wanted==1?L"Turning toward the hub.":L"Turning back north on the upper rail.";
    case 43: return wanted==1?L"Turning toward the Bevelle Sphere source.":L"Turning toward the power recess.";
    case 45: case 46: case 47: return wanted==0?L"Choosing the lower dead-end platform.":wanted==2?L"Choosing the lower rail.":L"Choosing the upper rail.";
    case 48: return L"Turning toward the final ascending rail.";
    case 49: return L"Turning toward the Glyph Sphere platform.";
    case 50: return L"Turning toward the lower rail power recess platform.";
    default: return nullptr;
    }
}
void publishBevelleRailObjective(const BevelleRailObjective& objective) {published.publish(objective);}
bool readBevelleRailObjective(BevelleRailObjective& out) {return published.tryRead(out);}
bool BevelleRailReceipt::claim(const BevelleRailObjective& latest,unsigned currentEpoch,unsigned input) {
    if(!latest.intent || latest.epoch!=currentEpoch || (latest.epoch==epoch && latest.intent==intent)) return false;
    epoch=latest.epoch;intent=latest.intent;
    // Consume an outdated request even after the player releases the key.
    return latest.objective && latest.input==input;
}
bool bevelleRailDestination(unsigned objective,int node,int pedestal) {
    switch(objective) {
    case 30: return node==17 && pedestal==1;
    case 31: return node==22 && pedestal==3;
    case 32: return node==35 && pedestal==4;
    case 33: return node==53 && pedestal==10;
    case 34: case 35: case 36: return node==58 && pedestal==12;
    case 13: return node==65 || pedestal==16;
    case 16: case 37:
        return (node==64 && (pedestal==14 || pedestal==15)) ||
            (pedestal==16 && node>=64 && node<=69) || (pedestal==17 && node==69);
    default: return false;
    }
}
}
