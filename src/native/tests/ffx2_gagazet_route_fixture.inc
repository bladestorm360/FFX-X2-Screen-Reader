// One local-0 player and one optional line. The floor packets come from the installed VBF.
void ruinsScene(bool interior,uint16_t face,uint32_t flags,bool path=false) {
    using K=Ffx2Only;
    const auto ctrl=target(K::FieldController),w=ptr(Workers),c=ptr(Chunk),vars=ptr(0x490000);
    put(ctrl+0x1c,w);put(ctrl+0x2c,vars);put(ctrl+0xc,uint16_t{1});
    put(ctrl+0x14,uint16_t{0});put(ctrl+0x18,uint16_t{0});
    put(vars+0xa00,uint16_t{700});put(vars+0x99,flags);
    put(target(K::FieldSave),static_cast<uint16_t>(path?207:interior?210:179));
    put(c,path?11433u:interior?11916u:96297u);put(c+0x34,static_cast<uint16_t>(path?21:interior?50:107));
    put(c+0x38,0x280u);put(c+0x280,uint16_t{1});put(c+0x288,uint16_t{20});
    std::memcpy(reinterpret_cast<void*>(c+0x200),path?"mtgz1700":interior?"mtgz1400":"mtgz1200",9);
    put(w,c+0x280);put(w+4,c);put(w+0x2e,uint16_t{0});put(w+0x9c,ptr(Actors));
    put(ptr(Actors)+0x838,face);
    put(target(K::FloorCount),path?204:interior?3031:1492);
    put(ptr(Root)+0x38,static_cast<int16_t>(path?204:interior?3031:1492));
    put(ptr(Root)+0xa,static_cast<int16_t>(path?157:interior?1828:1264));
    put(target(K::FloorScale),path?43.984036f:interior?35.572144f:39.060284f);
    put(target(K::InputConfig),ptr(0x440000));put(ptr(0x440000)+0x1a4+5*4,51u);
    put(target(K::KeyNames)+51*4,ptr(0x441000));put(ptr(0x441000),'Z');
}
void ruinsLandings() {
    using namespace x2nav;
    Targets targets{};
    Pose pose{};
    const auto scan=[&](uint16_t face,uint32_t flags) {
        ruinsScene(false,face,flags);
        check(fieldPose(pose) && fieldTargets(pose,targets),"capture player with retired tutorial line");
        owner=false;auto rows=fieldEntities(pose,targets);owner=true;
        return rows;
    };
    auto rows=scan(1348,1);
    check(rows.size()==1 && rows[0].name==L"Jump point. Hold Z on approach","tutorial dismissal still guides first jump");
    const auto before=targets.rows[0];
    check(currentTarget(pose,before),"guide remains current on same ledge");
    rows=scan(549,1);
    check(rows.size()==1 && rows[0].name==L"Climb point. Hold Z on approach" && !currentTarget(pose,before),
        "jump landing retires only jump and retains climb after popup");
    targets.rows[1]=targets.rows[0];targets.rows[1].kind=5;targets.rows[1].local=60;
    targets.rows[1].entry=2;targets.rows[1].worker=1;targets.count=2;
    owner=false;rows=fieldEntities(pose,targets);owner=true;
    check(rows.size()==1 && rows[0].name==L"Climb point. Hold Z on approach",
        "an enabled later tutorial cannot preempt the current physical move");
    rows=scan(473,1);
    check(rows.size()==1 && rows[0].name==L"Drop point. Hold Z with Up and Right to jump across. Release Z for the chest",
        "same drop point after popup, distinguish the optional chest from the crossing");
    const auto drop=targets.rows[0];
    rows=scan(482,1);
    check(rows.size()==1 && rows[0].name==L"Return climb. Hold Z on approach" && !currentTarget(pose,drop),
        "climb out of the chest recess instead of walking through the chest");
    const auto climb=targets.rows[0];
    rows=scan(478,1);
    check(rows.size()==1 && rows[0].name==L"Gap jump. Hold Z on approach" && !currentTarget(pose,climb)
        && currentTarget(pose,drop),"return to the same upper edge with the jump instruction");
    check(scan(65535,1).empty() && scan(1492,1).empty(),"invalid or missing face cannot guess a ledge");
    check(scan(267,1).empty(),"no Base route before elevator");
    check(scan(1204,15).empty(),"no invented eastern crossing when line 64 is disabled");
    check(scan(983,0x562ff).empty(),"no invented summit path when exit 52 is disabled");
    check(scan(267,15).size()==1,"Base route after elevator");
    rows=scan(108,15);
    check(rows.size()==1 && rows.front().name==L"Fall. Return to Base climb 8, first climb. Hold Z on approach",
        "lower shelf at the round 25 fall gives a recovery route");
    check(scan(108,1).empty() && scan(229,15).empty(),"no recovery before the elevator or on a vertical wall");
    for(auto face:std::array<uint16_t,4>{113,179,183,213}) {
        rows=scan(face,15);
        check(rows.size()==1 && rows[0].category==L"Event" &&
            rows[0].name==L"Return to Base climb 9. Hold Z on approach",
            "lower terrace has a climb 9 recovery action before and after battle");
        check(scan(face,1).empty(),"recovery cannot precede elevator progress");
    }
    check(scan(209,15).empty(),"climbing the recovery wall cannot advance the guide");
    check(scan(1467,15).front().name==L"Base climb 9. Hold Z on approach","recovery landing selects climb 9");
    put(ptr(0x490000)+0xa00,uint16_t{1501});
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"later chapter cannot inherit mission guidance");
    ruinsScene(false,267,15);put(target(Ffx2Only::FieldController)+0x2c,uintptr_t{0});
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"missing flag bank fails closed");
    ruinsScene(false,267,15);put(ptr(Chunk),96296u);
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"different script cannot inherit a floor");
    ruinsScene(false,267,15);put(target(Ffx2Only::FloorCount),9);
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"different floor fails closed");
    put(target(Ffx2Only::InputConfig),uintptr_t{0});put(ptr(Actors)+0x838,int16_t{0});
    sceneData();
}

