void macalaniaGuideRouteFixture() {
    // mcyt0500: 0x94 carried sphere (4 Macalania, 10 Destruction, 11 Glyph);
    // sockets 0x95 upper, 0x96 ramp, 0x97 pedestal, 0x98 central, 0x99 lower
    // treasure, 0x9a lower reveal, 0x9b revealed sphere, 0x9c lower bridge
    // support, 0x9d hidden storage swapped with 0x97 by the walkway ramp;
    // 0xa3 pedestal place (0 main floor, 1 ice mound, 3 lower floor, 4 bridge
    // support, 5 walkway, 6 down walkway ramp); one-shot 0xc8 reveal, 0xca
    // bridge restored, 0xcd Destruction in treasure recess.
    walkGuideRoute("mcyt0500",{
        {"entry",{{0x0c000095,4},{0x0c000096,4},{0x0c000098,11},{0x0c00009b,4},{0x0c00009d,10}},1},
        {"push into first ice mound",{{0x0c0000a3,1}},2},
        {"push down opened ramp",{{0x0c0000a3,3}},3},
        {"take central Glyph Sphere",{{0x0c000094,11},{0x0c000098,0}},4},
        {"insert lower reveal recess",{{0x0c00009a,11},{0x0c000094,0},{0x0c0000c8,1}},5},
        {"take revealed sphere",{{0x0c000094,4},{0x0c00009b,0}},6},
        {"insert pedestal",{{0x0c000097,4},{0x0c000094,0}},7},
        {"push onto lower bridge support",{{0x0c0000a3,4}},8},
        {"take upper sphere",{{0x0c000094,4},{0x0c000095,0}},9},
        {"insert lower bridge support",{{0x0c00009c,4},{0x0c000094,0}},10},
        {"take ramp sphere",{{0x0c000094,4},{0x0c000096,0}},11},
        {"insert central restores bridge",{{0x0c000098,4},{0x0c000094,0},{0x0c0000ca,1}},12},
        {"upper walkway reset tile",{{0x0c0000a3,5}},13},
        {"push down walkway ramp",{{0x0c0000a3,6},{0x0c000097,10},{0x0c00009d,4}},14},
        {"main floor reset tile",{{0x0c0000a3,0}},15},
        {"take central sphere",{{0x0c000094,4},{0x0c000098,0}},16},
        {"insert upper recess",{{0x0c000095,4},{0x0c000094,0}},17},
        {"push into restored ice mound",{{0x0c0000a3,1}},18},
        {"take upper sphere back",{{0x0c000094,4},{0x0c000095,0}},19},
        {"insert ramp recess",{{0x0c000096,4},{0x0c000094,0}},20},
        {"push down restored ramp",{{0x0c0000a3,3}},21},
        {"take Destruction Sphere",{{0x0c000094,10},{0x0c000097,0}},22},
        {"insert lower treasure recess before reveal animation",{{0x0c000099,10},{0x0c000094,0}},23},
        {"treasure reveal completes",{{0x0c0000cd,1}},23},
        {"open Destruction treasure",{{0x01000a70,8}},24},
        {"take Destruction back",{{0x0c000094,10},{0x0c000099,0}},25},
        {"put Destruction in pedestal",{{0x0c000097,10},{0x0c000094,0}},26},
        {"upper walkway reset tile again",{{0x0c0000a3,5}},27},
        {"push down walkway ramp again",{{0x0c0000a3,6},{0x0c000097,4},{0x0c00009d,10}},28},
        {"main floor reset tile again",{{0x0c0000a3,0}},29},
        {"take converted sphere",{{0x0c000094,4},{0x0c000097,0}},30},
        {"insert upper recess again",{{0x0c000095,4},{0x0c000094,0}},31},
        {"push empty pedestal into mound",{{0x0c0000a3,1}},32},
        {"push empty pedestal down ramp",{{0x0c0000a3,3}},33},
        {"take upper sphere back again",{{0x0c000094,4},{0x0c000095,0}},34},
        {"insert pedestal again",{{0x0c000097,4},{0x0c000094,0}},35},
        {"push onto bridge support again",{{0x0c0000a3,4}},36},
        {"take ramp sphere again",{{0x0c000094,4},{0x0c000096,0}},37},
        {"insert central final bridge",{{0x0c000098,4},{0x0c000094,0}},38},
    });
    walkGuideRoute("mcyt0500",{{"late start after bridge",{{0x0c0000c8,1},{0x0c0000ca,1}},12}});
    walkGuideRoute("mcyt0500",{{"late start after treasure",{{0x0c0000c8,1},{0x0c0000ca,1},{0x0c0000cd,1},{0x01000a70,8}},24}});
    // The treasure flag is permanent save data, but the room resets on each
    // entry. A collected treasure must not skip the room steps.
    walkGuideRoute("mcyt0500",{{"room reset after treasure",{{0x0c000095,4},{0x0c000096,4},{0x0c000098,11},{0x0c00009b,4},{0x0c00009d,10},{0x01000a70,8}},1}});
    // W1 entry 2 (mcyt0500 pc 1666) only runs the sphere action when W29
    // set side 0xc5=2: the player 2 to 9.6 units south of the pedestal and
    // within 1.6 west to 2.4 east of it. Side 8 (north) counts only when the
    // pedestal is on the walkway (0xa3=5). The guide must route there.
    {
        const std::vector<GuideStage> stages={
            {"entry",{{0x0c000095,4},{0x0c000096,4},{0x0c000098,11},{0x0c00009b,4},{0x0c00009d,10}},1},
            {"push into first ice mound",{{0x0c0000a3,1}},2},
            {"push down opened ramp",{{0x0c0000a3,3}},3},
            {"take central Glyph Sphere",{{0x0c000094,11},{0x0c000098,0}},4},
            {"insert lower reveal recess",{{0x0c0000c8,1},{0x0c000094,0}},5},
            {"take revealed Macalania Sphere",{{0x0c000094,4},{0x0c00009b,0}},6}};
        loadGuideRoute("mcyt0500",stages);
        for(const auto& stage:stages) {for(const auto& w:stage.writes) setValue(w.low,w.high,w.value,w.element);expectGuide("mcyt0500",stage.action,stage.expected);}
        Entity pedestal;configurePedestalTarget(pedestal,"mcyt0500",1);
        check(guidePedestalFaceZ(pedestal)==-1,"Macalania pedestal insert routes to the south face");
        guideSays(OwnedGuideAction::Expected,L"Step 6 of 38. Target: Pedestal. Stand centred on the socket face","without a camera the guide avoids a compass bearing");
        setValue(0x0c0000a3,1,5);fixturePuzzleGuideSync(OwnedGuideAction::Completed);
        check(guidePedestalFaceZ(pedestal)==1,"Macalania pedestal on the walkway routes to the north face");
        resetOwnedPuzzleGuide();
    }
    // A sphere put back in its source recess asks for the pickup again.
    walkGuideRoute("mcyt0500",{
        {"entry",{{0x0c000095,4},{0x0c000096,4},{0x0c000098,11},{0x0c00009b,4},{0x0c00009d,10}},1},
        {"push into first ice mound",{{0x0c0000a3,1}},2},
        {"push down opened ramp",{{0x0c0000a3,3}},3},
        {"take central Glyph Sphere",{{0x0c000094,11},{0x0c000098,0}},4},
        {"put Glyph Sphere back",{{0x0c000098,11},{0x0c000094,0}},3},
        {"take central Glyph Sphere again",{{0x0c000094,11},{0x0c000098,0}},4},
    });
    // Taking the bridge sphere back keeps the durable bridge checkpoint.
    walkGuideRoute("mcyt0500",{
        {"bridge restored",{{0x0c0000c8,1},{0x0c0000ca,1},{0x0c000098,4}},12},
        {"take central sphere back",{{0x0c000098,0},{0x0c000094,4}},12},
    });
}
// bvyt1100 keeps sphere locations in the 72-element array 0x0d000032: element
// 12*sphere+place is 1 while that sphere is at that place. Spheres 1-3 are
// Bevelle Spheres, 4 Glyph, 5 Destruction. Place 1 is carried; 4 w30, 5 w31,
// 6 w32, 7 w33, 8 w34, 9 w36, 10 w37, 11 w35, 2 the rail pedestal.
GuideWrite bevelleSphere(unsigned sphere,unsigned place,int value) {return {0x0d000032,value,12*sphere+place,0xc0048};}
// The solver contract binds each recess worker to its Destruction Sphere
// element 12*5+place, so it names the worker that owns each place.
unsigned bevellePlaceWorker(unsigned place) {
    for(const auto& contract:puzzleContracts) if(!std::strcmp(contract.script,"bvyt1100"))
        for(const auto& recess:contract.interactions) if(recess.sphere.element==60+place) return recess.worker;
    check(false,"Bevelle recess place has a worker");return 0;
}
void bevelleGuideRouteFixture() {
    // The Glyph Sphere starts in place 7, and w33 writes 0x26 when the
    // Destruction Sphere goes in. The lower Bevelle Sphere goes into the empty
    // place 8 (element 44).
    const auto& bevelle=guideRoute("bvyt1100");
    check(bevelle.steps[4].worker==bevellePlaceWorker(8),"Bevelle lower power recess step targets place 8");
    check(bevelle.steps[5].worker==bevellePlaceWorker(7),"Bevelle Glyph Sphere source step targets place 7");
    check(bevelle.steps[8].worker==bevellePlaceWorker(7),"Bevelle Destruction Sphere destination step targets place 7");
    check(bevelle.steps[9].worker==bevellePlaceWorker(8),"Bevelle lower power recess retrieval step targets place 8");
    // 0x08 rail pedestal node (1 = pushed onto the entrance track); 0x25
    // Bevelle Sphere in w31; 0x26 Destruction Sphere in w33; 0x29 sphere in
    // w37; 0x2a second chest opened.
    walkGuideRoute("bvyt1100",{
        {"entry",{bevelleSphere(1,2,1),bevelleSphere(2,4,1),bevelleSphere(3,6,1),bevelleSphere(4,7,1),bevelleSphere(5,9,1)},1},
        {"push rail pedestal onto track",{{0x0c000008,1}},2},
        {"ride the rail",{{0x0c000008,19}},2},
        {"take upper Bevelle Sphere",{bevelleSphere(2,4,0),bevelleSphere(2,1,1)},3},
        {"insert upper rail power recess",{bevelleSphere(2,1,0),bevelleSphere(2,5,1),{0x0c000025,1}},4},
        {"take lower Bevelle Sphere",{bevelleSphere(3,6,0),bevelleSphere(3,1,1)},5},
        {"insert lower rail power recess",{bevelleSphere(3,1,0),bevelleSphere(3,8,1)},6},
        {"take Glyph Sphere",{bevelleSphere(4,7,0),bevelleSphere(4,1,1)},7},
        {"insert Glyph barrier recess",{bevelleSphere(4,1,0),bevelleSphere(4,11,1)},8},
        {"take Destruction Sphere",{bevelleSphere(5,9,0),bevelleSphere(5,1,1)},9},
        {"insert Destruction Sphere in former Glyph recess",{bevelleSphere(5,1,0),bevelleSphere(5,7,1),{0x0c000026,1}},10},
        {"retrieve lower power recess sphere",{bevelleSphere(3,8,0),bevelleSphere(3,1,1)},11},
        {"open Destruction treasure",{{0x0c000008,64},{0x0c000009,14},{0x01000a70,16}},12},
        // w54 (the chest edge) turns on w53. Stepping into w53 calls the
        // pedestal (1cd48 0x09=15) before any push. w38 entry 16 then puts
        // the push zone beside it at z 263.1 for 0x09 14 or 15.
        {"step into the w53 zone that calls the pedestal",{{0x0c000007,81},{0x0c000009,15}},12},
        {"insert upper platform recess",{bevelleSphere(3,1,0),bevelleSphere(3,10,1),{0x0c000029,1}},13},
        // The push is w38 entry 15 (gated on 0x29=1): 1c413 0x07=87. w0 then
        // writes 0x09=16 (2be0) and rides w13 to z 203.59, where w13 writes
        // 0x08=65 (557b). w15 rides on to 0x08=66, gives the second chest (w17
        // entry 7), sets 0x2a, and only then rests the pedestal at 0x09=17.
        {"push pedestal off the upper platform",{{0x0c000007,87},{0x0c000009,16}},14},
        {"ride reaches the lower stop",{{0x0c000008,65}},14},
        {"ride reaches the second chest",{{0x0c000008,66}},14},
        {"ride opens second chest",{{0x0c00002a,1},{0x0c000009,17}},15},
    });
    walkGuideRoute("bvyt1100",{{"late start after Glyph placed",{{0x0c000025,1},bevelleSphere(4,11,1)},8}});
    walkGuideRoute("bvyt1100",{{"late start after Destruction placed",{{0x0c000025,1},bevelleSphere(4,11,1),{0x0c000026,1}},10}});
    // The treasure flag is permanent save data, but the room resets on each
    // entry. A collected treasure must not skip the room steps.
    walkGuideRoute("bvyt1100",{{"room reset after treasure",{bevelleSphere(1,2,1),bevelleSphere(2,4,1),bevelleSphere(3,6,1),bevelleSphere(4,7,1),bevelleSphere(5,9,1),{0x01000a70,16}},1}});
    walkGuideRoute("bvyt1100",{{"late start after treasure",{{0x0c000025,1},bevelleSphere(4,11,1),{0x0c000026,1},{0x0c000008,64},{0x0c000009,14},{0x01000a70,16}},12}});
    // A Bevelle Sphere put back in its source place asks for the pickup again.
    walkGuideRoute("bvyt1100",{
        {"entry",{bevelleSphere(1,2,1),bevelleSphere(2,4,1),bevelleSphere(3,6,1),bevelleSphere(4,7,1),bevelleSphere(5,9,1)},1},
        {"push rail pedestal onto track",{{0x0c000008,1}},2},
        {"ride the rail",{{0x0c000008,19}},2},
        {"take upper Bevelle Sphere",{bevelleSphere(2,4,0),bevelleSphere(2,1,1)},3},
        {"put it back",{bevelleSphere(2,1,0),bevelleSphere(2,4,1)},2},
        {"take it again",{bevelleSphere(2,4,0),bevelleSphere(2,1,1)},3},
    });
    // Taking a Bevelle Sphere back out of w31 clears 0x25 (w31 writes
    // 0x25=0 at 1685a, 169b0 and 16b06); putting it back sets it again.
    // After the put-back the guide must expect step 4 again.
    walkGuideRoute("bvyt1100",{
        {"insert upper rail power recess",{bevelleSphere(2,1,0),bevelleSphere(2,5,1),{0x0c000025,1}},4},
        {"take it back and put it in again",{bevelleSphere(2,5,0),bevelleSphere(2,1,1),{0x0c000025,0},
            bevelleSphere(2,1,0),bevelleSphere(2,5,1),{0x0c000025,1}},4},
    });
}
void guideTargetNameFixture() {
    // Each guide step says "Target: <name>." The player finds that target in
    // the navigation list by name, so <name> must be the list row's name.
    for(const auto& route:puzzleRoutes) {
        const NavigationScript* catalog=nullptr;
        for(const auto& record:navigationScripts) if(!std::strcmp(record.name,route.script)) {catalog=&record;break;}
        check(catalog!=nullptr,"guide route has a navigation catalog");
        for(const auto& step:route.steps) {
            const std::wstring text=step.instruction;
            if(text.rfind(L"Target: ",0)!=0) continue;
            const auto name=text.substr(8,text.find(L'.')-8);
            const auto target=navigationTarget(catalog,step.worker);
            check(target && target->label,"guide target worker has a navigation row");
            std::wstring row=target->category==4?L"Treasure Chest":target->label;
            if(target->category==1) {
                AtelScript script;script.name=route.script;script.checksum=catalog->checksum;
                row=navigationExitName(script,step.worker,-1,row);
            }
            // Step 13 approaches the synthetic W53 call point before boarding.
            if(!std::strcmp(route.script,"bvyt1100") && &step==&route.steps[12]) row=BevelleCallPointName;
            if(target->category==4) check(row==target->label,"trial catalog uses a type-only chest label");
            if(row!=name || name!=step.label)
                std::printf("%s worker %u: guide target \"%ls\", label \"%ls\", list row \"%ls\"\n",route.script,step.worker,name.c_str(),step.label,row.c_str());
            check(row==name && name==step.label,"guide target name equals its navigation list row");
        }
    }
}
void zanarkandGuideRouteFixture() {
    // dome0700: 0x5c000004 pattern stage (0 floor, 1-4 pedestals, 5 return);
    // 0x22 floor pattern counter (6 = complete); 0x20 completed patterns and
    // correct sphere placements; 0x29 return floor counter (8 = complete);
    // 0x5c000008 carried sphere (1 Kilika, 2 Besaid, 3 Destruction);
    // sockets 0x5c000010 Besaid source, 0x5c00000c Kilika source,
    // 0x5c000018 Besaid recess, 0x5c00001c Kilika recess.
    const std::vector<GuideWrite> firstVisit={{0x20000a00,2768},{0x5c000004,0},{0x0c000020,0},{0x0c000021,0},{0x0c000022,0},{0x0c000023,0},
        {0x0c000024,0},{0x0c000025,0},{0x0c000027,0},{0x0c000029,0},{0x5c000008,0},{0x5c000010,2},{0x5c00000c,1},{0x5c000018,0},{0x5c00001c,0}};
    walkGuideRoute("dome0700",{
        // The activation tile has no done flag: step 1 until a first-pattern
        // panel is touched, then step 2, which stays once reached.
        {"entry",firstVisit,1},
        {"step on activation tile",{{0x0c000022,0},{0x0c000023,0}},1},
        {"partial floor pattern",{{0x0c000022,3}},2},
        {"wrong active panel resets the initial pattern",{{0x0c000022,0}},2},
        {"complete floor pattern",{{0x0c000022,6},{0x0c000023,0}},3},
        {"activate pedestal 1",{{0x5c000004,1},{0x0c000021,1}},3},
        {"complete pedestal 1 pattern",{{0x0c000024,9},{0x0c000020,1}},4},
        {"reset floor counter by stepping a pattern-0 panel twice",{{0x0c000022,0}},4},
        {"complete pedestal 2 pattern",{{0x5c000004,2},{0x0c000021,2},{0x0c000024,6},{0x0c000020,2}},5},
        {"complete pedestal 3 pattern",{{0x5c000004,3},{0x0c000021,3},{0x0c000024,7},{0x0c000020,3}},6},
        {"complete pedestal 4 pattern",{{0x5c000004,4},{0x0c000021,4},{0x0c000024,7},{0x0c000020,4}},7},
        {"take Kilika Sphere out of order",{{0x5c00000c,0},{0x5c000008,1}},7},
        {"return Kilika Sphere",{{0x5c00000c,1},{0x5c000008,0}},7},
        {"take Besaid Sphere",{{0x5c000010,0},{0x5c000008,2}},8},
        {"insert Besaid recess",{{0x5c000008,0},{0x5c000018,2},{0x0c000020,5}},9},
        {"take Kilika Sphere",{{0x5c00000c,0},{0x5c000008,1}},10},
        {"insert Kilika recess",{{0x5c000008,0},{0x5c00001c,1},{0x0c000020,6}},11},
        {"gate opens",{{0x0c000020,7}},11},
    });
    // At the first-visit start Expected keeps an F10 choice of step 2.
    loadGuideRoute("dome0700",{{"entry",firstVisit,0}});
    for(const auto& write:firstVisit) setValue(write.low,write.high,write.value,write.element);
    guideSays(OwnedGuideAction::Next,L"Step 2 of","manual next at the start");
    guideSays(OwnedGuideAction::Expected,L"Step 2 of","Expected keeps step 2 chosen at the start");
    resetOwnedPuzzleGuide();
    // W56 (the activation tile) only resets 0x22 and 0x23, which are already
    // 0, so step 1 has no done signal. Its text must send the player to step
    // 2, where tile guidance runs. F10 selects the next step; the path is the
    // trial menu's "Read path to current step".
    {
        loadGuideRoute("dome0700",{{"entry",firstVisit,0}});
        for(const auto& w:firstVisit) setValue(w.low,w.high,w.value,w.element);
        guideSays(OwnedGuideAction::Step,L"press F10 for the next step","Zanarkand step 1 sends the player to step 2");
        check(fixturePuzzleGuideSync(OwnedGuideAction::Next).find(L"No active permitted floor panel")!=std::wstring::npos,
            "missing floor panel observations do not create a guide target");
        std::vector<const PuzzleTile*> order;
        for(const auto& tile:puzzleTiles) if(tile.stage==0) order.push_back(&tile);
        std::sort(order.begin(),order.end(),[](const PuzzleTile* a,const PuzzleTile* b) {return std::hypot(a->point.x,a->point.z)<std::hypot(b->point.x,b->point.z);});
        check(order.size()>=2,"Zanarkand stage zero contains multiple permitted panels");
        const auto readFloorStep=[&] {resetOwnedPuzzleGuide();fixturePuzzleGuideSync(OwnedGuideAction::Step);return fixturePuzzleGuideSync(OwnedGuideAction::Next);};
        for(const auto* tile:order) fixtureGuideWorkers.push_back({tile->worker,0x20});
        const auto tileText=readFloorStep();
        check(tileText.find(L"Next permitted floor panel")!=std::wstring::npos,"Zanarkand step 2 names the next floor panel");
        check(tileText.find(L"Press F10 for its path")==std::wstring::npos,"Zanarkand tile text does not send F10 for a path");
        if(tileText.find(L"Read path to current step")==std::wstring::npos) std::fprintf(stderr,"tile text: %ls\n",tileText.c_str());
        check(tileText.find(L"Read path to current step")!=std::wstring::npos,"Zanarkand tile text names the path action");
        // A lit floor panel turns its own touch shape off (W58 a9a2
        // setCollisionShapeActive(0)), so stepping on it again does nothing.
        // A guide that lost its session record (reset mid-pattern) must not
        // name it again; the live scene shows it with no interaction channel.
        const auto litLabel=std::wstring(zanarkandGlyphLabel(order[0]->worker)),nextLabel=std::wstring(zanarkandGlyphLabel(order[1]->worker));
        check(tileText.find(litLabel)!=std::wstring::npos,"Zanarkand names the nearest unlit panel");
        fixtureGuideWorkers.front().channels=0;
        check(readFloorStep().find(nextLabel)!=std::wstring::npos,"Zanarkand skips a panel the scene shows as already lit");
        fixtureGuideWorkers.front().channels=0x20;fixtureGuideWorkers.front().entry=1;
        check(readFloorStep().find(nextLabel)!=std::wstring::npos,"Zanarkand skips a floor worker with a mismatched entry");
        for(auto& worker:fixtureGuideWorkers) worker.channels=0;
        check(readFloorStep().find(L"No active permitted floor panel")!=std::wstring::npos,"Zanarkand withholds directions when all panel callbacks are inactive");
        fixtureGuideWorkers.clear();
        resetOwnedPuzzleGuide();
    }
    // Pedestal steps wait for the floor pattern. The floor step that is read
    // stays selected, so F9 and the spoken step agree.
    {
        loadGuideRoute("dome0700",{{"entry",firstVisit,0}});
        for(const auto& w:firstVisit) setValue(w.low,w.high,w.value,w.element);
        fixturePuzzleGuideSync(OwnedGuideAction::Step);fixturePuzzleGuideSync(OwnedGuideAction::Next);
        guideSays(OwnedGuideAction::Next,L"Step 2 of","Zanarkand next to a waiting pedestal reads the floor step");
        guideSays(OwnedGuideAction::Previous,L"Step 1 of","Zanarkand selection follows the floor step it read");
        resetOwnedPuzzleGuide();
    }
    // A sphere put back in its source recess asks for the pickup again.
    auto allPedestals=firstVisit;allPedestals.insert(allPedestals.end(),{{0x5c000004,4},{0x0c000020,4}});
    walkGuideRoute("dome0700",{
        {"after four pedestal patterns",allPedestals,7},
        {"take Besaid Sphere",{{0x5c000010,0},{0x5c000008,2}},8},
        {"put Besaid Sphere back",{{0x5c000010,2},{0x5c000008,0}},7},
        {"take Besaid Sphere again",{{0x5c000010,0},{0x5c000008,2}},8},
    });
    auto lateStart=firstVisit;lateStart.insert(lateStart.end(),{{0x5c000004,3},{0x0c000020,3},{0x0c000022,6}});
    walkGuideRoute("dome0700",{{"late start after three pedestals",lateStart,6}});
    lateStart=firstVisit;lateStart.insert(lateStart.end(),{{0x0c000020,5},{0x5c000010,0},{0x5c000018,2}});
    walkGuideRoute("dome0700",{{"late start after Besaid recess",lateStart,9}});
    const std::vector<GuideWrite> returnVisit={{0x20000a00,2875},{0x5c000004,5},{0x0c000020,7},{0x0c000022,0},{0x0c000023,0},{0x0c000024,0},
        {0x0c000025,0},{0x0c000027,0},{0x0c000029,0},{0x5c000008,0},{0x5c000014,3},{0x5c00000c,0},{0x5c000018,0},{0x5c00001c,0}};
    walkGuideRoute("dome0700",{
        {"return entry",returnVisit,1},
        {"partial return floor pattern",{{0x0c000029,4}},1},
        {"complete return floor pattern",{{0x0c000029,8}},2},
        {"take Destruction Sphere",{{0x5c000014,0},{0x5c000008,3}},3},
        {"insert Destruction Sphere in Kilika source recess",{{0x5c000008,0},{0x5c00000c,3}},4},
        {"open Destruction treasure",{{0x01000a70,32}},4},
    });
    auto returnLate=returnVisit;returnLate.insert(returnLate.end(),{{0x5c000014,0},{0x5c00000c,3}});
    walkGuideRoute("dome0700",{{"late return start after Destruction placed",returnLate,4}});
    // The treasure flag is permanent save data, but the room resets on each
    // entry. A collected treasure must not skip the room steps.
    auto returnCollected=returnVisit;returnCollected.push_back({0x01000a70,32});
    walkGuideRoute("dome0700",{{"return entry after treasure",returnCollected,1}});
}
