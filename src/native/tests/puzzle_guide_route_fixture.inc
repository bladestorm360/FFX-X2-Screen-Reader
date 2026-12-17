// Cloister route guide fixtures. Each walk replays the trial script variables
// in the order the original event scripts write them, then asks for the
// expected step (Shift+F11). A stage expecting 0 proves the guide reports an
// unidentified step instead of guessing past an unchecked action.
namespace {
struct GuideWrite {unsigned low;int value;unsigned element=0;unsigned high=1;};
struct GuideStage {const char* action;std::vector<GuideWrite> writes;int expected;};
const PuzzleRoute& guideRoute(const char* script) {
    for(const auto& route:puzzleRoutes) if(!std::strcmp(route.script,script)) return route;
    check(false,"guide route exists");std::abort();
}
void loadGuideRoute(const char* script,const std::vector<GuideStage>& stages) {
    const auto trial=std::find_if(std::begin(trialUtilities),std::end(trialUtilities),[&](const TrialUtility& t){return !std::strcmp(t.script,script);});
    check(trial!=std::end(trialUtilities),"guide trial exists");
    load(*trial,trial->collect);resetOwnedPuzzleGuide();
    for(const auto& step:guideRoute(script).steps) if(step.check && step.done.low) {
        declaration(step.done.low,step.done.high);
        if(step.also.low) declaration(step.also.low,step.also.high);
    }
    if(!std::strcmp(script,"klyt1000")) for(const auto key:nav::kilikaProgress) declaration(key,1);
    if(!std::strcmp(script,"djyt0600")) for(const auto key:nav::djoseProgress) declaration(key,1);
    for(const auto& stage:stages) for(const auto& write:stage.writes) declaration(write.low,write.high);
    put(chunk,0x402,static_cast<uint16_t>(declarations.size()));
    utility_fixture_resources::prepareUtilityResources(ptr(chunk),chunk.data(),chunk.size());
}
void expectGuide(const char* script,const char* action,int expected) {
    const auto text=fixturePuzzleGuideSync(OwnedGuideAction::Expected);
    const bool ok=expected?text.find(L"Step "+std::to_wstring(expected)+L" of")!=std::wstring::npos:
        text.find(L"does not identify an exact puzzle step")!=std::wstring::npos;
    if(!ok) std::fprintf(stderr,"%s after %s expected step %d: %ls\n",script,action,expected,text.c_str());
    check(ok,"guide expected step follows native trial state");
}
void walkGuideRoute(const char* script,const std::vector<GuideStage>& stages) {
    loadGuideRoute(script,stages);
    for(const auto& stage:stages) {
        for(const auto& write:stage.writes) setValue(write.low,write.high,write.value,write.element);
        expectGuide(script,stage.action,stage.expected);
    }
    resetOwnedPuzzleGuide();
}
bool guideSays(OwnedGuideAction action,const wchar_t* expected,const char* reason);
void djoseGuideRouteFixture() {
    // djyt0600: 0x94 carried sphere (1 Djose, 3 charged, 10 Destruction);
    // 0x95/0x96 entry, 0x97/0x98 door, 0x99/0x9a charging, 0x9b charged
    // door (worker 54) and 0x9c left circuit (worker 55) recess sockets;
    // 0x9d/0x9e pedestal sockets (east face toward the charging wall, west
    // face toward the reset tile); 0x9f Destruction Sphere recess (worker 62);
    // 0x28e door opened; 0xa1 charger (1 powered, 2 sticky once the pedestal
    // sphere is charged); 0xd9 pedestal in gap, cleared by reset tile 67 only
    // while 0x9b is not 3; 0xda gap switch; 0xdb lift circuit; 0xe5 hidden
    // glyph (1 revealed, 2 touched); 0xde-0xe1 upper pedestals; 0xe3 all five
    // pushed (1) then sphere set (2). The entry state is the script's own
    // initial values, and every stage writes only what the original action
    // writes: no stage fakes a flag to reach the next step.
    walkGuideRoute("djyt0600",{
        {"entry",{{0x0c000095,1},{0x0c000096,1},{0x0c00009b,1},{0x0c00009c,1},{0x0c00009d,1},{0x0c00009f,10}},1},
        {"take entry sphere 1",{{0x0c000094,1},{0x0c000095,0}},2},
        {"insert door recess 1",{{0x0c000097,1},{0x0c000094,0}},3},
        {"take entry sphere 2",{{0x0c000094,1},{0x0c000096,0}},4},
        {"insert door recess 2 opens door",{{0x0c000098,1},{0x0c000094,0},{0x0000028e,1}},5},
        {"take charged-door recess sphere",{{0x0c000094,1},{0x0c00009b,0}},6},
        {"insert charging recess 1",{{0x0c000099,1},{0x0c000094,0}},7},
        {"take left circuit sphere",{{0x0c000094,1},{0x0c00009c,0}},8},
        {"insert charging recess 2 powers charger",{{0x0c00009a,1},{0x0c000094,0},{0x0c0000a1,1}},9},
        // 879e0e5: step 10 (reset tile) is checked by the lower pedestal
        // position; this fixture has no pedestal worker, so it stays on 10.
        // The charged door recess (0x9b=3) stays set until step 19 and
        // recovers the route.
        {"push loaded pedestal under charger",{{0x0c00009d,3},{0x0c0000a1,2}},10},
        {"reset tile returns pedestal",{{0x0c0000d9,0}},10},
        {"take charged sphere from east face",{{0x0c000094,3},{0x0c00009d,0}},10},
        {"insert charged door recess",{{0x0c00009b,3},{0x0c000094,0}},13},
        {"take charging recess 1",{{0x0c000094,1},{0x0c000099,0}},14},
        {"insert west pedestal socket",{{0x0c00009e,1},{0x0c000094,0}},15},
        {"take charging recess 2",{{0x0c000094,1},{0x0c00009a,0}},16},
        {"insert east pedestal socket",{{0x0c00009d,1},{0x0c000094,0}},17},
        {"push pedestal into gap",{{0x0c0000d9,1}},18},
        {"press gap switch",{{0x0c0000da,1}},19},
        {"take charged door sphere",{{0x0c000094,3},{0x0c00009b,0}},20},
        {"insert left circuit",{{0x0c00009c,3},{0x0c000094,0}},21},
        {"reset tile clears gap once door recess is empty",{{0x0c0000d9,0}},22},
        {"take east pedestal sphere",{{0x0c000094,1},{0x0c00009d,0}},23},
        {"insert entry recess 1",{{0x0c000095,1},{0x0c000094,0}},24},
        {"take west pedestal sphere",{{0x0c000094,1},{0x0c00009e,0}},25},
        {"insert entry recess 2 completes lift circuit",{{0x0c000096,1},{0x0c000094,0},{0x0c0000db,1},{0x0c0000e5,1}},26},
        {"touch hidden glyph",{{0x0c0000e5,2}},27},
        // 879e0e5: the player is still below, so the central lift (28) shows.
        {"take Destruction Sphere",{{0x0c000094,10},{0x0c00009f,0}},28},
        {"push upper pedestal 1",{{0x0c0000de,1}},30},
        {"push upper pedestals 2 to 4",{{0x0c0000df,1},{0x0c0000e0,1},{0x0c0000e1,1}},33},
        {"push upper pedestal 5",{{0x0c0000e3,1}},34},
        {"insert Destruction Sphere",{{0x0c000094,0},{0x0c0000e3,2}},35},
        {"open Destruction treasure",{{0x01000a70,4}},36},
    });
    // Durable checkpoints recover the route when the guide starts late.
    walkGuideRoute("djyt0600",{{"late start after hidden glyph",{{0x0000028e,1},{0x0c000095,1},{0x0c000096,1},{0x0c00009c,3},{0x0c00009f,10},
        {0x0c0000a1,2},{0x0c0000da,1},{0x0c0000db,1},{0x0c0000e5,2}},27}});
    walkGuideRoute("djyt0600",{{"late start after door",{{0x0000028e,1},{0x0c00009c,1},{0x0c00009d,1},{0x0c00009f,10},{0x0c000094,1}},6}});
    // The treasure flag is permanent save data, but the room resets on each
    // entry. A collected treasure must not skip the room steps.
    walkGuideRoute("djyt0600",{{"room reset after treasure",{{0x0c000095,1},{0x0c000096,1},{0x0c00009b,1},{0x0c00009c,1},{0x0c00009d,1},{0x0c00009f,10},{0x01000a70,4}},1}});
    walkGuideRoute("djyt0600",{{"late start after treasure",{{0x0000028e,1},{0x0c0000de,1},{0x0c0000e3,2},{0x01000a70,4}},36}});
    // In game the spheres from the charging wall went back into the same wall
    // recesses. Only a pedestal socket insert finishes steps 14 and 16.
    walkGuideRoute("djyt0600",{
        {"entry",{{0x0c000095,1},{0x0c000096,1},{0x0c00009b,1},{0x0c00009c,1},{0x0c00009d,1},{0x0c00009f,10}},1},
        {"take entry sphere 1",{{0x0c000094,1},{0x0c000095,0}},2},
        {"insert door recess 1",{{0x0c000097,1},{0x0c000094,0}},3},
        {"take entry sphere 2",{{0x0c000094,1},{0x0c000096,0}},4},
        {"insert door recess 2 opens door",{{0x0c000098,1},{0x0c000094,0},{0x0000028e,1}},5},
        {"take charged-door recess sphere",{{0x0c000094,1},{0x0c00009b,0}},6},
        {"insert charging recess 1",{{0x0c000099,1},{0x0c000094,0}},7},
        {"take left circuit sphere",{{0x0c000094,1},{0x0c00009c,0}},8},
        {"insert charging recess 2 powers charger",{{0x0c00009a,1},{0x0c000094,0},{0x0c0000a1,1}},9},
        {"push loaded pedestal under charger",{{0x0c00009d,3},{0x0c0000a1,2}},10},
        {"take charged sphere",{{0x0c000094,3},{0x0c00009d,0}},10},
        {"insert charged door recess",{{0x0c00009b,3},{0x0c000094,0}},13},
        {"take charging recess 1",{{0x0c000094,1},{0x0c000099,0}},14},
        {"put it back in charging recess 1",{{0x0c000099,1},{0x0c000094,0}},14},
        {"take charging recess 1 again",{{0x0c000094,1},{0x0c000099,0}},14},
        {"insert west pedestal socket",{{0x0c00009e,1},{0x0c000094,0}},15},
        {"take charging recess 2",{{0x0c000094,1},{0x0c00009a,0}},16},
        {"put it back in charging recess 2",{{0x0c00009a,1},{0x0c000094,0}},16},
        {"take charging recess 2 again",{{0x0c000094,1},{0x0c00009a,0}},16},
        {"insert east pedestal socket",{{0x0c00009d,1},{0x0c000094,0}},17},
    });
    // Upper pedestal 1 (0xde) is never cleared, so it is a checkpoint after the
    // unseen lift ride. Pedestals pushed out of order do not skip the first one.
    walkGuideRoute("djyt0600",{
        // 879e0e5: the player is still below, so the central lift (28) shows.
        {"carry the Destruction Sphere upstairs",{{0x0000028e,1},{0x0c0000db,1},{0x0c0000e5,2},{0x0c000094,10},{0x0c00009f,0}},28},
        {"push upper pedestal 3 first",{{0x0c0000e0,1}},28},
        {"push upper pedestal 1",{{0x0c0000de,1}},30},
        {"push upper pedestal 2",{{0x0c0000df,1}},32},
    });
    loadGuideRoute("djyt0600",{{"gap filled",{{0x0c0000d9,1}},18}});
    setValue(0x0c0000d9,1,1);fixtureGuideWorkers={{61,1},{68,0x20}};
    Entity entry;entry.worker=-1;entry.viaForWorker=0;entry.position={0,-18,74.6};
    entry.name=L"Gap switch via pedestal. Hold north to cross, then request the path again";
    fixtureGuideEntities={entry};fixtureGuideMesh.openPlane=true;fixtureGuidePlayer={0,-18,74};
    expectGuide("djyt0600","gap filled",18);
    guideSays(OwnedGuideAction::Path,entry.name.c_str(),"step 18 guides to the native crossing before the switch");
    fixtureGuidePlayer=entry.position;
    guideSays(OwnedGuideAction::Path,entry.name.c_str(),"standing at the crossing retains the handoff instruction");
    auto landed=entry;landed.worker=0;landed.viaForWorker=-1;landed.name=L"Gap switch";landed.position={0,-19.5,180};
    fixtureGuideEntities={landed};fixtureGuidePlayer={0,-18,162.9};
    guideSays(OwnedGuideAction::Path,L"Interact with the puzzle control.","after landing the gap switch is an interaction, not a ride");
    fixtureGuideEntities={entry};fixtureGuidePlayer=entry.position;
    {
        const bool previous=fixtureNativeOwner;fixtureNativeOwner=false;
        auto requested=entry;requested.worker=61;requested.viaForWorker=-1;
        const auto explicitPath=puzzleTargetPathOwned(*fixtureGuideScene,fixtureGuideMesh,{entry},requested,L"",0,0);
        fixtureNativeOwner=previous;
        check(explicitPath.find(entry.name)!=explicitPath.npos,"direct puzzle route uses the same physical boarding region");
    }
    fixtureGuideEntities.clear();fixtureGuideWorkers.clear();fixtureGuideMesh={};fixtureGuidePlayer={};resetOwnedPuzzleGuide();
    // Live Djose 2026-11-24: the central lift step walked to worker 63, a
    // camera hint at the back door, and nothing moved. The lift is the lower
    // pedestal (W1); the guide routes to its north edge and says to stand still.
    loadGuideRoute("djyt0600",{{"lift circuit on",{{0x0000028e,1},{0x0c0000db,1},{0x0c0000e5,2},{0x0c000094,10},{0x0c00009f,0}},28}});
    for(const auto& write:std::vector<GuideWrite>{{0x0000028e,1},{0x0c0000db,1},{0x0c0000e5,2},{0x0c000094,10},{0x0c00009f,0}}) setValue(write.low,write.high,write.value,write.element);
    fixtureGuidePlaced={{1,{0,-18,50}}};fixtureGuideMesh=Mesh{};fixtureGuideMesh.openPlane=true;fixtureGuideMesh.fixedHeight=true;fixtureGuideMesh.planeY=-18;
    fixtureGuidePlayer={0,-18,20};expectGuide("djyt0600","lift circuit on",28);
    guideSays(OwnedGuideAction::Path,L". Stand still on the pedestal. It rises to the upper floor.","lift route leads onto the lower pedestal");
    fixtureGuidePlayer={0,-18,56.6};
    guideSays(OwnedGuideAction::Path,L"Central lift: reached. Stand still on the pedestal. It rises to the upper floor.","lift target is the pedestal's north edge, not worker 63");
    fixtureGuidePlaced.clear();fixtureGuideMesh=Mesh{};fixtureGuidePlayer={};resetOwnedPuzzleGuide();
    // Taking from the wrong charging recess first does not count as step 13:
    // that step waits for recess 1 (0x99) to be emptied.
    walkGuideRoute("djyt0600",{
        {"start after the charged door recess",{{0x0000028e,1},{0x0c00009b,3},{0x0c000099,1},{0x0c00009a,1},{0x0c0000a1,2}},13},
        {"take charging recess 2 first",{{0x0c000094,1},{0x0c00009a,0}},13},
        {"put it back",{{0x0c00009a,1},{0x0c000094,0}},13},
        {"take charging recess 1",{{0x0c000094,1},{0x0c000099,0}},14},
    });
    // Removing a sphere from a checked socket never moves the guide backward.
    walkGuideRoute("djyt0600",{
        {"insert door recesses",{{0x0c000097,1},{0x0c000098,1},{0x0000028e,1}},5},
        {"take a door sphere back",{{0x0c000097,0},{0x0c000094,1}},6},
    });
}
bool guideSays(OwnedGuideAction action,const wchar_t* expected,const char* reason) {
    const auto text=fixturePuzzleGuideSync(action);const bool ok=text.find(expected)!=std::wstring::npos;
    if(!ok) std::fprintf(stderr,"%s: %ls\n",reason,text.c_str());
    check(ok,reason);return ok;
}
// Navigation asks from its own owner thread, not the native game thread.
std::wstring guidePedestalStep(const Entity& pedestal) {
    const bool previous=fixtureNativeOwner;fixtureNativeOwner=false;
    auto text=ownedGuidePedestalStep(*fixtureGuideScene,pedestal);fixtureNativeOwner=previous;return text;
}
// The reset tile row is listed inactive although stepping on it works.
bool guideTargetsTile(unsigned local) {
    static nav::Scene scene;scene=*fixtureGuideScene;scene.count=1;scene.workers[0]={};
    scene.workers[0].valid=true;scene.workers[0].part=0;scene.workers[0].local=local;
    Entity tile;tile.worker=0;tile.name=L"Pedestal reset tile";tile.inactive=true;
    const bool previous=fixtureNativeOwner;fixtureNativeOwner=false;
    const bool found=ownedGuideTargetsTile(scene,tile);fixtureNativeOwner=previous;return found;
}
double guidePedestalFace(const Entity& pedestal) {
    const bool previous=fixtureNativeOwner;fixtureNativeOwner=false;Point face{};
    const bool found=ownedGuidePedestalFace(*fixtureGuideScene,pedestal,face);fixtureNativeOwner=previous;return found?face.x:0;
}
// A guide step that puts a sphere in or takes one out of a pedestal routes
// to the pedestal's sphere recess, which stops at interaction range. The push
// position touches the pedestal and starts the native push.
double guidePedestalFaceZ(const Entity& pedestal) {
    const bool previous=fixtureNativeOwner;fixtureNativeOwner=false;Point face{};
    const bool found=ownedGuidePedestalFace(*fixtureGuideScene,pedestal,face);fixtureNativeOwner=previous;return found?face.z:0;
}
bool guidePedestalRecess(const Entity& pedestal) {
    const bool previous=fixtureNativeOwner;fixtureNativeOwner=false;Point face{};
    const bool found=ownedGuidePedestalFace(*fixtureGuideScene,pedestal,face);fixtureNativeOwner=previous;return found;
}
// The guide holds selection while a scene or an assisted push owns the player;
// completed steps can still advance expected progress. Manual F9 and
// F10 selection starts from the last exact step, and pedestal arrival text
// follows a selected step that is not a push.
void guideSelectionFixture() {
    const std::vector<GuideStage> stages={
        {"entry",{{0x0c000095,1},{0x0c000096,1},{0x0c00009b,1},{0x0c00009c,1},{0x0c00009d,1},{0x0c00009e,0},{0x0c00009f,10}},0},
        {"door",{{0x0c000097,1},{0x0c000098,1},{0x0000028e,1},{0x0c0000a1,1}},0}};
    loadGuideRoute("djyt0600",stages);
    for(const auto& write:stages[0].writes) setValue(write.low,write.high,write.value,write.element);
    setValue(0x0c000094,1,1);setValue(0x0c000095,1,0);setValue(0x0c000097,1,1);setValue(0x0c000094,1,0);
    setValue(0x0c000094,1,1);setValue(0x0c000096,1,0);
    guideSays(OwnedGuideAction::Expected,L"Step 4 of","Djose expected step before the door scene");
    guideSays(OwnedGuideAction::Next,L"Step 5 of","manual next starts from the last exact step");
    guideSays(OwnedGuideAction::Previous,L"Step 4 of","manual previous returns to the last exact step");
    // Door scene: the insert, then the scene resets the first door socket.
    fixtureGuideControl=false;
    setValue(0x0c000098,1,1);setValue(0x0c000094,1,0);setValue(0x0c000097,1,0);
    fixturePuzzleGuideSync(OwnedGuideAction::Completed);
    guideSays(OwnedGuideAction::Expected,L"Step 4 of","guide holds the last exact step during a scene");
    guideSays(OwnedGuideAction::Expected,L"Wait for the current scene or push to finish","guide says it is waiting during a scene");
    // Live Djose 2026-11-24: after an insert the game message stays open until
    // Enter, so the guide names the message instead of waiting on a scene.
    fixtureGuideMessage=true;
    guideSays(OwnedGuideAction::Expected,L"Press Enter to close the message, then ask again.","guide names the open message after an insert");
    fixtureGuideControl=true;
    guideSays(OwnedGuideAction::Expected,L"Press Enter to close the message, then ask again.","an open message holds the step while the player has control");
    fixtureGuideMessage=false;fixtureGuideControl=false;
    setValue(0x0000028e,1,1);fixtureGuideControl=true;
    fixturePuzzleGuideSync(OwnedGuideAction::Completed);
    guideSays(OwnedGuideAction::Step,L"Step 5 of","manual selection follows the guide once the scene ends");
    // Charge the sphere; an assisted push in progress holds selection too.
    const auto act=[](std::initializer_list<GuideWrite> writes) {for(const auto& w:writes) setValue(w.low,w.high,w.value,w.element);fixturePuzzleGuideSync(OwnedGuideAction::Completed);};
    act({{0x0c000094,1},{0x0c00009b,0}});act({{0x0c000099,1},{0x0c000094,0}});
    act({{0x0c000094,1},{0x0c00009c,0}});act({{0x0c00009a,1},{0x0c000094,0},{0x0c0000a1,1}});
    guideSays(OwnedGuideAction::Expected,L"Step 9 of","Djose expected step before the charger push");
    fixtureGuidePedestal.armed=fixtureGuidePedestal.held=true;
    setValue(0x0c0000a1,1,2);
    guideSays(OwnedGuideAction::Expected,L"Step 10 of","completed charger push advances expected progress while held");
    guideSays(OwnedGuideAction::Step,L"Step 9 of","held push keeps manual selection on the push step");
    fixtureGuidePedestal={};
    // djoseWitness tracks the reset tile by the lower pedestal's position; with no
    // pedestal worker in this scene the guide stays on the reset tile.
    guideSays(OwnedGuideAction::Expected,L"Step 10 of","guide reaches the reset tile after the push");
    guideSays(OwnedGuideAction::Next,L"Step 11 of","manual next from the reset tile");
    Entity pedestal;configurePedestalTarget(pedestal,"djyt0600",1);
    const auto text=guidePedestalStep(pedestal);
    if(text.find(L"Guide step 11: Stand centred on the east face")!=0) std::fprintf(stderr,"pedestal arrival: %ls\n",text.c_str());
    check(text.find(L"Guide step 11: Stand centred on the east face")==0,"pedestal arrival follows the selected sphere step");
    // W15 owns the east socket (0x9d), which holds the charged sphere.
    setValue(0x0c00009d,1,3);fixturePuzzleGuideSync(OwnedGuideAction::Completed);
    check(guidePedestalFace(pedestal)==1,"take step routes to the east socket face");
    setValue(0x0c00009d,1,0);setValue(0x0c00009e,1,1);fixturePuzzleGuideSync(OwnedGuideAction::Completed);
    check(guidePedestalFace(pedestal)==-1,"take step routes to the loaded west socket face");
    guideSays(OwnedGuideAction::Previous,L"Step 10 of","manual previous to the reset tile");
    check(guideTargetsTile(67),"selected reset tile step lets auto walk reach the tile");
    check(!guideTargetsTile(61),"selected reset tile step does not touch other controls");
    guideSays(OwnedGuideAction::Previous,L"Step 9 of","manual previous to the push step");
    check(guidePedestalStep(pedestal).empty(),"pedestal arrival keeps push text for a push step");
    check(!guideTargetsTile(67),"reset tile stays as captured when the step is not the tile");
    resetOwnedPuzzleGuide();
}
void besaidGuideRouteFixture() {
    // bsyt0100: 0xac carried sphere (1 Besaid, 2 Glyph, 3 Destruction);
    // 0xb0 Glyph source (w39), 0xb4 door recess (w40, w41), 0xb8 hidden
    // recess (w42), 0xbc Destruction source (w43), 0xc0 Besaid recess (w46)
    // and 0xcc pedestal socket (w44). The one-shot flags are 0xec entry
    // glyph, 0xd4 door glyph, 0xd8 door insert, 0xdc hidden insert, 0xe0
    // pedestal insert, 0xe4 wall symbols and 0xe8 Destruction insert.
    walkGuideRoute("bsyt0100",{
        {"enter the trial",{{0x5c0000b0,2},{0x5c0000bc,3},{0x5c0000c0,1}},1},
        {"touch entry glyph",{{0x5c0000ec,1}},2},
        {"touch door glyph",{{0x5c0000d4,1}},3},
        {"take Glyph Sphere",{{0x5c0000ac,2},{0x5c0000b0,0}},4},
        {"insert door recess",{{0x5c0000ac,0},{0x5c0000b4,2},{0x5c0000d8,1}},5},
        {"retrieve Glyph from door recess",{{0x5c0000ac,2},{0x5c0000b4,0}},6},
        {"insert hidden recess",{{0x5c0000ac,0},{0x5c0000b8,2},{0x5c0000dc,1}},7},
        {"touch wall symbols",{{0x5c0000e4,1}},8},
        {"take Besaid Sphere",{{0x5c0000ac,1},{0x5c0000c0,0}},9},
        {"insert pedestal",{{0x5c0000e0,1},{0x5c0000ac,0},{0x5c0000cc,1}},10},
        {"take Destruction Sphere",{{0x5c0000ac,3},{0x5c0000bc,0}},11},
        {"insert Destruction in Besaid recess",{{0x5c0000ac,0},{0x5c0000c0,3},{0x5c0000e8,1}},12},
        {"open Destruction treasure",{{0x01000a70,1}},13},
    });
    walkGuideRoute("bsyt0100",{{"late start after treasure",{{0x5c0000ec,1},{0x5c0000e8,1},{0x01000a70,1}},13}});
    // The treasure flag is permanent save data, but the room resets on each
    // entry. A collected treasure must not skip the room steps.
    walkGuideRoute("bsyt0100",{{"room reset after treasure",{{0x5c0000b0,2},{0x5c0000bc,3},{0x5c0000c0,1},{0x01000a70,1}},1}});
    // w44 writes 0xac=1 and 0xcc=0 when the Besaid Sphere is taken back out
    // of the pedestal, and 0xac=0 and 0xcc=1 when it is put back.
    walkGuideRoute("bsyt0100",{
        {"enter after the wall symbols",{{0x5c0000ec,1},{0x5c0000d4,1},{0x5c0000d8,1},{0x5c0000dc,1},{0x5c0000e4,1},{0x5c0000ac,1},{0x5c0000c0,0}},9},
        {"insert pedestal",{{0x5c0000e0,1},{0x5c0000ac,0},{0x5c0000cc,1}},10},
        {"take back and put back pedestal sphere",{{0x5c0000ac,1},{0x5c0000cc,0},{0x5c0000ac,0},{0x5c0000cc,1}},10},
    });
}
void kilikaGuideRouteFixture() {
    // klyt1000: 0x5b carried sphere (1-3 Kilika, 4 Glyph, 6 Destruction);
    // 0x59/0x5a/0x5c/0x5d/0x5e/0x5f/0x61/0x62 recess sockets; 0x5d becomes 5
    // when the wall glyph is exposed and 0 when it is touched; 0x64 pedestal
    // on the floor depression; 0x63 reaches 3 when the antechamber door
    // sphere is removed.
    walkGuideRoute("klyt1000",{
        {"entry",{{0x0c000058,1},{0x0c00005a,4},{0x0c00005f,2},{0x0c000060,6},{0x0c000061,3}},1},
        {"take entry sphere",{{0x0c00005b,1},{0x0c000058,0}},2},
        {"insert entry door recess",{{0x0c000059,1},{0x0c00005b,0}},3},
        {"remove entry door sphere",{{0x0c00005b,1},{0x0c000059,0},{0x0c000063,1}},4},
        {"insert wall glyph recess",{{0x0c00005d,1},{0x0c00005b,0}},5},
        {"remove wall glyph sphere",{{0x0c00005b,1},{0x0c00005d,5}},6},
        {"store in storage recess 2",{{0x0c00005e,1},{0x0c00005b,0}},7},
        {"touch exposed glyph",{{0x0c00005d,0}},8},
        {"take Glyph Sphere",{{0x0c00005b,4},{0x0c00005a,0}},9},
        {"store Glyph in storage recess 1",{{0x0c00005c,4},{0x0c00005b,0}},10},
        {"take fire chamber sphere",{{0x0c00005b,2},{0x0c00005f,0}},11},
        {"insert pedestal",{{0x0c00005a,2},{0x0c00005b,0}},12},
        {"retrieve Glyph Sphere",{{0x0c00005b,4},{0x0c00005c,0}},13},
        {"insert Glyph in fire chamber recess",{{0x0c00005f,4},{0x0c00005b,0}},14},
        {"push pedestal onto depression",{{0x0c000064,1}},16},
        {"take lower recess sphere",{{0x0c00005b,3},{0x0c000061,0}},17},
        {"insert antechamber door recess",{{0x0c000062,3},{0x0c00005b,0}},18},
        {"take Destruction Sphere",{{0x0c00005b,6},{0x0c000060,0}},19},
        {"insert Destruction in lower recess",{{0x0c000061,6},{0x0c00005b,0}},20},
        {"open Destruction treasure",{{0x01000a70,2}},21},
        {"remove antechamber door sphere",{{0x0c000062,0},{0x0c00005b,3},{0x0c000063,3}},22},
    });
    // A sphere put back in its source recess (0x58 refilled, hand 0x5b
    // empty) asks for the pickup again.
    walkGuideRoute("klyt1000",{
        {"entry",{{0x0c000058,1},{0x0c00005a,4},{0x0c00005f,2},{0x0c000060,6},{0x0c000061,3}},1},
        {"take entry sphere",{{0x0c00005b,1},{0x0c000058,0}},2},
        {"put entry sphere back",{{0x0c000058,1},{0x0c00005b,0}},1},
        {"take entry sphere again",{{0x0c00005b,1},{0x0c000058,0}},2},
    });
    {
        const std::vector<GuideStage> stages={
            {"entry",{{0x0c000058,1},{0x0c00005a,4},{0x0c00005f,2},{0x0c000060,6},{0x0c000061,3}},1},
            {"take entry sphere",{{0x0c00005b,1},{0x0c000058,0}},2},
            {"insert entry door recess",{{0x0c000059,1},{0x0c00005b,0}},3},
            {"remove entry door sphere",{{0x0c00005b,1},{0x0c000059,0},{0x0c000063,1}},4},
            {"insert wall glyph recess",{{0x0c00005d,1},{0x0c00005b,0}},5},
            {"remove wall glyph sphere",{{0x0c00005b,1},{0x0c00005d,5}},6},
            {"store in storage recess 2",{{0x0c00005e,1},{0x0c00005b,0}},7},
            {"touch exposed glyph",{{0x0c00005d,0}},8}};
        loadGuideRoute("klyt1000",stages);
        for(const auto& stage:stages) {for(const auto& w:stage.writes) setValue(w.low,w.high,w.value,w.element);expectGuide("klyt1000",stage.action,stage.expected);}
        Entity pedestal;configurePedestalTarget(pedestal,"klyt1000",6);
        check(guidePedestalRecess(pedestal),"Kilika take step at the pedestal routes to its sphere recess");
        const std::vector<GuideStage> later={
            {"take Glyph Sphere",{{0x0c00005b,4},{0x0c00005a,0}},9},
            {"store Glyph in storage recess 1",{{0x0c00005c,4},{0x0c00005b,0}},10},
            {"take fire chamber sphere",{{0x0c00005b,2},{0x0c00005f,0}},11}};
        for(const auto& stage:later) {for(const auto& w:stage.writes) setValue(w.low,w.high,w.value,w.element);expectGuide("klyt1000",stage.action,stage.expected);}
        check(guidePedestalRecess(pedestal),"Kilika insert step at the pedestal routes to its sphere recess");
        const std::vector<GuideStage> loaded={
            {"insert pedestal",{{0x0c00005a,2},{0x0c00005b,0}},12},
            {"retrieve Glyph Sphere",{{0x0c00005b,4},{0x0c00005c,0}},13},
            {"insert Glyph in fire chamber recess",{{0x0c00005f,4},{0x0c00005b,0}},14}};
        for(const auto& stage:loaded) {for(const auto& w:stage.writes) setValue(w.low,w.high,w.value,w.element);expectGuide("klyt1000",stage.action,stage.expected);}
        guideSays(OwnedGuideAction::Next,L"Step 15 of","manual next to the Kilika push step");
        check(!guidePedestalRecess(pedestal),"Kilika push step keeps the push position");
        resetOwnedPuzzleGuide();
    }
    walkGuideRoute("klyt1000",{{"late start on depression",{{0x0c000064,1}},16}});
    walkGuideRoute("klyt1000",{{"late start after treasure",{{0x0c000064,1},{0x01000a70,2},{0x0c000063,3}},22}});
    {
        // The list renames worker 37 from the game's area names. The exit step
        // names that row, not the catalog label, even when another exit comes first.
        const std::vector<GuideStage> stages={{"late start after treasure",{{0x0c000064,1},{0x01000a70,2},{0x0c000063,3}},22}};
        loadGuideRoute("klyt1000",stages);
        for(const auto& w:stages[0].writes) setValue(w.low,w.high,w.value,w.element);
        fixtureGuideWorkers={{39,0},{37,0}};
        Entity other;other.category=L"Exit";other.worker=0;other.name=L"Exit 3 to Kilika - Antechamber";
        Entity listed=other;listed.worker=1;listed.name=L"Exit 1 to Localized Antechamber";
        fixtureGuideEntities={other,listed};
        guideSays(OwnedGuideAction::Expected,L"Step 22 of 22. Target: Exit 1 to Localized Antechamber. Enter the antechamber","Kilika exit step names the listed worker-37 exit row");
        fixtureGuideEntities={other};
        guideSays(OwnedGuideAction::Expected,L"Step 22 of 22. Target: Exit 1 to Kilika - Antechamber. Enter the antechamber","without its listed row the exit step keeps the catalog label");
        fixtureGuideEntities.clear();fixtureGuideWorkers.clear();resetOwnedPuzzleGuide();
    }
    // The treasure flag is permanent save data, but the room resets on each
    // entry. A collected treasure must not skip the room steps.
    walkGuideRoute("klyt1000",{{"room reset after treasure",{{0x0c000058,1},{0x0c00005a,4},{0x0c00005f,2},{0x0c000060,6},{0x0c000061,3},{0x01000a70,2}},1}});
    walkGuideRoute("klyt1000",{{"late start after treasure before door",{{0x0c000064,1},{0x0c000061,6},{0x01000a70,2}},21}});
    // Taking a sphere back out of its socket never moves the guide backward.
    walkGuideRoute("klyt1000",{
        {"take and insert entry sphere",{{0x0c00005b,1}},2},
        {"insert entry door recess",{{0x0c000059,1},{0x0c00005b,0}},3},
        {"remove entry door sphere",{{0x0c000059,0},{0x0c00005b,1}},4},
    });
}
#include "puzzle_guide_later_routes.inc"

}
void puzzleGuideRouteFixtures() {
    djoseGuideRouteFixture();
    guideSelectionFixture();
    besaidGuideRouteFixture();
    kilikaGuideRouteFixture();
    macalaniaGuideRouteFixture();
    bevelleGuideRouteFixture();
    zanarkandGuideRouteFixture();
    guideTargetNameFixture();
}
