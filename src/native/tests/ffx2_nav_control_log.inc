void poseFailureChecks() {
    using namespace ffx;
    using namespace x2nav;
    Pose pose;PoseFailure failure;
    const auto actor=ptr(Actors);
    put(actor+2,uint8_t{0});
    check(!fieldPose(pose,&failure) && failure==PoseFailure::InactiveActor,"inactive controlled actor diagnostic");
    put(actor+2,uint8_t{1});put(actor+0xc,-431602080.f);
    check(!fieldPose(pose,&failure) && failure==PoseFailure::Position,"invalid position diagnostic");
    put(actor+0xc,0.f);put(actor+0x158,NAN);
    check(!fieldPose(pose,&failure) && failure==PoseFailure::Yaw,"invalid yaw diagnostic");
    put(actor+0x158,0.f);put(target(Ffx2Only::FieldSave),uint16_t{0xffff});
    check(!fieldPose(pose,&failure) && failure==PoseFailure::Room,"invalid room diagnostic");
    put(target(Ffx2Only::FieldSave),uint16_t{185});
    check(fieldPose(pose,&failure) && failure==PoseFailure::None,"recovery clears the failure");
}

void bridgeReturnChecks() {
    using namespace ffx;
    using namespace x2nav;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    const auto sample=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldPadSample))).after;
    const auto ctrl=target(Ffx2Only::FieldController),axes=target(Ffx2Only::FieldAxes);
    cancelWalk();std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();
    Event e;e.epoch=++epoch;automatic=false;focused=true;beacon=false;
    put(target(Ffx2Only::FieldSave),uint16_t{182});put(ctrl,uint8_t{139});
    namedTalkActor("Brother");put(ptr(Actors)+0xc,18.f);put(ptr(Workers)+0x58c,3.14f);
    put(ctrl+0x218,18.f);put(ptr(Workers)+0x594,1.f);
    tick(e);command(VK_OEM_3);command(VK_OEM_5);
    check(spoken==L"Brother is nearby. Turn east to interact." && !currentWalk(),
        "facing away gives a camera bearing toward the talk center");
    put(ptr(Workers)+0x58c,1.f);command(VK_OEM_5);
    oneSpeech(L"Brother is nearby. Turn east to interact.","the native angle boundary is exclusive");
    put(ptr(Workers)+0x58c,6.2f);keys.at(VK_OEM_5)(false);
    put(ptr(Workers)+0x58c,3.14f);spoken.clear();owner=false;prepare(header,packet);owner=true;
    check(spoken==L"Brother is nearby, east. Facing Brother.","wrapped facing comes from the captured worker");
    put(ptr(Workers)+0x58c,NAN);command(VK_OEM_5);
    oneSpeech(L"Brother is nearby, east. Facing unavailable.","missing geometry cannot claim a turn is needed");
    put(ptr(Workers)+0x58c,0.f);put(ptr(Camera)+0x68,0.f);tick(e);command(VK_OEM_5);
    check(spoken==L"Camera direction unavailable.","cut with invalid camera answers the route request");
    put(ptr(Camera)+0x68,1.f);tick(e);packet.clear();keys.at(VK_OEM_5)(false);
    const auto stale=packet;const auto staleHeader=header;
    sites.at(ffx2HookId(ffx2Rva(Ffx2Only::DisableFieldControl))).before(e);
    spoken.clear();owner=false;prepare(staleHeader,stale);owner=true;
    check(spoken==L"Field changed. Request the route again.","withdrawal during preparation gives a reason, never stale directions");
    check(guards.at(VK_OEM_5)(),"Backslash still dispatches during a camera or control gap");
    command(VK_OEM_5);check(spoken==L"Field navigation unavailable.","a missing fresh pose gets an explicit answer");
    put(ctrl+0x218,0.f);
    put(ptr(Actors)+0xc,-16.8f);put(ptr(Actors)+0x14,-96.77f);
    chaseLine("hiku2900",84310,56,37);tick(e);command(VK_OEM_3);
    check(spoken.find(L"Elevator")!=spoken.npos,"select the Bridge elevator before F8");
    menuOpen=true;pumpFfx2Navigation();automatic=true;menuOpen=false;tick(e);
    command(VK_OEM_5);put(axes,uint16_t{0x8080});sample(e);
    const auto first=currentWalk();
    check(first && read<uint16_t>(axes)!=0x8080,"first walk after menu close is engaged");
    // hiku2900 line 54 requests player entry 10 to leave the pilot pad.
    put(ptr(Actors)+0x14,-94.5f);put(ptr(Actors)+0x10,18.98f);tick(e);
    sites.at(ffx2HookId(ffx2Rva(Ffx2Only::DisableFieldControl))).before(e);
    put(axes,uint16_t{0x8080});put(ctrl,uint8_t{137});spoken.clear();tick(e);
    Sleep(640);pumpFfx2Navigation();sample(e);
    check(spoken.find(L"stopped")==spoken.npos && read<uint16_t>(axes)==0x8080,
        "Bridge control withdrawal holds neutral beyond normal grace");
    put(ptr(Actors)+0xc,-16.73f);put(ptr(Actors)+0x10,15.08f);put(ptr(Actors)+0x14,-62.89f);
    put(ctrl,uint8_t{139});sample(e);
    check(read<uint16_t>(axes)==0x8080,"a pad sample alone cannot restore steering");
    packet.clear();tick(e);
    check(!packet.empty() && spoken.empty(),"a 32-unit scripted exit at controller 139 replans instead of a disabled stop");
    owner=false;prepare(header,packet);owner=true;sample(e);
    check(currentWalk() && currentWalk()!=first && read<uint16_t>(axes)!=0x8080,
        "the same elevator resumes from a fresh route without a second Backslash");
    put(axes,uint16_t{0x8080});put(ctrl,uint8_t{137});tick(e);Sleep(640);pumpFfx2Navigation();
    put(ptr(Actors)+0x14,-31.f);put(ctrl,uint8_t{139});packet.clear();tick(e);
    check(!currentWalk() && packet.empty() && spoken==L"Auto walk stopped: player control disabled",
        "the same displacement elsewhere on the Bridge still stops");
    command(VK_OEM_5);sample(e);
    check(currentWalk()!=0,"reactivate walk for manual cancellation");
    put(axes,uint16_t{0x8080});put(ctrl,uint8_t{137});tick(e);Sleep(640);pumpFfx2Navigation();
    put(axes,uint16_t{0x2080});sample(e);put(ctrl,uint8_t{139});tick(e);
    check(!currentWalk() && !nav::awaitingFieldWalk() && read<uint16_t>(axes)==0x2080,
        "manual motion cancels even during the Bridge transition");
    automatic=false;cancelWalk();
}

