// Production command/scene/resource/route/intent pipeline over retained EVs.
// Native scene/getter and mutation endpoints are controlled adapters. Domain
// transport is semantic; actual capture/SDK/MinHook ownership has separate hosts.
#define FFX_NAVIGATION_SERVICE_TEST
#define main navigationSceneComponentEntry
#include "navigation_scene_fixture.cpp"
#undef main
#include "../navigation_intents.hpp"
#include "../butterfly_navigation.hpp"
#include "../puzzle_guide_owned.hpp"
#include "../puzzle_guide_targets.hpp"
#include "../nav_audio.hpp"
#include "../sphere_grid.hpp"
#include "../auto_walk.hpp"
#include "../reachability.hpp"
#include "../text_plan.hpp"
#include "../navigation_order.hpp"
namespace {
unsigned starts=0,faces=0,arms=0,actions=0,refusals=0;
std::array<uint8_t,0x668> cameraBytes{};
}
namespace ffx {
// The unrelated Gil producer is covered by reader/TextPlan hosts; reaching it
// in this navigation command fixture is an error, never invented text behavior.
void prepareTextPlan(TextPlan&,const char*,bool) {check(false,"unexpected Gil producer");}
TextRef planLiteral(TextPlan&,const wchar_t*) {check(false,"unexpected Gil literal");return 0;}
TextRef planInteger(TextPlan&,int64_t) {check(false,"unexpected Gil value");return 0;}
TextRef planConcat(TextPlan&,TextRef,TextRef) {check(false,"unexpected Gil formatting");return 0;}
bool commitTextPlan(const TextPlan&) {check(false,"unexpected Gil commit");return false;}
void setFieldAudioAllowed(bool) {}
bool utilityBusy() {return false;}
std::vector<Entity> butterflyTargets() {check(false,"legacy live butterfly scan entered");return {};}
void refreshButterflyTarget(Entity&) {check(false,"legacy affine butterfly refresh entered");}
void refreshButterflyStarter(Entity&) {check(false,"legacy affine starter refresh entered");}
void hotkey(unsigned vk,void(*fn)(bool)) {navigationKeys[vk]=fn;}
bool nativeReaderResourcesReady() noexcept {return true;}
bool nativeResourceLoading() noexcept {return false;}
bool deferNativeAction(NativeAction action) {
    check(nativeOwner,"intent stays on Native action owner");bool ready=action.prepare(action);
    if(ready) {action.invoke(action);++actions;}else ++refusals;
    if(action.complete) action.complete(action,ready);if(action.retire) action.retire(action);return true;
}
void installAutoWalk() {}void installPedestal() {}void installBevelleRail() {}
void stopAutoWalk() {++manualInputRevision;}
void suspendAutoWalk() {stopAutoWalk();}
void releaseAutoWalk() {stopAutoWalk();}
bool toggleAutoWalkOff() {return false;}
bool autoWalkResumePending() {return false;}
void setAutoWalkResume(AutoWalkResume) {}
void startAutoWalk() {check(nativeOwner,"approved start stays Native");++starts;}
void cancelPedestal() {fixturePedestal={};}
void armPedestalOwned(const NativeRouteTarget&,const UtilityScript&,const PedestalPlan&) {check(nativeOwner,"arming stays Native");++arms;}
void updatePedestalOwnedTarget(const NativeRouteTarget&) {check(nativeOwner,"POD assistance handback stays Native");}
bool faceNavigationTarget(const NativeRouteTarget&) {check(nativeOwner,"facing stays Native");++faces;return true;}
bool sphereGridOpen() {return false;}void spherePathKey(bool) {}
void resetBattle() {}void resetNavigationScripts() {}
void finishMapArrival() {}void announceCurrentMap() {}void prepareNavigationScriptRetirement() {}
void consoleReplyReady(const wchar_t*,size_t) {}
void adjustSetting(Setting,int) {}std::wstring settingValue(Setting) {return L"On";}
std::wstring menuIndex(unsigned,unsigned) {return {};}
void installWallCues() {}void captureWallCues() {}void cancelWallCues() {}
void publishNavAudio(const NavAudioState&) {}void pauseNavAudio() {}void pauseNavRouteAudio() {}void stopNavPreview() {}
void navAudioArrival() {}void publishPositionalCue(float,float,bool,unsigned) {}
}
#ifndef FFX_NAVIGATION_REAL_QUEUE_TEST
namespace {
void ownerEvent() {ffx::Event e;e.rva=0x225930;for(const auto& listener:navigationListeners[e.rva]) if(listener.after) listener.after(e);}
void work() {nativeOwner=false;ffx::drainSpeechDomainsForTest();ffx::drainReachabilityForTest();ffx::drainSpeechDomainsForTest();nativeOwner=true;}
void key(unsigned vk,bool shift=false) {nativeOwner=true;navigationKeys.at(vk)(shift);}
void fresh(unsigned events=3) {for(unsigned i=0;i<events;++i) {ownerEvent();work();}}
ffx::Entity selected() {ffx::Entity target;nativeOwner=false;check(ffx::navigationSelectedForTest(target),"owned command selection available");nativeOwner=true;return target;}
void railIntentFixture() {
    using namespace ffx;
    prepare("bvyt1100");setScene();
    check(nav::captureNavigationScene(sceneCapture,nav::navigationObservationRevision(),false),"capture Bevelle entrance");
    Entity rail;rail.name=L"Rail pedestal";rail.worker=rail.pushLocal=13;rail.pushControl=7;rail.id=20639;
    rail.position={-20.260,-460.017,-36.250};rail.zone.valid=true;
    auto& part=sceneCapture.parts[sceneCapture.workers[13].part];
    check(part.guideReady,"retained Bevelle guide bindings captured");
    // Upstream reads the rotating arrows directly at the junction. They
    // must not become prerequisites for starting or updating the walk.
    bool node=false;
    for(unsigned i=0;i<part.bindings.count;++i) {
        auto& row=part.bindings.rows[i];
        check(row.binding<0x0c00000b || row.binding>0x0c000011,"no arrow phase in rail movement guards");
        if(row.binding==0x0c000008) {--row.value;node=true;}
    }
    check(node,"retained Bevelle node guard");
    auto& active=fixturePedestal;active.armed=active.held=true;active.epoch=generation();
    active.worker=active.local=13;active.id=rail.id;active.control=7;
    sceneCapture.pedestal=active;
    const auto accepted=actions,spoken=navigationSaid.size();
    nativeOwner=false;
    for(unsigned i=0;i<2;++i)
        check(nav::submitNavigationIntent(sceneCapture,rail,nav::Intent::UpdatePedestal,manualInputRevision,nav::navigationIntentRevision()),
            "queue two refreshes before the changed node is observed");
    nativeOwner=true;nav::dispatchNavigationIntents();
    check(!active.armed && actions==accepted && navigationSaid.size()==spoken+1 &&
        navigationProducers.back()=="navigation-action-canceled","changed node retires the rail session once despite a queued refresh");
    resetNavigation();
    std::puts("PASS: Bevelle rail phase ownership, real binding rejection and one cancellation");
}
void remiemPassageFixture() {
    using namespace ffx;
    prepare("nagi0000");setScene();put(savedData.data(),uint16_t{223});
    put(actorBodies[27].bytes.data(),uint16_t{0x5057});
    check(nav::captureNavigationScene(sceneCapture,1,false),"Calm Lands observation captured");
    auto& feather=sceneCapture.workers[26];feather.interactions.channels=1;feather.interactions.entries[0]=2;
    auto& exit=sceneCapture.workers[101];exit.interactions.channels=16;exit.interactions.entries[4]=4;
    // The real W101 line lies on the landing floor. Here two separate triangles
    // stand in for the takeoff and landing floors around the two native zones.
    put(exit.geometry.data(),110.f);put(exit.geometry.data()+8,4.f);
    put(exit.geometry.data()+0x30,110.f);put(exit.geometry.data()+0x34,0.f);put(exit.geometry.data()+0x38,20.f);
    Mesh mesh;
    for(double x:{0.,100.}) {
        Triangle t;t.valid=true;t.points[0]={x,0,0};t.points[1]={x+80,0,0};t.points[2]={x,0,80};
        t.center={x+80./3,0,80./3};mesh.triangles.push_back(t);
    }
    nativeOwner=false;
    const auto staged=[&](bool mounted,Point player) {
        sceneCapture.saved.bytes[0x80]=mounted?1:0;sceneCapture.player=player;
        std::vector<Entity> rows;
        check(nav::scanNavigationScene(sceneCapture,rows,[](int){return std::wstring(L"Remiem Temple");},[](int){return std::wstring{};}),
            "Calm Lands catalog scanned");
        nav::stageFieldPassages(sceneCapture,mesh,rows);
        for(const auto& e:rows) if(e.category==L"Exit" && e.worker==26)
            return e.viaForWorker==101 && e.zone.talk && e.name==L"Exit 4 to Remiem Temple" && e.onwardInstruction &&
                !navigationRouteOwned(mesh,player,e,rows).empty() &&
                std::none_of(rows.begin(),rows.end(),[](const Entity& row){return row.worker==101;});
        check(std::any_of(rows.begin(),rows.end(),[](const Entity& e){return e.worker==101 && e.zone.crossing;}),
            "the real Remiem exit remains available");
        return false;
    };
    check(staged(true,{1,0,1}),"mounted Remiem exit uses the reachable feather's talk zone before the jump");
    check(!staged(true,{104,0,10}),"after the jump the reachable Remiem exit keeps its native line");
    check(!staged(false,{1,0,1}),"an unmounted player cannot be sent to the feather jump");
    sceneCapture.saved.valid=false;
    check(!staged(true,{1,0,1}),"unknown mount state cannot authorize the jump");
    sceneCapture.saved.valid=true;
    feather.interactions.channels=0;
    check(!staged(true,{1,0,1}),"a disabled feather cannot replace the exit");
    nativeOwner=true;
    std::puts("PASS: mounted Remiem passage uses the live feather until the crossing is reachable.");
}
#include "mushroom_rock_passage_fixture.inc"
}
int main(int argc,char** argv) {try {
    using namespace ffx;check(startAtelResources(),"pipeline resource bootstrap");installAtelResources();installNavigation();
    if(argc==2 && std::string(argv[1])=="--bevelle-rail") {railIntentFixture();return 0;}
    remiemPassageFixture();
    statuePassageFixture();
    // Native encoded title getter: all requested IDs share a controlled ready
    // game-format string; exact getter bounds, copying and decoder are real.
    areaBytes[0]=0x50;areaBytes[1]=0x82;areaBytes[2]=0x74;areaBytes[3]=0x70;areaBytes[4]=0;
    prepare("cdsp0000");setScene();cameraPointer=reinterpret_cast<uintptr_t>(cameraBytes.data());put(cameraBytes.data()+0x40,1.f);
    put(actorBodies[0].bytes.data()+0x4fc,300.f);
    const auto begin=std::chrono::steady_clock::now();key(VK_OEM_3);fresh();
    check(!navigationPendingForTest() && !navigationSaid.empty() && areaGetterCalls>0,"cold scan resolves names in one batched Native getter handback");
    auto target=selected();const auto cold=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
    const auto warmNameCalls=areaGetterCalls;const auto before=navigationSaid.size();for(unsigned i=0;i<5;++i) key('P');fresh(1);
    check(areaGetterCalls==warmNameCalls,"warm copied scenes reuse exact bank/epoch/revision title facts");
    check(!navigationPendingForTest() && navigationSaid.size()==before+5,"five equal distance actions keep five outputs");
    for(size_t i=before+1;i<navigationSaid.size();++i) check(navigationSaid[i]==navigationSaid[before],"equal independent action contents preserved");
    // Select the recovered cdsp controller's actual depth exit and use the
    // production swimming route. This is a copied-script integration fixture.
    bool depth=target.swimDepth;for(unsigned i=0;i<128 && !depth;++i) {key(VK_OEM_6);fresh(1);target=selected();depth=target.swimDepth;}
    check(depth,"retained cdsp depth controller remains selectable");
    key(VK_OEM_5);ownerEvent();work();
    NavLeg leg;check(navLeg(leg) && leg.target.swimDepth,"owned command publishes a complete Native steering snapshot");
    const auto oldStarts=starts;ownerEvent();check(starts==oldStarts+1 && actions>0,"copied route hands approved start back to Native");work();
    // A fast solver must still refuse a route whose source aged in the queue.
    check(nav::captureNavigationScene(sceneCapture,nav::navigationObservationRevision(),true),"capture the active route for freshness checks");
    const auto tryStart=[&](ULONGLONG capturedAt) {
        sceneCapture.capturedAt=capturedAt;nativeOwner=false;
        check(nav::submitNavigationIntent(sceneCapture,target,nav::Intent::Start,manualInputRevision,nav::navigationIntentRevision()),
            "submit the same route and target for native qualification");
        nativeOwner=true;const auto before=starts;nav::dispatchNavigationIntents();return starts!=before;
    };
    check(tryStart(GetTickCount64()),"current observation starts the same walk");
    check(!tryStart(GetTickCount64()-251),"a position older than 250 ms cannot start a walk");
    check(!tryStart(GetTickCount64()+1000),"a future-dated position cannot start a walk");
    key(VK_OEM_5);ownerEvent();work();const auto canceledStarts=starts;++manualInputRevision;ownerEvent();work();
    check(starts==canceledStarts && refusals>0,"manual input cancels delayed start without reactivating movement");
    const auto copiedBefore=navigationSaid.size();key('P');ownerEvent();
    for(auto& body:actorBodies) std::fill(body.bytes.begin(),body.bytes.end(),static_cast<uint8_t>(0xff));
    for(auto& worker:workers) std::fill(worker.begin()+0x558,worker.begin()+0x5a4,static_cast<uint8_t>(0xff));work();
    check(navigationSaid.size()==copiedBefore+1 && !foreignReads,"source overwrite cannot change copied output or trigger Worker engine reads");
    setScene();put(actorBodies[0].bytes.data()+0x4fc,300.f);
    for(unsigned i=0;i<4;++i) {key('P');ownerEvent();}const auto heldBefore=navigationSaid.size();
    key('P');ownerEvent();work();fresh();
    check(!navigationPendingForTest() && navigationSaid.size()>=heldBefore+5,"held observation pressure recovers and retains independent admitted commands");
    key('P');resetNavigation();work();fresh();check(!navigationPendingForTest(),"reset clears retired commands without stale effects");
    check(!foreignReads,"entire owned command, labeling, route and cue pipeline has no Worker engine getter/read");
    prepare("bsyt0100");setScene();check(nav::captureNavigationScene(sceneCapture,nav::navigationObservationRevision(),false),"guide captures actual Besaid Native declarations");
    check(sceneCapture.partCount==1 && sceneCapture.parts[0].guideReady,"every Besaid guide checkpoint is a qualified original declaration");
    for(unsigned row=0;row<sceneCapture.parts[0].bindings.count;++row) sceneCapture.parts[0].bindings.rows[row].value=0;
    auto changeGuideValue=[&](unsigned low,int v) {bool found=false;for(auto& row:sceneCapture.parts[0].bindings.rows) if(row.binding==low) {row.value=v;found=true;}check(found,"copied guide value exists");};
    speechq::Header guideHeader;guideHeader.generation=generation();
    auto guide=[&](OwnedGuideAction action) {nativeOwner=false;const auto text=puzzleGuideOwned(action,sceneCapture,Mesh{},std::vector<Entity>{},guideHeader,manualInputRevision,nav::navigationIntentRevision());nativeOwner=true;return text;};
    resetOwnedPuzzleGuide();check(guide(OwnedGuideAction::Step).find(L"Step 1 of")!=std::wstring::npos,"owned manual guide starts at original first step");
    check(guide(OwnedGuideAction::Previous).find(L"Step 1 of")!=std::wstring::npos,"owned previous clamps at first step");
    changeGuideValue(0x5c0000ec,1);check(guide(OwnedGuideAction::Step).find(L"Step 1 of")!=std::wstring::npos,"state change cannot auto-advance manual selection");
    check(guide(OwnedGuideAction::Expected).find(L"Step 2 of")!=std::wstring::npos,"expected follows actual copied durable checkpoint");
    check(guide(OwnedGuideAction::Step).find(L"Step 1 of")!=std::wstring::npos,"Besaid expected step preserves manual selection");
    check(guide(OwnedGuideAction::Next).find(L"Step 2 of")!=std::wstring::npos,"manual next reaches the reported checkpoint");
    check(guide(OwnedGuideAction::Next).find(L"Step 3 of")!=std::wstring::npos,"manual next advances one step");guide(OwnedGuideAction::Completed);
    check(guide(OwnedGuideAction::Step).find(L"Step 3 of")!=std::wstring::npos,"completion without a new exact step leaves manual selection unchanged");
    for(unsigned i=0;i<20;++i) guide(OwnedGuideAction::Next);check(guide(OwnedGuideAction::Step).find(L"Step 13 of 13")!=std::wstring::npos,"last-step clamp preserved");
    check(guide(OwnedGuideAction::Step).find(L"Besaid Sphere must be in the pedestal")!=std::wstring::npos,"missing original prerequisite preserved");
    changeGuideValue(0x5c0000cc,1);check(guide(OwnedGuideAction::Step).find(L"push it onto the final floor depression")!=std::wstring::npos,"original final objective preserved");
    changeGuideValue(0x5c0000dc,1);check(guide(OwnedGuideAction::Expected).find(L"Step 7 of")!=std::wstring::npos,"durable checkpoint advances expected through empty carried sphere");
    for(auto& body:actorBodies) std::fill(body.bytes.begin(),body.bytes.end(),static_cast<uint8_t>(0xff));
    const auto equalGuide=guide(OwnedGuideAction::Step);check(equalGuide==guide(OwnedGuideAction::Step) && !foreignReads,"equal guide actions and source overwrite use only copied facts");
    std::printf("PASS: owned real Besaid guide declarations, manual/expected/clamp/durable prerequisite semantics, equal requests and source overwrite; component cases; production command wiring is checked separately below.\n");
    setScene();resetOwnedPuzzleGuide();const auto beforeGuideQueue=navigationSaid.size();
    for(unsigned i=0;i<4;++i) check(nav::submitNavigationQuery(nav::Query::GuideStep,false,ownedPuzzleGuideRevision()),"admit distinct owned guide commands");fresh();
    check(navigationSaid.size()==beforeGuideQueue+4,"four equal guide commands retain four actual pipeline responses");
    for(size_t i=beforeGuideQueue;i<navigationSaid.size();++i) check(navigationSaid[i].find(L"Step 1 of")==0,"queued guide starts at original manual first step");
    check(nav::submitNavigationQuery(nav::Query::GuideNext,false,ownedPuzzleGuideRevision()),"admit guide next");fresh();check(navigationSaid.back().find(L"Step 2 of")==0,"queued guide next changes one manual step");
    check(navigationProducers.back()=="utility-reply","a guide command from the field answers as a utility reply");
    // Live 2026-11-25: F8 > Cloister of Trials > Read current puzzle step was
    // silent because the queue drops non-menu speech while the menu is open.
    speechq::fixture::modal=true;
    check(nav::submitNavigationQuery(nav::Query::GuideStep,false,ownedPuzzleGuideRevision()),"admit guide step from the open mod menu");fresh();
    check(navigationSaid.back().find(L"Step 2 of")==0 && navigationProducers.back()=="mod-menu","a guide row in the open mod menu answers as the menu");
    speechq::fixture::modal=false;
    const auto completionSpeech=navigationSaid.size();unsigned claimed=0;for(unsigned i=0;i<32;++i) if(claimOwnedGuideRefresh()) {++claimed;check(nav::submitNavigationQuery(nav::Query::GuideCompleted,false,ownedPuzzleGuideRevision()),"admit one environmental completion update");}fresh();
    check(claimed==1 && navigationSaid.size()==completionSpeech,"environmental completion replaces only silent state, without suppressing independent voiced commands");
    check(nav::submitNavigationQuery(nav::Query::GuideStep,false,ownedPuzzleGuideRevision()),"manual repeat after completion");fresh();check(navigationSaid.back().find(L"Step 2 of")==0,"queued completion preserves manual selection");
    check(!foreignReads,"queued guide and native scene pipeline never enters Worker getters");
    std::printf("PASS: owned guide integrated command FIFO, four equal responses, one-step navigation and bounded silent completion refresh; semantic transport endpoints only.\n");
    setScene();const auto origin=playerPosition();Entity fixedGoal;fixedGoal.name=L"Floor puzzle panel";fixedGoal.position={origin.x+5,origin.y,origin.z+10};
    const auto fixedStarts=starts;check(queuePuzzleGuidePoint(fixedGoal.position,fixedGoal.worker,fixedGoal.zone.talk,L"Stand beside the panel and wait for its spoken cue.",UtilityText{}),"admit owned fixed guide target");fresh(3);
    check(starts==fixedStarts+1,"fixed approved point starts only after matching Native scene/controller/pose/route guard");
    check(queuePuzzleGuidePoint(fixedGoal.position,fixedGoal.worker,fixedGoal.zone.talk,L"Stand beside the panel and wait for its spoken cue.",UtilityText{}),"admit delayed fixed target");ownerEvent();work();const auto canceledFixed=starts;++manualInputRevision;ownerEvent();work();check(starts==canceledFixed,"manual input cancels fixed-point start without reactivation");
    check(queuePuzzleGuidePoint(fixedGoal.position,fixedGoal.worker,fixedGoal.zone.talk,L"",UtilityText{}),"admit abandoned target payload");resetNavigation();speechq::fixture::pending.clear();work();
    check(queuePuzzleGuidePoint(fixedGoal.position,fixedGoal.worker,fixedGoal.zone.talk,L"",UtilityText{}),"fresh target payload recovers after canceled marker");fresh();check(!foreignReads,"owned direct guide routing never reads engine/getter on Worker");
    const auto typedBefore=navigationSaid.size();UtilityText intro(L"Step 1 of 11. Reach the panel.");
    check(queuePuzzleGuidePoint(fixedGoal.position,-1,false,L"Stand beside the panel.",intro),"admit fixed typed guide point without Native Entity");intro={};fresh(3);
    check(navigationSaid.size()==typedBefore+1 && navigationSaid.back().find(L"Step 1 of 11. Reach the panel.")==0,"copied direct guide prefix and route form one output after source reset");
    check(!foreignReads,"typed direct guide uses no Worker engine reads");
    std::printf("PASS: owned direct guide target lease, fixed Native start, manual cancellation and abandoned-marker recovery; semantic endpoints only.\n");
    {
        // Central's Exit 2 uses North entrance 0 in normal play.
        prepare("mcfr0100");
        const std::vector<unsigned> crossingEntry{4};
        const auto crossing=scanWorker(readScript(chunk),40,&crossingEntry);
        check(std::any_of(crossing.warps.begin(),crossing.warps.end(),[](const Warp& warp) {
            return warp.room==242 && warp.spawn==0;
        }),"Macalania Central's native exit reaches North entrance zero");
        // A flat two-triangle floor, with North's real starter script and a visible actor.
        prepare("mcfr0200");setScene();resetNavigation();huntFixture=true;scalar=0;
        static std::array<RawNavigationTriangle,2> floor{{{{0,1,2},{-1,-1,1},0},{{0,2,3},{0,-1,-1},0}}};
        static std::array<RawNavigationVertex,4> corners{{{{-200,0,-200,0}},{{200,0,-200,0}},{{200,0,200,0}},{{-200,0,200,0}}}};
        static std::array<uint8_t,12> floorRoot{};put(floorRoot.data()+0xa,int16_t{4});
        triangleCount=2;trianglesPointer=reinterpret_cast<uintptr_t>(floor.data());
        verticesPointer=reinterpret_cast<uintptr_t>(corners.data());rootPointer=reinterpret_cast<uintptr_t>(floorRoot.data());
        put(savedData.data(),uint16_t{242});
        auto& starter=actorBodies[10].bytes; // The fixture binds W9 to actor 10.
        put(starter.data(),uint16_t{0x5008});put(starter.data()+0x354,1.f);put(starter.data()+0x358,1.f);
        key(VK_OEM_3);fresh();
        auto target=selected();
        for(unsigned i=0;i<64 && !target.butterflyStart;++i) {key(VK_OEM_6);fresh(1);target=selected();}
        check(target.butterflyStart && !target.inactive,"North butterfly starter is selectable");
        const auto before=navigationSaid.size();const auto beforeActions=actions,beforeRefusals=refusals;
        key(VK_OEM_5);ownerEvent();work();
        put(workers[target.worker].data()+0x558,123.f); // Geometry changes before native dispatch.
        ownerEvent();work();
        NavLeg leg;
        check(navLeg(leg) && leg.target.butterfly && navigationSaid.size()==before+1 &&
            navigationSaid.back().find(L". Follow the butterfly route manually")!=std::wstring::npos &&
            actions==beforeActions && refusals==beforeRefusals,
            "Backslash keeps the butterfly route and manual directions without a native movement request");
        const auto sample=[] {nav::requestNavigationScene();fresh(1);};
        const auto routed=navigationSaid.size();
        const auto origin=playerPosition();
        auto& player=actorBodies[0].bytes;
        put(player.data()+0xc,static_cast<float>(target.position.x));
        put(player.data()+0x14,static_cast<float>(target.position.z));sample();
        check(navigationSaid.size()==routed,"entering starter range on a route has no separate arrival line");
        // W9 takes field control and disables its collision before setting the hunt flag.
        put(controller.data(),uint8_t{0});put(starter.data()+0x194,0x100u);
        sample();sample();
        check(navigationSaid.size()==routed && navRouteObservationPending && navLeg(leg) && leg.pendingObservation,
            "starter contact pauses the audible leg silently while the start script holds control");
        scalar=1;put(starter.data()+2,uint16_t{0});put(controller.data(),uint8_t{2});sample();sample();
        check(!navRouteKnown() && navigationSaid.size()==routed,
            "confirmed hunt activation has no navigation loss or arrival announcement");

        put(player.data()+0xc,static_cast<float>(origin.x));put(player.data()+0x14,static_cast<float>(origin.z));
        scalar=0;put(starter.data()+2,uint16_t{1});put(starter.data()+0x194,0u);sample();
        for(unsigned i=0;i<64 && !selected().butterflyStart;++i) {key(VK_OEM_6);fresh(1);}
        key(VK_OEM_5);fresh();
        check(navLeg(leg) && leg.target.worker==target.worker,"second request routes to the available starter");
        const auto second=navigationSaid.size();
        put(controller.data(),uint8_t{0});put(starter.data()+0x194,0x100u);sample();
        put(controller.data(),uint8_t{2});sample();sample();
        check(!navRouteKnown() && navigationSaid.size()==second+1 && navigationSaid.back()==L"Route lost: destination inactive",
            "a disabled starter without a hunt still reports the real route loss once");

        // An explicit Path request can see an overlapping body before its contact callback runs.
        put(starter.data()+0x194,0u);put(starter.data()+0xc,static_cast<float>(playerPosition().x));
        put(starter.data()+0x14,static_cast<float>(playerPosition().z));sample();
        key(VK_OEM_5);fresh();
        check(navigationSaid.back()==L"Butterfly hunt start: within start range",
            "an in-range request on a still-enabled starter has a reachable reply");
        std::puts("PASS: routed butterfly contact, genuine starter loss and explicit in-range Path.");
        huntFixture=false;triangleCount=0;trianglesPointer=verticesPointer=rootPointer=0;
        resetNavigation();
    }
    railIntentFixture();
    std::printf("PASS: production owned navigation commands, batched names, five equal outputs, depth route, guarded Native start/manual cancellation, source reuse, pressure and reset.\nMETRIC cold copied pipeline %.3fms; semantic domain/mutation adapters, real EV/getter/resource/route code. No game/backend/audible claim.\n",cold);
    return 0;
}catch(const std::exception& e) {observe=false;std::fprintf(stderr,"FAIL: service fixture exception %s\n",e.what());return 1;}}

#endif
