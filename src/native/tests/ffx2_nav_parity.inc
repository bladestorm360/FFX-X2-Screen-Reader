// Drive the registered callbacks against the same synthetic field as the walker.
void parityChecks() {
    using Key=Ffx2Only;
    std::fill(memory.begin(),memory.end(),uint8_t{});
    sceneData();automatic=false;focused=true;navigationCaptureAllowed=true;
    Event event;event.epoch=++epoch;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Key::FieldMovement))).after;
    const auto disable=sites.at(ffx2HookId(ffx2Rva(Key::DisableFieldControl))).before;
    const auto sample=sites.at(ffx2HookId(ffx2Rva(Key::FieldPadSample))).after;
    const auto axes=target(Key::FieldAxes);
    auto move=[&] {
        packet.clear();tick(event);
        if(!packet.empty()) {owner=false;prepare(header,packet);owner=true;}
    };
    move();beacon=true;
    check(guards.count('G') && guards.at('G')(),"G is bound in a controlled field");
    installTextPlans();
    for(unsigned gil:{0u,34567u,999999999u,1000000000u}) {
        packet.clear();spoken.clear();put(ptr(0x9ffce8),gil);keys.at('G')(false);
        put(ptr(0x9ffce8),0u);
        if(gil>999999999) {check(packet.empty() && !spoken.empty(),"G rejects a corrupt balance");continue;}
        check(packetDomain==speechq::TextPlanDomain && !packet.empty(),"G uses shared speech preparation");
        owner=false;receivers.at(packetDomain)(header,packet);owner=true;
        check(spoken==std::to_wstring(gil)+L" Gil","G reads the captured wallet amount, including zero");
    }
    put(target(Key::BattlePhase),uint8_t{1});check(!guards.at('G')(),"battle releases G");
    put(target(Key::BattlePhase),uint8_t{0});
    check(guards.count('U') && guards.at('U')(),"U is bound in a controlled field");
    const auto root=ptr(Root),tri=root+0x80,vtx=root+0xc0;
    put(root+0xa,int16_t{6});put(root+0x38,int16_t{2});put(target(Key::FloorCount),2);
    put(tri+16,RawNavigationTriangle{{3,4,5},{-1,-1,-1},0});
    put(vtx+24,RawNavigationVertex{{150,0,-100,0}});put(vtx+32,RawNavigationVertex{{350,0,-100,0}});
    put(vtx+40,RawNavigationVertex{{250,0,100,0}});
    put(ptr(Workers)+0x558,250.f);put(ptr(Actors)+0x910+0xc,250.f);
    command(VK_OEM_3);command(VK_OEM_6);check(spoken.find(L"Person 1,")!=spoken.npos,"disconnected NPC starts listed");
    command('U');
    check(hideUnreachable && speechCalls.size()==2 && speechCalls[0].text.find(L"Hide unreachable destinations: On")==0 &&
        !speechCalls[1].interrupt && spoken.find(L"Exit 1")!=spoken.npos,"U hides disconnected NPC and announces the remaining row");
    command(VK_OEM_6);check(spoken.find(L"Exit 1")!=spoken.npos,"browsing respects filter");
    put(target(Key::FloorCount),0);command(VK_OEM_3);command(VK_OEM_6);
    check(spoken.find(L"Person 1,")!=spoken.npos,"missing floor keeps every destination");
    command('U');check(!hideUnreachable && spoken.find(L"Person 1,")!=spoken.npos,"turning off retains the selected identity");
    sceneData();move();
    withdrawDuringFilter=disable;
    const auto beforeFilter=x2nav::fieldRevision();
    command('U');
    withdrawDuringFilter=nullptr;
    check(x2nav::fieldRevision()!=beforeFilter && hideUnreachable,"control withdrawal overlaps the applied filter toggle");
    oneSpeech(L"Hide unreachable destinations: On","interrupted reachability still announces the new filter state");
    move();command('U');
    command(VK_OEM_3);
    check(lastAudio.active && lastAudio.beacon && lastAudio.front>.99f && lastAudio.steps>0,
        "scan starts the forward route beacon");
    command(VK_OEM_6);
    check(lastAudio.beacon && lastAudio.pan>.99f,"next destination replaces the beacon");
    put(ptr(Camera)+0x60,-1.f);put(ptr(Camera)+0x68,0.f);move();
    check(lastAudio.beacon && lastAudio.front<-.99f,"camera change puts the beacon behind");
    put(ptr(Actors)+0xc,18.f);move();move();
    check(chimes==1 && !lastAudio.beacon && spoken.find(L"route destination reached")!=spoken.npos,
        "manual arrival speaks and chimes once");
    put(ptr(Actors)+0xc,0.f);arrivalSound=false;command(VK_OEM_5);
    put(ptr(Actors)+0xc,18.f);move();
    check(chimes==1,"arrival setting silences the chime");
    put(ptr(Actors)+0xc,0.f);arrivalSound=true;command(VK_OEM_5);
    packet.clear();tick(event);const auto stale=packet;const auto oldHeader=header;
    disable(event);owner=false;prepare(oldHeader,stale);owner=true;
    check(!lastAudio.active,"withdrawal fences a queued beacon");
    move();command('P');
    check(spoken.find(L"Person 1:")==0,"same-room control return remembers selection");
    beacon=false;move();check(!lastAudio.beacon,"beacon off silences the selected route");
    walls=true;put(ptr(Actors)+0x14,-94.f);move();
    owner=false;drainWallCuesForTest();owner=true;
    check(copiedWallCues()!=0,"wall-only feedback uses the captured X-2 floor");
    disable(event);check(!copiedWallCues(),"control loss retires the wall mask");
    walls=false;put(ptr(Actors)+0x14,0.f);put(ptr(Camera)+0x60,0.f);put(ptr(Camera)+0x68,1.f);
    move();automatic=true;command(VK_OEM_5);put(axes,uint16_t{0x8080});sample(event);
    check(read<uint16_t>(axes)!=0x8080,"walk active before encounter");
    put(axes,uint16_t{0x8080});disable(event);
    put(ptr(0x9f68a0),uint8_t{4});move();sample(event);
    check(!guards.at(VK_OEM_5)() && !guards.at(VK_OEM_3)() && read<uint16_t>(axes)==0x8080,
        "battle blocks scans, routes and assisted axes");
    event.epoch=++epoch;put(ptr(0x9f68a0),uint8_t{});move();sample(event);
    check(read<uint16_t>(axes)==0x8080,"battle return waits for stable control");
    move();sample(event);
    if(read<uint16_t>(axes)==0x8080)
        std::printf("Resume diagnostic: pending=%d request=%u speech=%ls\n",nav::awaitingFieldWalk(),x2nav::currentWalk(),spoken.c_str());
    check(read<uint8_t>(axes+1)>128,"same room and authored destination resume after reload");
    command(VK_OEM_5);put(axes,uint16_t{0x8080});sample(event);
    check(read<uint16_t>(axes)==0x8080,"backslash cancels the resumed walk");

    // With the beacon off the camera remembers the spoken destination only
    // for this field visit. Changing rooms must retire the old voice too.
    command(VK_OEM_3);command(VK_OEM_6);
    put(ptr(Camera)+0x60,1.f);put(ptr(Camera)+0x68,0.f);move();
    check(spoken.find(L"Camera changed. Person 1 now north")!=spoken.npos,"camera cut remembers a spoken row without a route");
    beacon=true;move();
    check(lastAudio.beacon,"enabling the beacon uses the existing selection");
    put(target(Key::FieldSave),uint16_t{186});move();
    check(!lastAudio.active,"room change without a disable callback silences the previous field");
    put(target(Key::FieldSave),uint16_t{185});move();
    command(VK_OEM_5);check(spoken==L"Select a destination first.","room round trip never restores old selection");

    auto encounter=[&] {
        command(VK_OEM_3);command(VK_OEM_6);command(VK_OEM_5);
        put(axes,uint16_t{0x8080});sample(event);check(read<uint16_t>(axes)!=0x8080,"engaged before battle pump");
        put(axes,uint16_t{0x8080});put(ptr(0x9f68a0),uint8_t{5});pumpFfx2Navigation();
        check(nav::awaitingFieldWalk() && !lastAudio.active,"input pump sees battle without field ticks");
        put(ptr(0x9f68a0),uint8_t{});move();
    };
    encounter();put(axes,uint16_t{0x8080+80});sample(event);
    check(!nav::awaitingFieldWalk(),"manual movement on return cancels resume");
    encounter();put(ptr(Actors)+0xc,23.f);move();
    check(!nav::awaitingFieldWalk(),"drift beyond two steps drops resume");
    put(ptr(Actors)+0xc,0.f);move();
    encounter();put(target(Key::FieldSave),uint16_t{186});move();
    check(!nav::awaitingFieldWalk(),"a different room drops resume");
    put(target(Key::FieldSave),uint16_t{185});move();
    encounter();automatic=false;move();check(!nav::awaitingFieldWalk(),"turning Auto walk off cancels resume");
    automatic=true;command(VK_OEM_3);command(VK_OEM_6);command(VK_OEM_5);
    put(axes,uint16_t{0x8080});sample(event);
    const auto prior=chimes;
    move();check(lastAudio.beacon,"route beacon is active outside talk range");
    // The control setter fires before the actor is cleared. Its pre-hook
    // still sees a valid controller, even on a one-tick actor re-selection.
    put(target(Key::FieldController),uint8_t{139});
    const auto walking=x2nav::currentWalk();
    put(axes,uint16_t{0x8080});spoken.clear();disable(event);
    check(walking && x2nav::currentWalk()==walking && spoken.empty() && !lastAudio.active,
        "pilot-pad withdrawal holds the route, silence and neutral input");
    sample(event);
    check(read<uint16_t>(axes)==0x8080,"pad cannot steer from a pre-withdrawal pose");
    put(target(Key::ControlledActor),uintptr_t{0});move();sample(event);
    check(x2nav::currentWalk()==walking && read<uint16_t>(axes)==0x8080 && chimes==prior,
        "missing actor on the pad cannot steer or claim arrival");
    put(target(Key::ControlledActor),ptr(Actors));move();
    check(lastAudio.beacon,"same-actor recovery resumes the existing beacon");
    put(ptr(Actors)+0xc,12.f);put(axes,uint16_t{0x8080});sample(event);
    move();check(chimes==prior,"auto walk does not chime at initial range");
    disable(event);move();
    check(lastAudio.active && chimes==prior && spoken.empty(),"withdrawal inside talk range still requires a settled arrival");
    put(ptr(Actors)+0xc,27.f);
    check(waitForArrival([&] {put(axes,uint16_t{0x8080});sample(event);move();}),"walker confirms the settled talk approach");
    move();check(chimes==prior+1 && spoken==L"Arrived.","settled auto walk chimes once with one arrival line");
}