// The native callback owns only a bounded packet; formatting happens after it returns.
void controlStopLogs() {
    using namespace ffx;
    using namespace x2nav;
    static LogCapture captured;
    static unsigned captures=0;
    const auto axes=target(Ffx2Only::FieldAxes),ctrl=target(Ffx2Only::FieldController);
    const auto reset=[&] {
        cancelWalk();std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();
        ++epoch;automatic=true;focused=true;Pose pose;check(fieldPose(pose),"control log pose");
        observeFieldTick(&pose,epoch);requestWalk();spoken.clear();captures=0;put(axes,uint16_t{0x8080});
    };
    const auto verify=[&](const char* detail) {
        check(captures==1,"field control stop captures one owned log packet");
        owner=false;char text[1024];captured.formatter(captured,text,sizeof text);owner=true;
        check(std::strstr(text,"FFX-2 auto walk stop:") && std::strstr(text,detail),"field control log names the failed condition and values");
        check(spoken==L"Auto walk stopped. Field control changed." && read<uint16_t>(axes)==0x8080,
            "diagnostics preserve stop speech and neutral input");
    };
    logCaptureHandler=[](const LogCapture& p) noexcept {captured=p;++captures;};
    reset();poseFailureChecks();
    observeFieldTick(nullptr,epoch);verify("observeFieldTick field=pose old=1 new=0");
    observeFieldTick(nullptr,epoch);check(captures==1,"idle field observations do not repeat stop logs");
    reset();Pose pose;check(fieldPose(pose),"room-change pose");++pose.room;
    observeFieldTick(&pose,epoch);verify("observeFieldTick field=room old=185 new=186");
    reset();Event event;event.epoch=epoch;focused=false;sampleWalkAxis(event);
    verify("sampleWalkAxis field=gameFocused old=1 new=0");
    reset();event.epoch=epoch;put(target(Ffx2Only::FieldAngleOverride),uint8_t{1});sampleWalkAxis(event);
    verify("sampleWalkAxis field=angle override old=0 new=1");
    reset();event.epoch=epoch;put(target(Ffx2Only::FieldAngleOffset),.5f);sampleWalkAxis(event);
    verify("sampleWalkAxis field=angle offset old=0 new=0.5");
    reset();event.epoch=epoch;put(ctrl+0x1a,uint16_t{7});sampleWalkAxis(event);
    check(captures==0 && spoken.empty(),"missing controller pose holds native input");
    Sleep(640);sampleWalkAxis(event);
    check(captures==1 && spoken==L"Auto walk stopped: player control disabled","pad expiry uses FFX control reason");
    check(captured.count<=LogArgumentLimit,"control diagnostic fits bounded logger");
    owner=false;char text[1024];captured.formatter(captured,text,sizeof text);owner=true;
    check(std::strstr(text,"controller-state=3 controller-flags=7 pose-test=controller"),"failed pose retains raw controller values");

    const auto tick=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    const auto disable=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::DisableFieldControl))).before;
    reset();event.epoch=epoch;put(ctrl,uint8_t{139});tick(event);disable(event);
    check(currentWalk() && spoken.empty(),"the disable pre-hook alone is not proof of lost control");
    Sleep(640);pumpFfx2Navigation();
    check(!currentWalk() && spoken==L"Auto walk stopped: player control disabled" && captures==1,
        "a real control withdrawal expires even with no more field or pad callbacks");
    owner=false;captured.formatter(captured,text,sizeof text);owner=true;
    check(std::strstr(text,"pose-test=field control transition"),"withdrawal diagnostic identifies the pre-hook");
    reset();event.epoch=epoch;disable(event);put(target(Ffx2Only::ControlledActor),ptr(Actors)+0x910);tick(event);
    verify("observeFieldTick field=actor");
    reset();event.epoch=epoch;
    const auto beforeGap=fieldRevision();
    put(target(Ffx2Only::ControlledActor),uintptr_t{0});
    tick(event);
    check(fieldRevision()==beforeGap && recentField(epoch) && spoken.empty(),
        "one missing controlled actor tick preserves the walk through the field gap");
    put(axes,uint16_t{0x8080});Event gapEvent;gapEvent.epoch=epoch;sampleWalkAxis(gapEvent);
    check(read<uint16_t>(axes)==0x8080 && spoken.empty(),
        "pad sample during a brief missing pose does not write axes or cancel the walk");
    put(target(Ffx2Only::ControlledActor),ptr(Actors));tick(event);
    check(fieldRevision()==beforeGap && recentField(epoch) && spoken.empty() && cancelWalk(),
        "same-actor recovery after one missing movement tick keeps the walk");

    reset();event.epoch=epoch;
    put(target(Ffx2Only::ControlledActor),uintptr_t{0});
    tick(event);
    Sleep(640);
    tick(event);
    check(!recentField(epoch) && spoken==L"Auto walk stopped: player control disabled",
        "missing controlled actor beyond 600 ms stops with the FFX control reason");
    owner=false;captured.formatter(captured,text,sizeof text);owner=true;
    check(captures==1 && std::strstr(text,"pose-test=controlled actor null"),"stop log identifies the missing actor");
    reset();event.epoch=epoch;put(target(Ffx2Only::ControlledActor),uintptr_t{0});tick(event);
    put(axes,uint16_t{0x2080});sampleWalkAxis(event);
    check(spoken==L"Auto walk stopped." && read<uint16_t>(axes)==0x2080,"manual input cancels during grace");
    reset();event.epoch=epoch;put(target(Ffx2Only::ControlledActor),uintptr_t{0});tick(event);
    put(target(Ffx2Only::FieldSave),uint16_t{186});tick(event);
    verify("observeFieldTick field=room old=185 new=186");
    logCaptureHandler=nullptr;cancelWalk();automatic=false;
}

