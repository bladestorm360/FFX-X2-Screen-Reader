// Bevelle rail auto turn decisions from observed native facts only.
#include "../bevelle_rail.hpp"
#include <string_view>
#include <cstdio>
#include <cwchar>
#include <vector>
using namespace ffx;
namespace {
int failures=0,checks=0;
void check(bool ok,const char* name) {++checks;if(!ok) {++failures;std::printf("FAIL: %s\n",name);}}
BevelleRailFrame frame(unsigned worker,unsigned objective,int phase,bool accepted=false,unsigned revision=7) {
    BevelleRailFrame f;f.worker=worker;f.objective=objective;f.phase=phase;f.accepted=accepted;f.inputRevision=revision;return f;
}
std::vector<BevelleRailInput> run(const std::vector<BevelleRailFrame>& frames) {
    BevelleRailVisit visit;std::vector<BevelleRailInput> out;
    for(const auto& f:frames) out.push_back(bevelleRailDecide(visit,f));
    return out;
}
constexpr auto None=BevelleRailInput::None,Hold=BevelleRailInput::Hold,Press=BevelleRailInput::Press;
void wantedTable() {
    check(bevelleRailWanted(40,13)==1 && bevelleRailWanted(40,30)==1,"W40 starts the rail for rides and the upper platform call");
    check(bevelleRailWanted(43,30)==1 && bevelleRailWanted(43,31)==2,"W43 turns west for W30 and east for W31");
    check(bevelleRailWanted(45,32)==0 && bevelleRailWanted(46,33)==2 && bevelleRailWanted(47,31)==3,"hub chooses dead end, lower and upper rail");
    check(bevelleRailWanted(42,30)==0 && bevelleRailWanted(42,33)==1,"W42 U-turns north for the upper rail and climbs for the lower rail");
    check(bevelleRailWanted(44,33)<0,"W44 U-turn is never needed");
    check(bevelleRailWanted(48,16)==1 && bevelleRailWanted(49,33)==1 && bevelleRailWanted(50,35)==1,"lower rail junctions turn toward their objectives");
    check(bevelleRailPhaseBinding(45)==0x0c00000e && bevelleRailPhaseBinding(41)==0x0c00000b && bevelleRailPhaseBinding(50)==0x0c000011,"phase bindings");
}
BevelleRailFrame startPrompt(bool accepted=false) {auto f=frame(40,30,-1,accepted);f.message=f.promptOwned=true;return f;}
void startJunction() {
    const auto out=run({startPrompt(),startPrompt(),startPrompt(true)});
    check(out[0]==Press && out[1]==Hold && out[2]==None,"W40 presses once, holds until the start flag accepts, then releases");
    // Region entry comes a frame before the prompt; an edge there is lost.
    const auto retired=run({startPrompt(),frame(40,30,-1)});
    check(retired.back()==None,"a closed start prompt immediately ends the hold");
    const auto early=run({frame(40,30,-1),frame(40,30,-1),startPrompt(),startPrompt()});
    check(early[0]==None && early[1]==None && early[2]==Press && early[3]==Hold,"W40 presses only once its own prompt is visible");
    check(run({frame(40,0,-1)})[0]==None,"W40 is left alone when the step does not need the rail");
}
void guardedJunction() {
    const auto out=run({frame(48,16,0),frame(48,16,0),frame(48,16,1)});
    check(out[0]==Press && out[1]==Hold && out[2]==Hold,"guarded junction holds Confirm for the whole region");
    check(run({frame(48,33,1)})[0]==None,"guarded junction not on the route is let pass");
}
void unguardedJunction() {
    // Wanted phase already live at region entry: may flip under the input.
    auto out=run({frame(43,30,1),frame(43,30,1),frame(43,30,1)});
    check(out[0]==None && out[1]==None && out[2]==None,"unguarded junction ignores a phase already live at entry");
    // Observed edge into the wanted phase: press, then hold a bounded number of frames.
    out=run({frame(43,30,2),frame(43,30,1),frame(43,30,1),frame(43,30,1),frame(43,30,1),frame(43,30,1)});
    check(out[0]==None && out[1]==Press && out[2]==Hold && out[3]==Hold && out[4]==Hold && out[5]==None,"unguarded junction confirms only on the observed phase edge");
    out=run({frame(43,30,2),frame(43,30,1),frame(43,30,2)});
    check(out[1]==Press && out[2]==None,"unguarded junction releases when the phase moves on");
    out=run({frame(43,30,2),frame(43,30,1),frame(43,30,1,true)});
    check(out[1]==Press && out[2]==None,"unguarded junction releases once the turn is accepted");
}
// Hub W46 heading for W49 (objective 33): hub phase 2 is wanted, and the
// W49 value at the press must be 1.
BevelleRailFrame hub(int phase,int lower) {auto f=frame(46,33,phase);f.lowerPhase=lower;return f;}
// The hub edge comes at frame `edgeAt` and the lower value changes from 0 to 1
// at frame `lowerAt` (at least 1). Returns the first press frame, or -1.
int hubPress(unsigned edgeAt,unsigned lowerAt) {
    std::vector<BevelleRailFrame> in;
    for(unsigned i=0;i<20;++i) in.push_back(hub(i>=edgeAt?2:0,i>=lowerAt?1:0));
    const auto out=run(in);
    for(unsigned i=0;i<out.size();++i) if(out[i]==Press) return static_cast<int>(i);
    return -1;
}
void hubDeparture() {
    std::vector<BevelleRailFrame> in{hub(0,1),hub(2,0)};
    for(int i=0;i<10;++i) in.push_back(hub(2,0));
    bool waited=true;for(const auto input:run(in)) waited=waited && input==None;
    check(waited,"hub waits while the lower junction value is 0");
    check(hubPress(2,1)==2,"hub presses on its edge while the lower value is fresh 1");
    check(hubPress(2,4)==4,"hub presses when the lower value turns 1 inside the hub window");
    check(hubPress(3,4)==4 && hubPress(3,10)==10 && hubPress(3,11)<0,"hub does not press past hub phase frame 7");
    check(hubPress(11,2)==11 && hubPress(12,2)<0,"hub does not press once the lower value is more than 9 frames old");
    // Lower value 1 already live at entry has an unknown age.
    in={hub(0,1),hub(2,1),hub(2,1)};
    const auto out=run(in);
    check(out[1]==None && out[2]==None,"hub ignores a lower value already live at entry");
    auto a=frame(46,30,0),b=frame(46,30,3);
    check(run({a,b})[1]==Press,"upper rail departure keeps the hub edge rule");
}
void manualCancel() {
    auto out=run({frame(48,16,0),frame(48,16,0,false,8),frame(48,16,1,false,8)});
    check(out[0]==Press && out[1]==None && out[2]==None,"manual input in the region cancels Confirm for the visit");
    out=run({frame(48,16,0,false,8),frame(49,33,0,false,8)});
    check(out[1]==Press,"a new region visit re-arms after a manual cancel");
}
void foreignText() {
    auto f=frame(48,16,1);f.message=true;f.promptOwned=false;
    check(run({f})[0]==None,"unrelated text window never receives Confirm");
    f=frame(40,30,-1);f.message=true;f.promptOwned=false;
    check(run({f})[0]==None,"start junction ignores a foreign window");
    f.promptOwned=true;
    check(run({f})[0]==Press,"start junction confirms its own verified prompt");
    auto a=frame(46,33,0),b=frame(46,33,2);b.message=true;b.promptOwned=true;
    check(run({a,b})[1]==Press,"hub confirms the lower rail on its own prompt edge");
}
void cues() {
    check(std::wstring_view(bevelleRailCue(43,31))==L"Turning toward the power recess.","W43 cue names the power recess");
    check(std::wstring_view(bevelleRailCue(43,31,2)).find(L"Virage")==0,
        "automatic turn cues use the selected game language");
    check(!bevelleRailCue(44,33),"no cue for a junction the mod leaves alone");
}
void objectiveHandoff() {
    BevelleRailObjective in{0x1234,5,9,33,7,4,2},out;
    BevelleRailReceipt visit;
    check(!visit.claim(in,5,8) && !visit.claim(in,5,7),"input invalidates the whole request, including later junctions");
    ++in.intent;
    check(!visit.claim(in,6,7) && visit.claim(in,5,7) && !visit.claim(in,5,7),
        "only a fresh, mode-matched path command can arm a ride");
    publishBevelleRailObjective(in);
    check(readBevelleRailObjective(out) && out.chunk==0x1234 && out.epoch==5 && out.serial==9 && out.objective==33,"objective handoff keeps chunk, epoch, serial and worker");
    publishBevelleRailObjective({});
    check(readBevelleRailObjective(out) && out.objective==0,"cleared objective turns nothing");
    setBevelleRailAutoActive(true);check(bevelleRailAutoActive(),"auto active flag set");
    setBevelleRailAutoActive(false);check(!bevelleRailAutoActive(),"auto active flag cleared");
}
}
int main() {
    check(bevelleRailDestination(33,53,10) && !bevelleRailDestination(33,58,12),
        "only the intended native landing ends the rail request");
    wantedTable();startJunction();guardedJunction();unguardedJunction();hubDeparture();manualCancel();foreignText();cues();objectiveHandoff();
    if(failures) {std::printf("FAIL: %d of %d Bevelle rail checks\n",failures,checks);return 1;}
    std::printf("PASS: Bevelle rail start, guarded and unguarded junctions, observed phase edges, hub departure, manual cancel, foreign text and objective handoff (%d checks).\n",checks);
    return 0;
}
