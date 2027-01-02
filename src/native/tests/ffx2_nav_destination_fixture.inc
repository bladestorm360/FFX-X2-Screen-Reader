void destinationNames() {
    namedTalkActor("Lian");
    const auto& message=talkMessage;
    const auto actor=ptr(Actors)+0x910,worker=ptr(Workers),code=ptr(Chunk)+0x400;
    const auto messages=ptr(0x31000),bank=ptr(0x32000);
    command(VK_OEM_3);check(spoken.find(L"Lian,")!=spoken.npos,"direct actor's dictionary speaker heading");
#include "ffx2_nav_delegated_names.inc"
    // ATEL also loads literal window/message arguments from the worker's constant pool.
    put(ptr(Chunk)+0x94,uint16_t{2});put(ptr(Chunk)+0xa8,0x350u);
    put(ptr(Chunk)+0x350,0u);put(ptr(Chunk)+0x354,0u);
    put(code,uint8_t{0xad});put(code+3,uint8_t{0xad});put(code+4,uint16_t{1});
    put(code+9,uint8_t{0xad});put(code+12,uint8_t{0xad});put(code+13,uint16_t{1});
    command(VK_OEM_3);
    check(spoken.find(L"Lian,")!=spoken.npos,"pool-backed message and open arguments retain authored speaker");
    put(code+4,uint16_t{2});command(VK_OEM_3);
    check(spoken.find(L"Person 1,")!=spoken.npos,"out-of-range pool argument cannot assign a name");
    std::memcpy(reinterpret_cast<void*>(code),message,sizeof message);
    writeText(bank+0x104,"n303",0);command(VK_OEM_3);
    check(spoken.find(L"Person 1,")!=spoken.npos,"an internal key in a name slot never reaches speech");
    writeText(bank+0x104,"Lian",0);
    put(messages+8,uint8_t{0x13});put(messages+9,uint8_t{0x33});
    writeText(target(Ffx2Only::CharacterNames)+3*40,"Sera",0);command(VK_OEM_3);
    check(spoken.find(L"Sera,")!=spoken.npos,"a named nonparty speaker uses the character-name record");
    put(messages+9,uint8_t{0x30});command(VK_OEM_3);
    check(spoken.find(L"Person 1,")!=spoken.npos,"a protagonist speaking to a stranger cannot name the stranger");
    writeText(messages+8,"Lian",3);command(VK_OEM_3);
    check(spoken.find(L"Lian,")!=spoken.npos,"literal first-line speaker in a direct talk window");
    writeText(messages+8,"Lian",0);command(VK_OEM_3);
    check(spoken.find(L"Person 1,")!=spoken.npos,"a line with no speaker delimiter is never a literal identity");
    put(messages+8,uint8_t{0x19});put(messages+9,uint8_t{0x30});
    put(messages+10,uint8_t{0});command(VK_OEM_3);
    check(spoken.find(L"Person 1,")!=spoken.npos,"name mentioned in body never identifies actor");
    put(messages+10,uint8_t{3});put(code+18,uint8_t{0x36});command(VK_OEM_3);
    check(spoken.find(L"Lian,")!=spoken.npos,"lines after the first opened window keep its speaker");
    // Shop Talk shape: a preamble call and branch, an open on another window, then this window.
    const uint8_t later[]={0xd8,0x5e,0,0xd7,1,0,0xae,0,0,0xae,0,0,0xd8,0x64,0,0xae,1,0,0xae,0,0,0xd8,0x6a,0,
        0xae,0,0,0xae,0,0,0xd8,0x6a,0,0x3c};
    std::memcpy(reinterpret_cast<void*>(code),later,sizeof later);command(VK_OEM_3);
    check(spoken.find(L"Lian,")!=spoken.npos,"first window set after a preamble names its speaker");
    put(code+24,uint8_t{0x3c});command(VK_OEM_3);
    check(spoken.find(L"Person 1,")!=spoken.npos,"a window not opened before return names nobody");
    std::memset(reinterpret_cast<void*>(code),0,sizeof later);
    std::memcpy(reinterpret_cast<void*>(code),message,sizeof message);
    put(worker+0x40,1);put(actor+0x198,1);put(target(Ffx2Only::NameTableIndex),1);
    put(target(Ffx2Only::NameTables),bank+0x200);
    writeText(bank+0x200+40,"Rikku",0);command(VK_OEM_3);
    check(spoken.find(L"Rikku,")!=spoken.npos,"bound party member uses selected character name table");
    x2nav::Pose pose; x2nav::Targets captured{};
    check(x2nav::fieldPose(pose) && x2nav::fieldTargets(pose,captured) && captured.count==1 &&
        x2nav::currentTarget(pose,captured.rows[0]),"party target bound before movement");
    put(actor+0x198,2);put(messages+8,uint8_t{3});command(VK_OEM_3);
    check(spoken.find(L"Person 1,")!=spoken.npos,"disagreeing actor party identity rejected");
    check(!x2nav::currentTarget(pose,captured.rows[0]),"changed party identity retires a pending walk");
    put(worker+0x40,-1);put(actor+0x198,255);
    std::memcpy(reinterpret_cast<void*>(ptr(0x2a000)),"f000",5);
    writeText(messages+8,"Save Sphere",3);command(VK_OEM_3);
    check(spoken.find(L"Save Sphere 1,")!=spoken.npos,"authored save sphere title");
    std::memcpy(reinterpret_cast<void*>(ptr(0x2a000)),"f001",5);
    put(messages+8,uint8_t{9});put(messages+9,uint8_t{0x30});put(messages+10,uint8_t{3});
    command(VK_OEM_3);
    check(spoken.find(L"Save Sphere,")!=spoken.npos,"bound sphere model names control-only tutorial heading");
    for(unsigned i=0;i<3;++i) command(VK_OEM_6,true);
    headingAndRow(L"category: Save Sphere, 1",L"Save Sphere, ",
        "sphere category heading interrupts before its noninterrupting row");
    for(unsigned i=0;i<3;++i) command(VK_OEM_4,true);
    put(target(Ffx2Only::Charset),uintptr_t{0});command(VK_OEM_3);
    check(spoken.find(L"Save Sphere,")!=spoken.npos,"proven sphere model does not need a dialogue charset");
    put(target(Ffx2Only::Charset),ptr(0x30000));
    std::memcpy(reinterpret_cast<void*>(ptr(0x2a000)),"f000",5);command(VK_OEM_3);
    check(spoken.find(L"Object 1,")!=spoken.npos,"other props with control-only headings remain unnamed");
    writeText(messages+8,"Treasure chest",3);command(VK_OEM_3);
    check(spoken.find(L"Treasure Chest 1,")!=spoken.npos,"authored chest title");
    writeText(messages+8,"Find the Save Sphere",3);command(VK_OEM_3);
    check(spoken.find(L"Object 1,")!=spoken.npos,"mention of an object never assigns its kind");
    put(target(Ffx2Only::Charset),uintptr_t{0});writeText(messages+8,"Treasure chest",3);command(VK_OEM_3);
    check(spoken.find(L"Object 1,")!=spoken.npos,"unloaded charset clears previous name");
    put(target(Ffx2Only::Charset),ptr(0x30000));
    put(ptr(Chunk)+0x94,uint16_t{1});put(ptr(Chunk)+0xa8,0x350u);put(ptr(Chunk)+0x350,0x40020007u);
    const uint8_t menu[]={0xad,0,0,0xd8,0x1d,0x40,0x3c};
    std::memcpy(reinterpret_cast<void*>(code),menu,sizeof menu);
    command(VK_OEM_3);check(spoken.find(L"Shop 1,")!=spoken.npos,"direct shop request with inventory argument");
    for(unsigned i=0;i<5;++i) command(VK_OEM_6,true);
    headingAndRow(L"category: Shop, 1",L"Shop 1, ","shop category selects its own target");
    command('P');
    oneSpeech(L"Shop 1: 2.7 steps east","distance uses FFX punctuation and omits index");
    command(VK_OEM_6);
    oneSpeech(L"Shop 1, 2.7 steps east, 1 of 1","indexed row uses the selected shop and full count");
    for(unsigned i=0;i<5;++i) command(VK_OEM_4,true);
    command(VK_OEM_4,true);
    oneSpeech(L"category: Object, 0","previous category wraps to empty Object");
    command(VK_OEM_3);
    oneSpeech(L"0 Objects","empty scan speaks only its heading");
    command(VK_OEM_6,true);
    headingAndRow(L"category: All, 1",L"Shop 1, ","next category wraps to All");
    put(ptr(Chunk)+0x350,0x40200000u);command(VK_OEM_3);
    check(spoken.find(L"Object 1,")!=spoken.npos,"a save menu alone does not identify a sphere");
    put(ptr(Chunk)+0x350,0x40020007u);put(code,uint8_t{0xb0});command(VK_OEM_3);
    check(spoken.find(L"Object 1,")!=spoken.npos,"menu bytes following a branch do not identify a shop");
    std::memset(reinterpret_cast<void*>(code),0,sizeof message);
    put(code,uint8_t{0xd8});put(ptr(Workers)+0xb98+0xab,uint8_t{0x10});
    std::memcpy(reinterpret_cast<void*>(ptr(0x2a000)),"n303",5);
}
void unnamedPeople() {
    x2nav::Targets targets{};targets.count=2;
    for(unsigned i=0;i<targets.count;++i) {
        auto& t=targets.rows[i];t.kind=1;t.worker=i+2;t.position.x=10-i*5;
        std::memcpy(t.modelKey,"n012",5);
    }
    const auto rows=x2nav::fieldEntities({},targets);
    check(rows.size()==2 && rows[0].category==L"NPC" && rows[0].name==L"Person 3" &&
        rows[1].name==L"Person 4","same model on two people has distinct spoken names");
    std::swap(targets.rows[0],targets.rows[1]);
    check(x2nav::fieldEntities({},targets).front().name==L"Person 4","names survive enumeration and distance order");
}
void timeNamedRows(Event event,bool filtered=false) {
    const auto ctrl=target(Ffx2Only::FieldController),chunk=ptr(0x690000);
    const auto actors=ptr(0x700000),workers=ptr(0x800000),headerAddress=chunk+0x900;
    sceneData();put(ctrl+0x14,0u);put(ctrl+0x18,uint16_t{0});put(ctrl+0x1c,workers);
    put(target(Ffx2Only::ControlledActor),actors);put(target(Ffx2Only::FieldActors),actors);
    put(actors+2,uint8_t{1});put(target(Ffx2Only::FieldActorCount),128u);
    put(chunk,16u);put(chunk+0x34,uint16_t{127});put(chunk+0x30,0x4000u);
    put(chunk+0x4000,uint8_t{0xd8});put(headerAddress,uint8_t{1});
    put(headerAddress+8,uint16_t{3});put(headerAddress+0x20,0x4100u);
    for(unsigned i=0;i<127;++i) {
        const auto w=workers+0xb98*i,a=actors+0x910*(i+1);
        std::memcpy(reinterpret_cast<void*>(w),reinterpret_cast<void*>(ptr(Workers)),0xb98);
        put(chunk+0x38+4*i,0x900u);put(w,headerAddress);put(w+4,chunk);put(w+0x2e,static_cast<uint16_t>(i));
        put(w+0x9c,a);put(w+0x40,1);put(a+2,uint8_t{1});put(a+4,ptr(0x2a000));put(a+0x198,1);
    }
    sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after(event);
    using Clock=std::chrono::steady_clock;
    const auto timed=[&](uint16_t slots,unsigned expectedCount) {
        put(ctrl+0xc,slots);
        const auto start=Clock::now();command(VK_OEM_3);
        headingAndRow(std::to_wstring(expectedCount)+L" All",L"Rikku, ","named list includes all current talk actors");
        return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    };
    if(filtered) {
        put(ctrl+0xc,uint16_t{1});
        command('U');check(hideUnreachable,"busy list measures the active filter");
    }
    const auto cold=timed(1,1),warm=timed(1,1);
    const auto busy=timed(500,127);
    std::array<std::wstring,4> batch;
    const auto start=Clock::now();
    for(auto& request:batch) {keys.at(VK_OEM_3)(false);request=packet;}
    const auto queued=Clock::now();double first=0;
    owner=false;
    for(const auto& request:batch) {
        speechCalls.clear();spoken.clear();prepare(header,request);
        headingAndRow(L"127 All",L"Rikku, ","burst name list ready");
        if(!first) first=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    }
    owner=true;
    std::printf("%s list request to prepared speech (ms): first %.3f, warm %.3f, 500 slots/127 actors %.3f. "
        "Four busy requests: capture %.3f, first output %.3f, last output %.3f.\n",filtered?"Filtered":"Named",cold,warm,busy,
        std::chrono::duration<double,std::milli>(queued-start).count(),first,
        std::chrono::duration<double,std::milli>(Clock::now()-start).count());
    if(filtered) {command('U');check(!hideUnreachable,"busy list restores the filter setting");}
}
void dockDoorways() {
    using namespace x2nav;
    Pose pose{};
    Targets targets{};
    targets.count=2;
    auto& jump=targets.rows[0];
    jump.kind=2;jump.local=20;jump.scriptLength=14241;jump.scriptWorkers=26;
    strcpy_s(jump.script,"open0200");
    jump.position={-53.628f,-3.682f,369.381f};jump.end={-42.924f,-3.682f,248.851f};
    auto& named=targets.rows[1];named=jump;
    named.worker=1;named.kind=5;named.local=22;
    named.position={-45.619f,-3.681f,351.612f};named.end={-32.352f,-3.681f,276.684f};
    auto rows=fieldEntities(pose,targets);
    check(rows.size()==1 && rows.front().worker==1 && rows.front().name==L"Return to previous dock",
        "overlapping dock doorway keeps the named crossing and its route");
    std::swap(targets.rows[0],targets.rows[1]);
    check(fieldEntities(pose,targets).size()==1,"doorway suppression is independent of worker order");
    std::swap(targets.rows[0].position,targets.rows[0].end);
    check(fieldEntities(pose,targets).size()==1,"endpoints may be reversed");
    targets.rows[1].position={0.557f,-3.682f,394.658f};targets.rows[1].end={13.030f,-3.682f,254.205f};
    check(fieldEntities(pose,targets).size()==2,"adjacent distinct exit stays listed");
    targets.count=1;
    std::swap(targets.rows[0],targets.rows[1]);
    check(fieldEntities(pose,targets).front().name==L"Exit 1","generic return remains when no named trigger is active");
    targets.count=2;
    std::swap(targets.rows[0],targets.rows[1]);
    targets.rows[0].local=24;
    check(fieldEntities(pose,targets).size()==1 && fieldEntities(pose,targets).front().name==L"Exit 1",
        "unnamed trigger cannot hide a generic exit");
}
#include "ffx2_gagazet_route_fixture.inc"
// Ancient Road pillar: talk rectangle on top (Y -36.96), player on the ground
// (Y -32.04, field Y grows downward) one short leg west of it.
void climbHints() {
    const nav::CameraScope camera({0,0,1},{1,0,0},true); // forward +Z, so +X is east
    Entity clue;clue.climbKey=L"X";
    clue.zone.shape=3;clue.zone.talk=true;clue.zone.valid=true;
    clue.zone.center={48.88,-36.96,-241.98};
    const Point ground{30.19,-32.04,-241.98};
    const std::vector<Point> leg{ground,{40,-32.04,-241.98}};
    check(nav::climbHint(clue,ground,leg)==L"Raised. Hold X and move east to climb","raised clue names the climb button and bearing");
    check(nav::climbHint(clue,{30.19,-36.5,-241.98},leg).empty(),"same height needs no climb");
    check(nav::climbHint(clue,ground,{ground,{30.19,-32.04,-200}}).empty(),"far route stays plain");
    auto plain=clue;plain.climbKey.clear();
    check(nav::climbHint(plain,ground,leg).empty(),"no action key, no hint");
    auto person=clue;person.zone.shape=0;
    check(nav::climbHint(person,ground,leg).empty(),"only talk rectangles");
}
// Besaid Beach clue B: the native route from the ground crosses two
// near-vertical floor faces up to the ledge (room 120, live mesh).
void climbRoutes() {
    const nav::CameraScope camera({0,0,1},{1,0,0},true); // forward +Z, so +X is east
    const std::vector<Point> beach{{160.53,-36.00,352.48},{158.65,-36.00,354.92},{158.65,-50.75,354.92},
        {158.64,-65.49,354.91},{185.55,-66.77,371.72}};
    const Mesh none;
    const auto text=nav::climbRouteText(none,beach,L"X",false);
    check(text.find(L". Then hold X and move ")!=std::wstring::npos && text.find(L"to climb. Then ")!=std::wstring::npos,
        "a wall climb splits the route at its base");
    check(nav::climbRouteText(none,{beach.begin()+1,beach.end()},L"X",false).rfind(L"Hold X and move ",0)==0,"at the base the climb comes first");
    check(nav::climbRouteText(none,beach,L"",false).find(L"Hold the action button")==std::wstring::npos &&
        nav::climbRouteText(none,beach,L"",false).find(L"hold the action button")!=std::wstring::npos,"unknown key still names the action");
    const std::vector<Point> drop{beach.rbegin(),beach.rend()};
    check(nav::climbRouteText(none,drop,L"X",false).empty(),"dropping off the ledge needs no input");
    check(nav::climbRouteText(none,{{0,-32,0},{10,-37,0},{20,-42,0}},L"X",false).empty(),"a sloped rise is a walk");
    // Beach slope: a group 15 face between two plain faces, crossed east.
    Mesh slope;
    for(int i=0;i<3;++i) {
        Triangle t;t.valid=true;t.collisionGroup=i==1?15:0;
        t.points[0]={i*10.0,-30,-10};t.points[1]={i*10.0+10,-30,0};t.points[2]={i*10.0,-30,10};
        t.center={i*10.0+3.3,-30,0};slope.triangles.push_back(t);
    }
    const auto cross=nav::climbRouteText(slope,{{2,-30,0},{10,-30,0},{20,-30,0},{25,-30,0}},L"X",false);
    check(cross.find(L"hold X and move east to cross. Then ")!=std::wstring::npos,"an action face names the crossing");
    check(nav::climbRouteText(slope,{{2,-30,0},{8,-30,0}},L"X",false).empty(),"plain faces need no action");
}
void gagazetLines() {
    using namespace x2nav;
    Pose pose{};
    Targets targets{};
    const auto w=ptr(0x430000),config=ptr(0x440000),label=ptr(0x441000);
    put(target(Ffx2Only::InputConfig),config);
    put(config+0x1a4+5*4,51u);
    put(target(Ffx2Only::KeyNames)+51*4,label);
    put(label,'X');
    const auto readLine=[&](uint16_t local) {
        chaseLine("mtgz1200",96297,107,local);
        check(fieldTargets(pose,targets),"capture Gagazet player line");
        return fieldEntities(pose,targets);
    };
    auto rows=readLine(56);
    check(rows.size()==1 && rows[0].category==L"Event" && rows[0].zone.crossing &&
        rows[0].name==L"Jump point. Hold X on approach","jump uses the current binding and crossing route");
    put(label,'Z');
    check(fieldEntities(pose,targets)[0].name==rows[0].name,"jump binding is owned");
    rows=readLine(58);
    check(rows.size()==1 && rows[0].name==L"Climb point. Hold Z on approach","climb uses remapped binding");
    rows=readLine(60);
    check(rows.size()==1 && rows[0].name==L"Drop point. Hold Z with Up and Right to jump across. Release Z for the chest",
        "the active drop tutorial also distinguishes the jump and chest");
    put(label,'\0');
    rows=readLine(56);
    check(rows.size()==1 && rows[0].name==L"Jump point","missing binding never guesses a key");
    put(w+0x34,uint16_t{0});
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"consumed jump line is gone");
    check(readLine(57).empty() && readLine(61).empty(),"nearby camera and story triggers stay hidden");
    chaseLine("mtgz1200",96296,107,56);
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"mismatched script rejected");
    chaseLine("mtgz1200",96297,107,56);
    put(w+0x284+0x28,uint16_t{7});
    check(fieldTargets(pose,targets) && fieldEntities(pose,targets).empty(),"ignore another actor's monitor");
    put(target(Ffx2Only::InputConfig),uintptr_t{0});
    put(target(Ffx2Only::FieldController)+0x18,uint16_t{0});
    sceneData();
}
void celsiusElevator() {
    using namespace x2nav;
    Pose pose{};
    Targets targets{};
    targets.count=1;
    auto& lift=targets.rows[0];
    lift.kind=5;lift.local=37;lift.scriptLength=84310;lift.scriptWorkers=56;
    strcpy_s(lift.script,"hiku2900");
    lift.position={-4,0,12};lift.end={4,0,12};
    auto rows=fieldEntities(pose,targets);
    check(rows.size()==1 && rows.front().name==L"Elevator" && rows.front().category==L"Exit",
        "Celsius elevator is named and categorized as an exit");
    lift.local=36;
    check(fieldEntities(pose,targets).empty(),"Celsius script rejects a non-elevator local");
}
