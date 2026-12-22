void prepareGuideFixture(unsigned trial,const unsigned* progress=nullptr,unsigned progressCount=0) {
    fixtureGuideControl=true;fixtureGuideMessage=false;fixtureGuidePedestal={};fixtureGuideWorkers.clear();fixtureGuidePlaced.clear();fixtureGuidePlayer={};
    load(trialUtilities[trial],trialUtilities[trial].collect);
    resetOwnedPuzzleGuide();
    for(const auto& step:puzzleRoutes[trial].steps) if(step.check) {
        if(step.done.low) declaration(step.done.low,step.done.high);
        if(step.also.low) declaration(step.also.low,step.also.high);
    }
    for(unsigned i=0;i<progressCount;++i) declaration(progress[i],1);
    if(trial==5) for(const auto& row:nav::guide_dome0700) declaration(row.low,row.high);
    put(chunk,0x402,static_cast<uint16_t>(declarations.size()));
    utility_fixture_resources::prepareUtilityResources(ptr(chunk),chunk.data(),chunk.size());
}
void guideRefreshFixtures() {
    prepareGuideFixture(3);fixturePuzzleGuideSync(OwnedGuideAction::Step);
    static nav::Scene observation;observation=*fixtureGuideScene;
    struct WorkerGuard {bool previous=fixtureNativeOwner;WorkerGuard(){fixtureNativeOwner=false;}~WorkerGuard(){fixtureNativeOwner=previous;}} guard;
    const auto binding=[&](unsigned key)->auto& {
        auto& rows=observation.parts[0].bindings;
        for(unsigned i=0;i<rows.count;++i) if(rows.rows[i].binding==key) return rows.rows[i];
        check(false,"refresh fixture binding exists");std::abort();
    };
    const auto read=[&](OwnedGuideAction action=OwnedGuideAction::Step) {
        return puzzleGuideOwned(action,observation,fixtureGuideMesh,fixtureGuideEntities,speechq::Header{},0,0);
    };
    const auto step=[&](unsigned number,OwnedGuideAction action=OwnedGuideAction::Step) {
        return read(action).find(L"Step "+std::to_wstring(number)+L" of")!=std::wstring::npos;
    };
    auto& bridge=binding(0x0c0000ca).value;
    const auto complete=[&] {return read(OwnedGuideAction::Completed);};
    check(complete().empty(),"unchanged bridge stays quiet");
    observation.control=false;bridge=1;
    check(complete()==L"Bridge restored." && complete().empty(),"bridge restoration speaks once during script control");
    observation.control=true;resetOwnedPuzzleGuide();read();
    check(complete().empty(),"loading an already restored bridge stays quiet");
    bridge=0;read();bridge=1;++observation.epoch;
    check(complete().empty(),"a different scene cannot complete the previous bridge");
    bridge=0;--observation.epoch;
    for(unsigned hold=0;hold<4;++hold) {
        resetOwnedPuzzleGuide();read();binding(0x0c0000a3).value=1;
        observation.control=hold!=0;observation.visibleMessage=hold==1;
        observation.pedestal.armed=observation.pedestal.held=hold==2;observation.allowed=hold!=3;
        refreshOwnedPuzzleGuide(observation,true);
        binding(0x0c0000a3).value=0;
        check(step(2,OwnedGuideAction::Expected) && step(1),"held completion advances expected progress without moving selection");
        check(ownedPuzzleGuideActive() && ownedGuideRefreshDeferred()==observation.allowed,"disallowed hold suspends capture but keeps the guide");
        observation.control=observation.allowed=true;observation.visibleMessage=false;observation.pedestal={};
        refreshOwnedPuzzleGuide(observation,hold==3);
        check(step(2) && !ownedGuideRefreshDeferred(),"deferred refresh selects completed progress after native control returns");
    }
    resetOwnedPuzzleGuide();binding(0x0c0000c8).value=1;binding(0x0c000094).value=4;
    check(step(6,OwnedGuideAction::Expected),"refresh restore starts after the revealed sphere pickup");
    observation.cameraValid=true;observation.forward={-.8660254,0,.5};
    check(std::abs(nav::cameraYawDegrees(observation.forward)+60)<.001 && read().find(L"southwest face")!=std::wstring::npos,
        "guide yaw and socket bearing use the same camera before a gradual turn");
    observation.forward={-.98382,0,.17915};
    check(read().find(L"west face")!=std::wstring::npos,"step 6 uses the arrival bearing after the camera turns");
    observation.forward={-.13089,0,.99140};
    check(read().find(L"south face")!=std::wstring::npos,"the same socket is south before the camera turns");
    observation.cameraValid=false;
    // putBack changes expected before the checkpoint scan encounters a missing
    // binding. Removing the put-back evidence then exposes any partial commit.
    binding(0x0c000094).value=0;binding(0x0c00009b).value=4;binding(0x0c0000ca).high=2;
    refreshOwnedPuzzleGuide(observation,true);
    check(ownedPuzzleGuideActive() && ownedGuideRefreshDeferred() && step(6),"missing observation retains selection and schedules recovery");
    binding(0x0c0000ca).high=1;binding(0x0c00009b).value=0;
    refreshOwnedPuzzleGuide(observation);
    check(step(6) && !ownedGuideRefreshDeferred(),"retry restores progress from before the incomplete put-back observation");
    observation.allowed=false;observation.parts[0].guideReady=false;
    for(unsigned i=0;i<16;++i) refreshOwnedPuzzleGuide(observation,true);
    check(ownedPuzzleGuideActive() && !ownedGuideRefreshDeferred(),"long disallowed hold neither spends retries nor sustains capture");
    observation.allowed=observation.parts[0].guideReady=true;refreshOwnedPuzzleGuide(observation,true);
    check(step(6) && !ownedGuideRefreshDeferred(),"next completion resumes the guide after a disallowed hold");
    observation.parts[0].guideReady=false;refreshOwnedPuzzleGuide(observation,true);
    check(ownedPuzzleGuideActive() && ownedGuideRefreshDeferred(),"second missing observation in the epoch retains one retry");
    refreshOwnedPuzzleGuide(observation);
    check(!ownedPuzzleGuideActive() && !ownedGuideRefreshDeferred(),"third missing observation disables the guide and stops deferred capture");
    refreshOwnedPuzzleGuide(observation,true);
    check(!ownedPuzzleGuideActive() && !ownedGuideRefreshDeferred(),"completion cannot restart an exhausted guide");
    observation.parts[0].guideReady=true;read();++observation.epoch;observation.parts[0].span.epoch=observation.epoch;
    refreshOwnedPuzzleGuide(observation);
    check(step(5),"scene change refreshes an active guide without a pending completion");
    observation.parts[0].guideReady=false;
    for(unsigned attempt=1;attempt<=3;++attempt) {
        refreshOwnedPuzzleGuide(observation,true);
        check(ownedPuzzleGuideActive()==(attempt<3) && ownedGuideRefreshDeferred()==(attempt<3),"new epoch receives a fresh three-failure budget");
    }
}
void trialGuideProgressFixtures() {
    using namespace nav;
    const auto read=[](OwnedGuideAction action=OwnedGuideAction::Expected) {return fixturePuzzleGuideSync(action);};
    const auto step=[&](unsigned number,const char* reason) {
        const auto text=read();
        const bool matches=text.find(L"Step "+std::to_wstring(number)+L" of")!=std::wstring::npos;
        if(!matches) std::fwprintf(stderr,L"Expected guide step %u, received [%ls]\n",number,text.c_str());
        check(matches,reason);
    };
    const auto fact=[](unsigned key,int current) {setValue(key,1,current);};
    const auto uncertain=[&](const char* reason) {check(read().find(L"does not identify an exact puzzle step")!=std::wstring::npos,reason);};

    prepareGuideFixture(0,besaidProgress,_countof(besaidProgress));
    fact(0x5c0000d4,1);fact(besaidHeld,2);step(4,"Besaid takes the Glyph Sphere to the door");
    fact(besaidHeld,0);fact(besaidGlyphSource,2);step(3,"Besaid returns to the initial Glyph Sphere source");
    fact(besaidGlyphSource,0);fact(besaidDoor,2);fact(0x5c0000d8,1);step(5,"Besaid follows the planned door pickup");
    fact(besaidDoor,0);fact(besaidHeld,2);step(6,"Besaid keeps progress after the planned pickup");
    fact(besaidDoor,2);fact(besaidHeld,0);step(5,"Besaid can retrieve a sphere put back in the open door");
    fact(besaidDoor,0);fact(besaidHiddenOpened,1);fact(0x5c0000e4,1);fact(besaidHeld,1);
    step(9,"Besaid takes the revealed sphere to the pedestal");
    fact(besaidHeld,0);fact(besaidSphereSource,1);step(8,"Besaid returns to the revealed sphere source after a put-back");
    fact(besaidSphereSource,0);fact(besaidPedestal,1);step(10,"Besaid pedestal placement advances to the Destruction Sphere");
    fact(besaidPedestal,0);fact(besaidHeld,1);step(9,"Besaid pedestal removal before the chest rewinds");
    fact(besaidPedestal,1);fact(besaidHeld,3);step(11,"Besaid carries the Destruction Sphere");
    fact(besaidHeld,0);fact(besaidDestructionSource,3);step(10,"Besaid returns to the Destruction Sphere source");
    fact(besaidDestructionSource,0);fact(0x5c0000e8,1);step(12,"Besaid reveals the chest");
    fact(besaidPedestal,0);fact(besaidHeld,1);step(9,"Besaid pedestal removal immediately after the reveal still rewinds");
    fact(0x01000a70,1);step(9,"Besaid pedestal remains necessary after the chest is collected");
    fact(besaidPedestal,2);
    check(read().find(L"Besaid Sphere must be in the pedestal")!=std::wstring::npos,"another sphere in the pedestal preserves the final prerequisite report");
    fact(besaidPedestal,0);
    fact(besaidHeld,0);fact(besaidSphereSource,1);step(8,"Besaid after chest can recover the sphere at its original source");
    fact(besaidSphereSource,0);fact(besaidPedestal,1);step(13,"Besaid reinsertion resumes the final push with the chest collected");
    check(read(OwnedGuideAction::Step).find(L"Step 1 of 13")!=std::wstring::npos,"rollback leaves manually selected Besaid step alone");

    prepareGuideFixture(1,kilikaProgress,_countof(kilikaProgress));
    fact(kilikaSource,1);step(1,"Kilika expects the original entry sphere");
    fact(kilikaSource,0);fact(kilikaHeld,1);step(2,"Kilika native pickup advances to insertion");
    fact(kilikaSource,1);fact(kilikaHeld,0);step(1,"Kilika source put-back rewinds");
    fact(kilikaSource,0);fact(kilikaDoor,1);step(3,"Kilika follows the planned removal");
    fact(kilikaDoor,0);fact(kilikaHeld,1);fact(kilikaDoorStage,1);
    step(4,"Kilika native door completion hands off to the later tracker");
    fact(0x01000a70,2);step(4,"a collected treasure alone cannot skip the reset Kilika room");

    prepareGuideFixture(2,djoseProgress,_countof(djoseProgress));
    fact(djoseSource1,1);fact(djoseSource2,1);step(1,"Djose expects the first entry sphere");
    fact(djoseSource1,0);fact(djoseHeld,1);step(2,"Djose distinguishes the first held sphere by its source");
    fact(djoseSource1,1);fact(djoseHeld,0);step(1,"Djose first source put-back rewinds");
    fact(djoseSource1,0);fact(djoseDoor1,1);step(3,"Djose first door placement advances to the other pickup");
    fact(djoseDoor1,0);fact(djoseHeld,1);step(2,"Djose removing the first placed sphere rewinds");
    fact(djoseDoor1,1);fact(djoseSource2,0);step(4,"Djose second sphere in hand leaves the first placement passed");
    fact(djoseSource2,1);fact(djoseHeld,0);step(3,"Djose second source put-back rewinds to its own pickup");
    fact(djoseSource2,0);fact(djoseHeld,1);dialogue=1;step(4,"guide advances the completed pickup during a message");
    dialogue=0;step(4,"Djose retries from a complete field observation");
    fact(djoseHeld,0);fact(djoseDoor2,1);fact(djoseDoorOpening,1);uncertain("Djose in-flight doorway does not infer a rollback");
    fact(djoseDoor1,0);fact(djoseDoor2,0);fact(djoseDoorOpen,1);fact(djoseDoorOpening,0);
    step(5,"Djose scripted socket cleanup hands off to the later tracker");
    fact(0x01000a70,4);step(5,"a collected treasure alone cannot skip the reset Djose room");

    for(unsigned trial:{3u,4u,5u}) {
        prepareGuideFixture(trial);
        // The shared loader defaults to Zanarkand's return visit; test first-visit activation.
        if(trial==5) fact(0x20000a00,2768);
        check(read(OwnedGuideAction::Step).find(L"Step 1 of")!=std::wstring::npos,"manual guide still starts at its first step");
        step(1,trial==5?"Zanarkand activation names its start step":"the new tracker starts from its first checked step");
        check(read(OwnedGuideAction::Previous).find(L"Step 1 of")!=std::wstring::npos,"previous still clamps at the first step");
    }
    guideRefreshFixtures();resetOwnedPuzzleGuide();
    std::puts("PASS: all six trial guides, exact Besaid, Kilika and Djose sphere rollback, native door commits, chest checkpoints and manual selection.");
}