void switchChecks() {
    std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();
    ruinsScene(true,311,0xff);
    const auto ctrl=target(Ffx2Only::FieldController),c=ptr(Chunk),w=ptr(Workers);
    put(ctrl+0xc,uint16_t{3});put(ctrl+0x14,uint16_t{2});
    for(uint16_t local:{uint16_t{17},uint16_t{18}}) {
        const auto box=w+0xb98+(local-17)*0x5b8,g=box+0x558;
        const unsigned off=local==17?0x2c0:0x300;
        put(c+0x38+local*4,off);put(c+off,uint16_t{3});put(c+off+8,uint16_t{8});
        put(box,c+off);put(box+4,c);put(box+0x2e,local);put(box+0x34,uint16_t{0x80});put(box+0xab,uint8_t{1});
        put(g,local==17?-82.02f:81.43f);put(g+4,local==17?-39.97f:-29.98f);put(g+8,138.2f);
        put(g+0x30,2.f);put(g+0x38,3.f);put(g+0x1c,5.f);put(g+0x40,10.5f);put(g+0x3c,.8f);
    }
    for(auto p:{ctrl+0x218,ptr(Actors)+0xc}) {put(p,-72.f);put(p+4,-39.98f);put(p+8,138.2f);}
    Event e;e.epoch=++epoch;sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after(e);
    command(VK_OEM_3);
    headingAndRow(L"1 Events",L"Mysterious switch 1,","only the current switch, no duplicate A/B events");
    command(VK_OEM_5);
    oneSpeech(L"Mysterious switch 1 is nearby. Turn west to interact.","use the box center for facing, not the approach point");
    put(w+0x558+0x34,3.14f);command(VK_OEM_5);
    oneSpeech(L"Mysterious switch 1. Press Confirm.","correct facing gives a manual prompt");
    put(ptr(0x490000)+0x99,0x20ffu);command(VK_OEM_3);
    headingAndRow(L"1 Events",L"First switch drop.","progress retires the prompt");
    ++epoch;std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();
}

