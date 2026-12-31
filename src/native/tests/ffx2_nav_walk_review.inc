#pragma once

template<class Sample> bool waitForArrival(Sample sample) {
    const auto started=GetTickCount64();
    while(spoken!=L"Arrived." && GetTickCount64()-started<900) {Sleep(20);sample();}
    if(spoken!=L"Arrived.") std::printf("Arrival wait ended with speech: %ls\n",spoken.c_str());
    return spoken==L"Arrived.";
}

void movingTargetReview() {
    using namespace ffx;
    using namespace x2nav;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    const auto axis=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldPadSample))).after;
    const auto actor=ptr(Actors)+0x910,worker=ptr(Workers),axes=target(Ffx2Only::FieldAxes);
    Event event;
    const auto sample=[&] {put(axes,uint16_t{0x8080});tick(event);axis(event);};
    const auto reset=[&] {
        cancelWalk();std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();
        event.epoch=++epoch;automatic=true;focused=true;navigationCaptureAllowed=true;
        put(worker+0xb98+0xab,uint8_t{});packet.clear();spoken.clear();
    };
    const auto moveTarget=[&](float x,float z) {
        put(actor+0xc,x);put(actor+0x14,z);put(worker+0x558,x);put(worker+0x560,z);
    };
    const auto complete=[&] {
        check(!packet.empty(),"review fixture has an owned refresh");
        const auto pending=packet;packet.clear();owner=false;prepare(header,pending);owner=true;
    };
    const auto settleArrival=[&] {
        return waitForArrival([&] {sample();if(!packet.empty()) complete();}) && read<uint16_t>(axes)==0x8080;
    };
    // An L-shaped floor keeps a near portal in every worker-generated replan.
    reset();
    const auto data=ptr(Root)+0x30,tri=ptr(Root)+0x80,vtx=ptr(Root)+0xc0;
    const RawNavigationVertex vertices[]={{{-20,0,-2,0}},{{1,0,-2,0}},{{1,0,40,0}},
        {{-1,0,40,0}},{{-1,0,2,0}},{{-20,0,2,0}}};
    const RawNavigationTriangle triangles[]={{{0,1,4},{1,2,-1},0},{{0,4,5},{0,-1,-1},0},
        {{1,2,4},{0,3,-1},0},{{2,3,4},{2,-1,-1},0}};
    put(data+8,int16_t{4});put(target(Ffx2Only::FloorCount),4);put(ptr(Root)+0xa,int16_t{6});
    std::memcpy(reinterpret_cast<void*>(tri),triangles,sizeof triangles);
    std::memcpy(reinterpret_cast<void*>(vtx),vertices,sizeof vertices);
    put(ptr(Actors)+0xc,-1.5f);put(ptr(Actors)+0x14,0.f);moveTarget(0.f,30.f);
    Pose pose;Targets targets{};static Floor floor;
    check(fieldPose(pose) && fieldTargets(pose,targets) && targets.count==1 && captureFloor(floor,pose.actor),
        "corner fixture captures owned floor and target");
    tick(event);
    owner=false;
    auto zone=fieldEntities(pose,targets).front().zone;
    const auto mesh=decodeFloor(floor,pose.floor,pose.player);
    const auto route=interactionRoute(mesh,pose.player,zone);
    check(route.size()==3 && distanceXZ(route[1],pose.player)<=2,"corner fixture has three points with a near leading waypoint");
    const auto request=requestWalk();
    check(offerWalk(request,epoch,GetTickCount64(),pose,targets.rows[0],floor,route,zone),"corner route offered");
    owner=true;sample();check(spoken.empty(),"corner route starts under current field control");
    // The timeout began no later than `started`. Unrenewed, every sample that did not stop began
    // less than 1500 ms after it, however slowly the loop runs.
    const auto started=GetTickCount64();
    auto quiet=started;
    bool blocked=false;
    const auto timedSample=[&] {const auto before=GetTickCount64();sample();if(spoken.empty()) quiet=before;};
    for(unsigned i=0;i<24;++i) {
        moveTarget(0.f,30.f+.5f*(i%2));timedSample();
        if(!packet.empty()) complete();
        Sleep(80);timedSample();
        if(spoken==L"Auto walk stopped. Movement blocked.") {blocked=true;break;}
        if(read<uint16_t>(axes)==0x8080)
            std::printf("Corner sample %u, elapsed %llu ms, speech: %ls\n",i,GetTickCount64()-started,spoken.c_str());
        check(read<uint16_t>(axes)!=0x8080,"three-point replan steers in the adoption sample");
    }
    check(blocked && quiet-started<1500,"near leading waypoints cannot renew the stationary-player timeout");

    // A wandering 40-unit talk zone must retain one step of room for the next Enter.
    reset();put(worker+0x558+0x40,40.f);moveTarget(50.f,0.f);
    sample();command(VK_OEM_3);command(VK_OEM_5);sample();spoken.clear();packet.clear();
    put(ptr(Actors)+0xc,11.f);put(target(Ffx2Only::FieldController)+0x218,11.f);
    moveTarget(50.5f,0.f);sample();
    check(spoken.empty() && read<uint8_t>(axes+1)>128,
        "wandering target at range minus 0.5 keeps steering instead of arriving");
    complete();
    put(ptr(Actors)+0xc,22.f);put(target(Ffx2Only::FieldController)+0x218,22.f);
    put(worker+0x558+0x34,3.1416f);moveTarget(50.f,0.f);sample();
    check(spoken.empty() && read<uint8_t>(axes+1)>128,"inside one-step margin still requires current facing");
    put(worker+0x558+0x34,0.f);sample();
    check(spoken.empty() && read<uint16_t>(axes)==0x8080,"inside one-step margin begins neutral settling");
    check(settleArrival(),"inside one-step margin and facing arrives after settling");
    moveTarget(55.f,0.f);sample();
    check(55.f-22.f<40.f && read<uint16_t>(axes)==0x8080,"five-unit drift retains talk range without restarting");

    // The old endpoint can be far away even though the live talk zone contains the player.
    reset();put(worker+0x558+0x40,40.f);moveTarget(50.f,0.f);
    sample();command(VK_OEM_3);command(VK_OEM_5);sample();spoken.clear();packet.clear();
    moveTarget(49.5f,0.f);sample();complete();
    put(ptr(Actors)+0xc,25.f);put(target(Ffx2Only::FieldController)+0x218,25.f);
    moveTarget(49.f,0.f);sample();
    check(spoken.empty() && read<uint16_t>(axes)==0x8080,
        "NPC drift inside live range begins neutral settling with a pending replan");
    check(settleArrival(),"NPC drifting every frame arrives inside live 40-unit talk range with pending replans");
    moveTarget(48.5f,0.f);sample();
    check(read<uint16_t>(axes)==0x8080,"drift after arrival cannot restart steering");

    reset();put(worker+0x558+0x40,40.f);moveTarget(50.f,0.f);
    sample();command(VK_OEM_3);command(VK_OEM_5);sample();spoken.clear();packet.clear();
    put(ptr(Actors)+0xc,11.f);put(target(Ffx2Only::FieldController)+0x218,11.f);
    moveTarget(51.f,0.f);sample();
    check(spoken.empty(),"old talk range cannot announce arrival outside the refreshed strict range");
    complete();sample();
    put(ptr(Actors)+0xc,25.f);put(target(Ffx2Only::FieldController)+0x218,25.f);
    put(worker+0x558+0x34,3.1416f);moveTarget(50.5f,0.f);sample();complete();sample();
    check(spoken.empty() && read<uint8_t>(axes+1)>128,"moving in-range target still requires facing");
    moveTarget(50.f,0.f);sample();complete();sample();
    check(spoken.empty() && read<uint8_t>(axes+1)>128,"in-zone replan turns toward the live talk center");
    put(worker+0x558+0x34,0.f);moveTarget(49.5f,0.f);sample();
    check(spoken.empty() && read<uint16_t>(axes)==0x8080,
        "continuous drift begins neutral settling after facing the live talk center");
    check(settleArrival(),"continuous drift arrives after facing the live talk center");

    reset();sample();command(VK_OEM_3);command(VK_OEM_5);sample();spoken.clear();packet.clear();
    navigationCaptureAllowed=false;moveTarget(30.8f,0.f);sample();
    check(packet.empty(),"timer fixture rejects capture");
    moveTarget(30.f,0.f);sample();
    Sleep(100);sample();Sleep(100);sample();Sleep(80);sample();
    navigationCaptureAllowed=true;moveTarget(30.8f,0.f);sample();
    check(spoken.empty() && read<uint16_t>(axes)!=0x8080 && !packet.empty(),
        "target returning before capture clears the previous update deadline");
    complete();sample();
    check(spoken.empty() && read<uint16_t>(axes)!=0x8080,"later drift gets a fresh update window");

    // A static target's live talk range also covers ground where a nearer talk zone owns Enter.
    reset();put(worker+0x558+0x40,40.f);
    Pose start;Targets rows{};
    check(fieldPose(start) && fieldTargets(start,rows) && rows.count==1 && captureFloor(floor,start.actor),
        "competing fixture captures owned floor and target");
    tick(event);owner=false;
    auto guarded=fieldEntities(start,rows).front().zone;
    InteractionShape rival=guarded;rival.center={15,0,6};rival.range=20;rival.worker=-2;
    guarded.competing.push_back(rival);
    const auto path=interactionRoute(decodeFloor(floor,start.floor,start.player),start.player,guarded);
    check(path.size()>=2 && !inInteractionZone(guarded,start.player) && distanceXZ(path.back(),start.player)>2,
        "planner ends the static route beyond the competing talk zone");
    check(offerWalk(requestWalk(),epoch,GetTickCount64(),start,rows.rows[0],floor,path,guarded),"competing route offered");
    owner=true;sample();
    check(spoken.empty() && read<uint16_t>(axes)!=0x8080,
        "static talk target cannot arrive mid-route inside a competing talk zone");
    for(size_t i=1;i<path.size();++i) {
        const auto x=static_cast<float>(path[i].x),z=static_cast<float>(path[i].z);
        put(ptr(Actors)+0xc,x);put(ptr(Actors)+0x14,z);
        put(target(Ffx2Only::FieldController)+0x218,x);put(target(Ffx2Only::FieldController)+0x220,z);sample();
    }
    for(unsigned i=1;i<=10;++i) {
        const float x=static_cast<float>(path.back().x+(30-path.back().x)*i/10);
        const float z=static_cast<float>(path.back().z*(1-i/10.));
        put(ptr(Actors)+0xc,x);put(ptr(Actors)+0x14,z);
        put(target(Ffx2Only::FieldController)+0x218,x);put(target(Ffx2Only::FieldController)+0x220,z);sample();
    }
    check(settleArrival(),"static talk target homes inward after the competing-safe endpoint");
    cancelWalk();automatic=false;
}