void pilotPadChecks() {
    using namespace x2nav;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    const auto sample=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldPadSample))).after;
    const auto disable=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::DisableFieldControl))).before;
    const auto axes=target(Ffx2Only::FieldAxes),ctrl=target(Ffx2Only::FieldController);
    Event event;
    static LogCapture logs[2];
    static unsigned captures;
    logCaptureHandler=[](const LogCapture& p) noexcept {
        if(captures<2) logs[captures]=p;
        ++captures;
    };
    auto loggedAt=[&](unsigned index,const char* fragment) {
        check(index<captures && index<2 && logs[index].count<=LogArgumentLimit,"bounded pilot diagnostic");
        owner=false;char line[1024];logs[index].formatter(logs[index],line,sizeof line);owner=true;
        return std::strstr(line,fragment)!=nullptr;
    };
    enum First {Movement,Pump,Pad};
    auto move=[&](First first=Movement) {
        packet.clear();
        if(first==Pump) pumpFfx2Navigation();
        else if(first==Pad) sample(event);
        else tick(event);
        if(!packet.empty()) {owner=false;prepare(header,packet);owner=true;}
    };
    unsigned prior=0;
    const auto worker=ptr(Workers),player=worker+0xb98;
    auto start=[&](const char* name,uint16_t room,bool withdraw) {
        cancelWalk();std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();namedTalkActor(name);
        if(!name[0]) std::memcpy(reinterpret_cast<void*>(ptr(0x2a000)),"f001",5);
        if(withdraw) {
            // Replace the unused crossing with the player's type-1 worker.
            put(ctrl+0x14,uint16_t{});put(ctrl+0xa,uint16_t{1});
            put(ptr(Chunk)+0xc0,uint8_t{1});put(ptr(Chunk)+0x3c,0xc0u);
            put(player+0x2e,uint16_t{1});put(player+0xaa,uint8_t{1});
            put(player+0x34,uint16_t{0x2a0});put(player+0x9c,ptr(Actors));
        }
        event.epoch=++epoch;beacon=true;automatic=true;arrivalSound=true;
        put(target(Ffx2Only::FieldSave),room);put(ctrl,uint8_t{139});put(ptr(Actors)+0xc,-45.f);
        move();command(VK_OEM_3);command(VK_OEM_5);
        check(spoken.find(L"Auto walk.")==0,"adopt a route before the scripted interruption");
        put(axes,uint16_t{0x8080});sample(event);
        check(read<uint16_t>(axes)!=0x8080,"approach is steering before loss of control");
        prior=chimes;
    };
    auto approach=[&](const char* name,uint16_t room,float distance,bool withdraw=false) {
        start(name,room,withdraw);
        if(withdraw) {put(ptr(Camera)+0x60,1.f);put(ptr(Camera)+0x68,0.f);}
        put(ptr(Actors)+0xc,30.f-distance);move();prior=chimes;
        if(withdraw && room==182) check(spoken.find(L"Route to Brother:")==0,"camera cut before the pad");
        put(axes,uint16_t{0x8080});spoken.clear();speechCalls.clear();captures=0;disable(event);
        if(withdraw) {
            // 0x32c890 clears the global first, leaving worker +0x9c bound.
            put(target(Ffx2Only::ControlledActor),uintptr_t{});put(player+0x34,uint16_t{0x280});
        }
        put(ctrl,uint8_t{137});move();sample(event);
        check(currentWalk() && spoken.empty() && read<uint16_t>(axes)==0x8080,"controller gap holds neutral input");
        Sleep(640);
    };
    auto stopped=[&](const char* detail,First first=Movement) {
        move(first);
        check(!currentWalk() && !arrivedWalk() && chimes==prior && read<uint16_t>(axes)==0x8080 &&
            spoken==L"Auto walk stopped: player control disabled",detail);
    };
    start("Brother",182,false);put(worker+0xab,uint8_t{});put(axes,uint16_t{0x8080});sample(event);
    check(!currentWalk() && !arrivedWalk() && chimes==prior && read<uint16_t>(axes)==0x8080 &&
        spoken==L"Auto walk stopped. The destination or floor changed." && loggedAt(0,"field=target enabled"),
        "a disabled Brother still stops ordinary walking");
    approach("",179,50.f,true);stopped("Gagazet Save Sphere at 137 cannot announce arrival",Pump);
    check(captures==1 && loggedAt(0,"auto walk stop: checkWalkGap") && loggedAt(0,"room=179") && loggedAt(0,"pilot=0"),
        "ordinary expiry logs only the control stop");
    approach("Brother",182,50.f);put(ctrl,uint8_t{129});stopped("unrecognized control loss near Brother stops");
    approach("Brother",182,50.f,true);put(ctrl+0xa,uint16_t{0xffff});move(Pump);move();move(Pad);move(Pump);
    check(!currentWalk() && !arrivedWalk() && chimes==prior && captures==2 &&
        loggedAt(0,"pilot pad declined: reason=player worker") && loggedAt(0,"controller=137") &&
        loggedAt(1,"auto walk stop: checkWalkGap"),"no player worker logs one decline and the actual expiry site");
    approach("Brother",182,50.f,true);put(player+0x9c,ptr(Actors)+0x910);
    stopped("a rebound player worker cannot substitute another live actor");
    approach("Brother",182,50.f,true);put(player+0x2e,uint16_t{0});
    stopped("a different script local cannot supply the player pose");
    approach("Brother",182,50.f,true);put(target(Ffx2Only::ControlledActor),ptr(Actors)+0x910);
    stopped("a player worker cannot override a different controlled actor");
    approach("Brother",182,50.f,true);put(ptr(Actors)+2,uint8_t{});
    stopped("a worker cannot revive an inactive player");
    approach("Brother",182,50.f,true);put(ptr(Actors)+0xc,-30.f);
    stopped("a withdrawn actor moving off the pad cannot use the last good position");
    check(captures==2 && loggedAt(0,"reason=distance") && loggedAt(0,"steps=5.39"),"decline reports live distance");
    auto replaced=[&](auto mutate,const char* reason) {
        approach("Brother",182,50.f,true);put(worker+0xab,uint8_t{});mutate();
        stopped("disabled talk must not mask a changed pilot identity or shape",Pump);
        check(captures==2 && loggedAt(0,reason),reason);
    };
    const auto actor=ptr(Actors)+0x910;
    replaced([&]{put(worker,ptr(Chunk)+0xc0);},"reason=target header");
    replaced([&]{put(worker+4,ptr(Chunk)+4);},"reason=target chunk");
    replaced([&]{put(worker+0x44,ptr(Chunk)+0x350);},"reason=target callback");
    replaced([&]{put(worker+0x9c,ptr(Actors));},"reason=target actor ");
    replaced([&]{put(actor+2,uint8_t{});},"reason=target actor live");
    replaced([&]{put(actor,uint16_t{1});},"reason=target model");
    replaced([&]{put(worker+0x558+0x40,21.f);},"reason=talk range");
    replaced([&]{put(worker+0x558,31.f);},"reason=talk center XZ displacement");
    replaced([&]{put(actor+0xc,31.f);},"reason=target position XZ displacement");
    replaced([&]{put(ptr(Actors)+0xc,-25.64f);put(actor+0xc,30.05f);},"reason=distance");
    for(auto state:{uint8_t{137},uint8_t{139}}) {
        auto gap=[&](const char* name="Brother",uint16_t room=182) {
            approach(name,room,50.f);put(ctrl,state);
        };
        auto disabled=[&](const char* name="Brother",uint16_t room=182) {
            gap(name,room);put(worker+0xab,uint8_t{});
        };
        gap();put(ptr(Actors)+0xc,-30.f);stopped("moving beyond five steps during the gap stops");
        gap("Paine");stopped("a different Bridge NPC has no pad arrival");
        gap("Brother",185);stopped("the same label in another room is not the pilot");
        disabled();put(ptr(Actors)+0xc,-25.66f);stopped("a disabled pilot just beyond five steps still stops");
        check(captures==2 && loggedAt(0,"reason=distance"),"disabled talk still requires a fresh distance");
        disabled("Paine");stopped("a disabled Bridge NPC has no pad arrival");
        disabled("Brother",185);stopped("the same disabled label in another room is not the pilot");
        disabled();put(worker+0x2e,uint16_t{3});stopped("a disabled replacement cannot finish the approach");
        check(captures==2 && loggedAt(0,"reason=destination id"),"target decline names the failed comparison");
        gap();put(target(Ffx2Only::ControlledActor),ptr(Actors)+0x910);
        stopped("a different controlled actor cannot finish the approach");
        gap();put(target(Ffx2Only::FloorScale),2.f);stopped("a changed collision floor cannot finish the approach");
        check(captures==2 && loggedAt(0,"reason=floor scale"),"floor decline names the failed comparison");
        gap();put(ctrl+0x1a,uint16_t{1});move(Pump);
        check(!arrivedWalk() && !currentWalk() && chimes==prior && spoken==L"Auto walk stopped: player control disabled",
            "a stale controller failure must be rechecked against live flags in the pump");
        gap();put(axes,uint16_t{0x2080});move(Pad);
        check(!arrivedWalk() && !currentWalk() && chimes==prior && spoken==L"Auto walk stopped." && read<uint16_t>(axes)==0x2080,
            "manual input takes priority over a late pilot pad arrival");
        for(bool talkDisabled:{true,false}) for(bool withdraw:{true,false}) for(auto first:{Pump,Movement,Pad}) {
            approach("Brother",182,withdraw || first==Pump?60.f:50.f,withdraw);
            put(ctrl,state);const auto request=currentWalk();
            put(ptr(Actors)+0xc,-20.f); // The script can move the player into range after withdrawal.
            if(talkDisabled) {
                if(first==Pump) put(worker+0xab,uint8_t{});
                else if(first==Movement) put(worker+0x34,uint16_t(withdraw?0:0x280));
                else if(withdraw) put(worker+0x36,uint8_t{8});
                else put(worker+0xaa,uint8_t{});
            }
            Pose ordinary;
            if(withdraw) check(!fieldPose(ordinary),"normal navigation still needs the controlled actor");
            owner=false;pumpFfx2Navigation();owner=true;
            check(currentWalk()==request && spoken.empty(),"a non-owner pump cannot decide a field gap");
            move(first);
            if(talkDisabled) check(arrivedWalk()==request && spoken==L"Arrived." && chimes==prior+1,
                "a disabled but unchanged Brother on the pad confirms speech and chime at expiry");
            if(withdraw) check(arrivedWalk()==request && chimes==prior+1,
                "withdrawal clears ControlledActor but the player worker still places Yuna on the pilot pad");
            move(Pad);move();
            check(captures==1 && loggedAt(0,"pilot pad arrival:") && loggedAt(0,"steps=4.49") &&
                loggedAt(0,withdraw?"source=player-worker":"source=controlled"),"arrival identifies its fresh pose");
            if(talkDisabled && first==Pump) check(loggedAt(0,"talk-state=0x0080 flags36=0x00 aa=0x01 ab=0x00"),
                "the arrival log identifies a cleared talk flag");
            check(!currentWalk() && arrivedWalk()==request && !nav::awaitingFieldWalk() && read<uint16_t>(axes)==0x8080,
                "arrival 4.5 steps from Brother completes without steering or battle resume");
            check(spoken==L"Arrived." && speechCalls.size()==1,"the pilot pad confirms arrival once");
            check(chimes==prior+1 && lastAudio.active && !lastAudio.beacon,
                "the confirmed pilot pad arrival chimes once even while control stays at 137");
            if(withdraw || state==137) {
                check(!recentField(epoch) && !guards.at('P')() && guards.at(VK_OEM_3)(),
                    "the arrival pose allows a scan refusal but cannot restore field navigation");
                put(target(Ffx2Only::ControlledActor),ptr(Actors));put(ctrl,uint8_t{139});move();move(Pad);move();
                check(chimes==prior+1 && speechCalls.size()==1 && read<uint16_t>(axes)==0x8080 &&
                    !nav::awaitingFieldWalk() && !lastAudio.beacon,"control return cannot replay the arrival or resume walking");
            }
        }
    }
    logCaptureHandler=nullptr;
}
