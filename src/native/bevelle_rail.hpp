#pragma once
// Bevelle rail auto turn (bvyt1100). The puzzle guide publishes the worker
// that the current step heads for. The game thread then holds Confirm only
// while the pedestal is in an enabled junction region and the live arrow
// phase is the one that step needs. No timing predicts a phase.
#include <cstdint>
#include <string>
namespace ffx {
// bevelle_rail_plan.cpp: no game access, shared with the fixtures.
// Phase wanted at junction `worker` for objective worker `objective`;
// -1 lets the junction pass. W40 returns 1 for one Confirm press.
int bevelleRailWanted(unsigned worker,unsigned objective);
// Binding that holds the arrow phase read by junction `worker`, or 0.
unsigned bevelleRailPhaseBinding(unsigned worker);
// Guarded junctions reject Confirm in the wrong phase, so Confirm may be held
// for the whole region. Unguarded ones take the phase of the first held frame.
bool bevelleRailGuarded(unsigned worker);
// Junctions whose native prompt window waits for Confirm.
bool bevelleRailPrompted(unsigned worker);
enum class BevelleRailInput {None,Hold,Press};
constexpr unsigned BevelleRailUnseen=1000;
// One junction region visit. Reset when the region or the objective changes.
struct BevelleRailVisit {
    unsigned worker=0,objective=0,inputRevision=0;
    int lastPhase=-1000;
    unsigned edgeFrames=0; // Frames observed since the phase edge into the wanted phase.
    // Frames since the observed edge into the wanted phase and since the
    // observed change of lowerPhase. BevelleRailUnseen until one is observed.
    int lowerLast=-1000;
    unsigned wantedAge=BevelleRailUnseen,lowerAge=BevelleRailUnseen;
    bool pressed=false,cancelled=false,announced=false;
};
struct BevelleRailFrame {
    unsigned worker=0,objective=0,inputRevision=0;
    int phase=-1;
    // At a hub: value of the lower-rail junction this objective turns at, or -1.
    int lowerPhase=-1;
    bool accepted=false;
    // A text window is visible; promptOwned when it is this junction's
    // verified native prompt. Confirm never pages any other text.
    bool message=false,promptOwned=false;
};
// Decide this frame's Confirm input from observed native facts only.
BevelleRailInput bevelleRailDecide(BevelleRailVisit&,const BevelleRailFrame&);
// Static cue for a junction the mod turns, spoken once per region visit.
std::wstring bevelleRailCue(unsigned worker,unsigned objective);
// Guide thread writes, game thread reads. The objective is valid only for
// the same generation, script chunk and allocation serial.
struct BevelleRailObjective {uintptr_t chunk=0;unsigned epoch=0,serial=0,objective=0;};
void publishBevelleRailObjective(const BevelleRailObjective&);
void clearBevelleRailObjective();
bool readBevelleRailObjective(BevelleRailObjective&);
// Auto walk is on and the game thread can turn the rail now. Set by the game thread.
bool bevelleRailAutoActive();
void setBevelleRailAutoActive(bool);
// bevelle_rail.cpp: game thread.
void installBevelleRail();
void updateBevelleRail(); // Once per field input frame, after pedestal input.

}