void cloisterLift() {
    using Key=Ffx2Only;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Key::FieldMovement))).after;
    const auto ctrl=target(Key::FieldController),room=target(Key::FieldSave);
    const auto actor=target(Key::ControlledActor),first=ptr(Actors);
    const auto before=arrivals;
    Event event;event.epoch=epoch;
    put(room,uint16_t{153});tick(event);
    packet.clear();speechCalls.clear();
    put(ctrl,uint8_t{137});put(actor,uintptr_t{0});tick(event);tick(event);
    check(packet.empty() && speechCalls.empty(),"the lift hold itself says nothing");
    put(ctrl,uint8_t{3});put(actor,first);put(first+0xc,33.f);tick(event);
    check(arrivals==before+2 && speechCalls.empty() && packetDomain==speechq::Ffx2NavigationDomain &&
          !packet.empty(),"displaced return preserves ordinary arrival and queues lift speech");
    owner=false;prepare(header,packet);owner=true;
    check(speechCalls.size()==1 && speechCalls[0].text==L"Lift crossing ended." && !speechCalls[0].interrupt,
          "lift return speaks once without interrupting arrival");
    packet.clear();tick(event);
    check(packet.empty(),"continued field movement does not repeat the lift cue");
    put(ctrl,uint8_t{137});tick(event);put(ctrl,uint8_t{3});tick(event);
    check(packet.empty(),"a control hold without travel is silent");
    put(ctrl,uint8_t{136});tick(event);put(ctrl,uint8_t{3});put(first+0xc,0.f);tick(event);
    check(packet.empty(),"a different controller state cannot arm a lift return");
    put(ctrl,uint8_t{137});tick(event);put(room,uint16_t{185});tick(event);
    put(ctrl,uint8_t{3});put(room,uint16_t{153});put(first+0xc,33.f);tick(event);
    check(packet.empty(),"another room during the hold retires the cue");
    put(ctrl,uint8_t{137});tick(event);++epoch;event.epoch=epoch;
    put(ctrl,uint8_t{3});put(first+0xc,0.f);tick(event);
    check(packet.empty(),"a generation change retires the cue");
    put(room,uint16_t{185});tick(event);
}

void crowdedField() {
    using Key=Ffx2Only;
    const auto count=target(Key::FieldActorCount);
    const auto slot=ptr(Workers)+0x9c;
    const auto original=ptr(Actors)+0x910;
    const auto high=ptr(Actors)+149*0x910;
    std::memcpy(reinterpret_cast<void*>(high),reinterpret_cast<const void*>(original),0x910);
    put(count,150u);put(slot,high);
    command(VK_OEM_3);command(VK_OEM_6);
    check(spoken.find(L"Person 1,")==0,"a 150-actor field exposes a Talk target from slot 149");
    x2nav::Pose pose;
    put(count,512u);
    check(x2nav::fieldPose(pose) && pose.count==512,"field pose accepts the full supported actor count");
    put(count,513u);
    check(!x2nav::fieldPose(pose),"the actor bound remains enforced");
    put(count,2u);put(slot,original);
}