void jumpScanChecks() {
    using namespace x2nav;
    std::fill(memory.begin(),memory.end(),uint8_t{});sceneData();
    automatic=beacon=walls=false;
    Event event;event.epoch=++epoch;
    const auto move=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    const auto disable=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::DisableFieldControl))).before;
    ruinsScene(false,1348,1);put(ptr(0x441000),'X');move(event);
    command(VK_OEM_6,true);command(VK_OEM_6,true);
    headingAndRow(L"category: Event, 1",L"Jump point. Hold X on approach","jump selected before control withdrawal");
    disable(event);
    // The floor can already be the landing while no movement tick has
    // established control. Exercise the registered key guard, too.
    ruinsScene(false,549,1);put(ptr(0x441000),'X');
    check(!recentField(epoch) && guards.at(VK_OEM_3)(),"Grave must dispatch before the first fresh landing tick");
    command(VK_OEM_3);
    check(spoken==L"Field navigation unavailable." && speechCalls.size()==1 && packet.empty() && !currentWalk(),
        "a landing without a fresh pose gives one reason and cannot select or steer");
    move(event);command(VK_OEM_5);
    check(spoken==L"Select a destination first.","the jump selection cannot become the climb after landing");
    command(VK_OEM_3);
    headingAndRow(L"1 Events",L"Climb point. Hold X on approach","first fresh scan identifies the new ledge");
}

// Round 20 supplied rounded coordinates, no face or camera capture. Use the
// nearest same-height faces and a camera where +Z is right, then rotate it.
void replayChestRecess() {
    const auto move=[](int16_t face,float x,float y,float z) {
        ruinsScene(false,face,1);
        put(ptr(Actors)+0xc,x);put(ptr(Actors)+0x10,y);put(ptr(Actors)+0x14,z);
        put(ptr(0x441000),'X');
        Event e;e.epoch=epoch;sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after(e);
        command(VK_OEM_3);std::printf("Chest recess %d: %ls\n",face,spoken.c_str());
    };
    put(ptr(Camera)+0x60,-1.f);put(ptr(Camera)+0x68,0.f);
    move(479,7.1f,27.1f,67.7f);
    headingAndRow(L"1 All",L"Return climb. Hold X on approach, 1.6 steps west, 1 of 1","turn away from Yellow Ring");
    command('P');oneSpeech(L"Return climb. Hold X on approach: 1.6 steps west","P uses the reachable lower edge");
    command(VK_OEM_5);std::printf("Blocked route: %ls\n",spoken.c_str());
    oneSpeech(L"Return climb. Hold X on approach. 2 west","rounded blocked pose to return wall");
    move(479,7.07f,27.1f,67.7f);
    command(VK_OEM_5);oneSpeech(L"Return climb. Hold X on approach. 2 west","inside face 479 at the reported precision");
    move(481,4.7f,27.3f,67.3f);
    command(VK_OEM_5);std::printf("Second route: %ls\n",spoken.c_str());
    oneSpeech(L"Return climb. Hold X on approach. 2 west","opposite side of chest collision");
    move(480,4.6f,29.7f,50.1f);
    command(VK_OEM_5);std::printf("Foot route: %ls\n",spoken.c_str());
    check(speechCalls.size()==1 && spoken==L"Return climb. Hold X and move west: route destination reached",
        "already at the foot of the climb");
    move(478,5.88f,-.15f,49.8f);
    command(VK_OEM_5);std::printf("Top route: %ls\n",spoken.c_str());
    check(speechCalls.size()==1 && spoken==L"Gap jump. Hold X with Up and Right: route destination reached",
        "at the upper takeoff, reverse direction");
    put(ptr(Camera)+0x60,0.f);put(ptr(Camera)+0x68,1.f);
    command('P');oneSpeech(L"Gap jump. Hold X and move north: 0.0 steps north","turn with the camera at the edge");
}

// Audit the planner's actual polyline against an independent terrace flood
// from the previous landing. A path through a jump span is not a walk.
void checkRuinsWalk(const x2nav::Pose& pose,const Entity& entity,const std::vector<uint8_t>& terrace) {
    static x2nav::Floor floor;
    check(x2nav::captureFloor(floor,pose.actor),"capture installed walk for audit");
    owner=false;
    auto mesh=x2nav::decodeFloor(floor,pose.floor,pose.player);
    x2nav::ruins::restrictToWalkingFloor(mesh);
    const auto points=interactionRoute(mesh,pose.player,entity.zone);
    check(points.size()>=2 && mesh.triangles.size()==terrace.size(),"route reaches the approach");
    if(!entity.zone.crossing) check(inInteractionZone(entity.zone,points.back()),"end on the intended rim or walk target");
    if(entity.name==L"Stairs" || entity.name==L"Foot of stairs") {
        const auto end=findTriangle(mesh,points.back());
        check(end==(entity.name==L"Stairs"?1255:1271),"stairs must reach the face selecting the following leg");
    }
    if(entity.name==L"Elevator controls")
        check(distanceXZ(points.back(),{35.32,69.99,-35.20})<10.5,"end in range of the elevator controls");
    if(entity.name==L"Mysterious switch 1")
        check(distanceXZ(points.back(),{-82.02,-39.97,138.20})<10.5,"end in range of switch 1");
    if(entity.name==L"Mysterious switch 2")
        check(distanceXZ(points.back(),{81.43,-29.98,139.74})<10.5,"end in range of switch 2");
    for(size_t i=0;i<terrace.size();++i) if(!terrace[i]) mesh.triangles[i].valid=false;
    if(entity.name==L"Stairs" || entity.name==L"Foot of stairs" || entity.name==L"Elevator controls" ||
       entity.name.find(L"Mysterious switch ")==0) {
        double covered=0;
        check(routeLineClear(mesh,points.back(),entity.zone.center,covered),"walk marker must be on the reachable floor");
    }
    for(size_t i=1;i<points.size();++i) {
        double covered=0;
        if(entity.name.find(L"Return climb.")==0)
            check(points[i].z<=points[i-1].z && points[i].z<=67.71,"return path must move away from chest collision");
        if(!routeLineClear(mesh,points[i-1],points[i],covered)) {
            const auto a=points[i-1],b=points[i];
            std::printf("Off terrace %d: %.3f %.3f %.3f to %.3f %.3f %.3f, covered %.8f\n",
                pose.floor,a.x,a.y,a.z,b.x,b.y,b.z,covered);
            check(false,"approach crosses a wall, void or jump-only span");
        }
    }
    owner=true;
}

// Round 24, with the installed floor. Only the slip had a coordinate
// reading. Use points inside the connected terraces for the other scans.
void replayBaseProgress() {
    Event event;event.epoch=++epoch;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    const auto move=[&](uint16_t face,float x,float y,float z) {
        ruinsScene(false,face,15);put(ptr(0x441000),'X');
        put(ptr(Actors)+0xc,x);put(ptr(Actors)+0x10,y);put(ptr(Actors)+0x14,z);
        spoken.clear();speechCalls.clear();packet.clear();tick(event);
        if(!packet.empty()) {owner=false;prepare(header,packet);owner=true;}
    };
    const auto scan=[&](const wchar_t* prefix) {
        command(VK_OEM_3);std::printf("Base scan: %ls\n",spoken.c_str());std::fflush(stdout);
        headingAndRow(L"1 All",prefix,"Base scan names every move and directs only the current one");
        check(!x2nav::currentWalk(),"manual approaches never steer");
    };
    put(ptr(Camera)+0x60,-1.f);put(ptr(Camera)+0x68,0.f);
    move(103,131.75f,673.07f,23.92f);scan(L"Base jump 6.");
    move(185,195.63f,679.62f,52.97f);scan(L"Base jump 7 crossed. Base climb 8.");
    command('P');check(spoken.find(L"Base climb 8.")==0,"no stale jump on distance review");
    move(103,131.75f,673.07f,23.92f);scan(L"Base jump 6.");
    move(1312,173.62f,679.08f,39.08f);scan(L"Base jump 7. Hold X on approach");
    move(1313,178.86f,679.08f,38.7f);scan(L"Base jump 7. Hold X on approach");
    move(185,195.63f,679.62f,52.97f);scan(L"Base climb 8.");
    move(127,203.44f,656.34f,67.97f);scan(L"Base climb 9.");
    scan(L"Base climb 9."); // A repeated scan is not evidence of arrival.
    command(VK_OEM_5);
    move(281,205.44f,658.35f,86.15f);
    check(spoken==L"Base climb 9. Hold X on approach: route destination reached","approach to 9 reached");
    move(281,209.f,659.8f,87.3f);
    scan(L"To Base climb 10. Finish this climb. Hold X on approach, 0.4 steps north");
    command(VK_OEM_5);
    check(spoken.find(L"To Base climb 10.")==0 && spoken.find(L"No connected")==spoken.npos,
        "route still leads to the reachable edge, never across a wall");
    move(1472,193.29f,602.07f,86.91f);scan(L"Base climb 10 crossed. Base climb 11.");
    scan(L"Base climb 11.");
    move(65,183.37f,589.83f,92.19f);scan(L"Base climb 12.");
    move(183,233.5f,689.4f,84.3f);scan(L"Return to Base climb 9.");
    move(71,204.37f,631.94f,86.07f);scan(L"Base climb 9 crossed. Base climb 10.");
    command(VK_OEM_5);move(1468,193.89f,628.84f,88.12f);
    check(spoken.find(L"route destination reached")!=spoken.npos,"second approach to 10 reached");
    move(65,183.37f,589.83f,92.19f);scan(L"Base climb 11 crossed. Base climb 12.");
    move(74,211.29f,559.43f,114.23f);scan(L"Base climb 13.");
    move(127,203.44f,656.34f,67.97f);scan(L"Base climb 9.");
    move(71,204.37f,631.94f,86.07f);scan(L"Base climb 10.");
    move(1472,193.29f,602.07f,86.91f);scan(L"Base climb 11.");
    move(103,131.75f,673.07f,23.92f);scan(L"Base jump 6.");
    move(71,204.37f,631.94f,86.07f);
    scan(L"Base jump 7 crossed. Base climb 8 crossed. Base climb 9 crossed. Base climb 10.");
    event.epoch=++epoch;
    move(74,211.29f,559.43f,114.23f);scan(L"Base climb 13.");
    put(ptr(Camera)+0x60,0.f);put(ptr(Camera)+0x68,1.f);
}

void replayRaceLanding() {
    const auto move=[](uint16_t face,float x,float y,float z) {
        ruinsScene(false,face,0x7f);
        put(ptr(Actors)+0xc,x);put(ptr(Actors)+0x10,y);put(ptr(Actors)+0x14,z);
        Event e;e.epoch=epoch;sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after(e);
    };
    ++epoch;move(37,29.19f,535.89f,166.10f);command(VK_OEM_3);
    headingAndRow(L"1 All",L"Race climb.","race climb selected");
    move(1451,88.5f,509.9f,128.6f);
    const auto ctrl=target(Ffx2Only::FieldController),line=ptr(Workers)+0xb98,c=ptr(Chunk);
    put(ctrl+0xc,uint16_t{2});put(ctrl+0x18,uint16_t{1});
    put(c+0x38+4*65,0x2c0u);put(c+0x2c0,uint16_t{5});put(c+0x2c8,uint16_t{8});
    put(line,c+0x2c0);put(line+4,c);put(line+0x2e,uint16_t{65});
    put(line+0x34,uint16_t{0x80});put(line+0xab,uint8_t{0x10});
    put(line+0x284+0x28,uint16_t{0xffff});put(line+0x284,85.f);put(line+0x284+0x30,95.f);
    command(VK_OEM_3);
    headingAndRow(L"1 All",L"Entrance jump crossed. Ruins doorway,","one motion passed the entrance terrace");
    command(VK_OEM_3);headingAndRow(L"1 All",L"Ruins doorway,","no duplicate crossing");
    move(312,29.19f,509.97f,166.10f);command(VK_OEM_3);
    headingAndRow(L"1 All",L"Entrance jump. Hold Z","normal landing still announces the jump");
    ++epoch;
}

void replayRuins(const char* filename) {
    using namespace x2nav;
    std::ifstream file(filename,std::ios::binary);
    const auto take=[&](void* dest,size_t bytes) {
        file.read(static_cast<char*>(dest),bytes);check(file.good(),"complete mission replay packet");
    };
    uint32_t faces,vertices,count;
    float scale;
    take(&faces,4);take(&vertices,4);take(&scale,4);take(&count,4);
    const bool interior=faces==3031,path=faces==204;
    check((path?vertices==157:interior?vertices==1828:faces==1492 && vertices==1264) && count>0 && count<160,"mission mesh identity");
    const auto tri=ptr(0x500000),vtx=ptr(0x600000),data=ptr(Root)+0x30;
    put(data+0xc,tri);put(ptr(Root)+0x18,vtx);put(target(Ffx2Only::FloorTriangles),tri);
    put(target(Ffx2Only::FloorVertices),vtx);
    take(reinterpret_cast<void*>(tri),16*faces);take(reinterpret_cast<void*>(vtx),8*vertices);
    if(!interior && !path) {replayChestRecess();replayBaseProgress();replayRaceLanding();}
    double cold[3]{},warm[3]{};
    for(unsigned i=0;i<count;++i) {
        uint16_t face,local,kind,isExit;
        uint32_t flags;float coordinates[9];char expected[96]{};
        take(&face,2);take(&local,2);take(&kind,2);take(&isExit,2);take(&flags,4);
        take(coordinates,sizeof coordinates);take(expected,sizeof expected);
        check(expected[0] && !expected[95] && face<faces,"bounded mission replay case");
        ruinsScene(interior,face,flags,path);put(target(Ffx2Only::FloorScale),scale);
        std::memcpy(reinterpret_cast<void*>(ptr(Actors)+0xc),coordinates,12);
        if(local) {
            const auto c=ptr(Chunk),line=ptr(Workers)+0xb98,ctrl=target(Ffx2Only::FieldController);
            put(ctrl+0xc,uint16_t{2});put(ctrl+(kind==5?0x18:0x14),uint16_t{1});
            put(c+0x38+4*local,0x2c0u);put(c+0x2c0,kind);put(c+0x2c8,uint16_t{8});
            put(line,c+0x2c0);put(line+4,c);put(line+0x2e,local);
            put(line+0x34,uint16_t{0x80});put(line+0xab,uint8_t{0x10});
            const auto geometry=line+(kind==5?0x284:0x558);
            put(geometry+0x28,uint16_t{0xffff});put(geometry+0x1c,5.f);
            std::memcpy(reinterpret_cast<void*>(geometry),coordinates+3,12);
            std::memcpy(reinterpret_cast<void*>(geometry+0x30),coordinates+6,12);
        }
        std::printf("Face %u, flags %06x, %s. ",face,flags,expected);std::fflush(stdout);
        Event e;e.epoch=epoch;sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after(e);
        const std::wstring name(expected,expected+std::strlen(expected));
        const auto measure=[&](unsigned key,unsigned slot) {
            const auto start=std::chrono::steady_clock::now();
            command(key);
            const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            auto& worst=(i?warm:cold)[slot];
            if(elapsed>worst) worst=elapsed;
        };
        measure(VK_OEM_3,0);
        headingAndRow(L"1 All",(name+L",").c_str(),"one visible mission approach");
        measure('P',1);check(spoken.find(name+L": ")==0,"distance retains the same approach");
        measure(VK_OEM_5,2);std::printf("%ls\n",spoken.c_str());
        check(spoken==name+L": route destination reached" || spoken.find(name+L". ")==0,"connected approach on installed mesh");
        Pose pose{};Targets rows{};
        check(fieldPose(pose) && fieldTargets(pose,rows),"recapture route");
        owner=false;const auto entities=fieldEntities(pose,rows);owner=true;
        check(entities.size()==1 && entities.front().category==(isExit?L"Exit":L"Event"),"correct route category");
        std::vector<uint8_t> terrace(faces);take(terrace.data(),faces);
        checkRuinsWalk(pose,entities.front(),terrace);
    }
    std::printf("Ruins %u faces, list/P/route ms through owned speech, immediate worker drain. "
        "First %.3f/%.3f/%.3f, subsequent max %.3f/%.3f/%.3f.\n",
        faces,cold[0],cold[1],cold[2],warm[0],warm[1],warm[2]);
}
