void chapterOneTargets() {
    using namespace x2nav;
    Targets targets{};
    const auto ctrl=target(Ffx2Only::FieldController),w=ptr(0x460000),chunk=ptr(0x470000);
    put(ctrl+0xc,uint16_t{1});put(ctrl+0x14,uint16_t{1});put(ctrl+0x1c,w);
    put(chunk+0xc,0x300u);put(chunk+0x200,uint8_t{3});put(chunk+0x208,uint16_t{8});
    put(w,chunk+0x200);put(w+4,chunk);put(w+0x34,uint16_t{0x80});put(w+0xab,uint8_t{1});
    const auto g=w+0x558;
    put(g,40.f);put(g+8,-20.f);put(g+0x30,10.f);put(g+0x38,6.f);
    put(g+0x1c,-1.f);put(g+0x3c,3.14f);put(g+0x40,5.f);
    const auto box=[&](const char* script,unsigned length,uint16_t count,uint16_t local,const wchar_t* name) {
        put(chunk,length);put(chunk+0x34,count);put(chunk+0x38+4*local,0x200u);
        put(w+0x2e,local);
        std::memcpy(reinterpret_cast<void*>(chunk+0x300),script,9);
        check(fieldTargets({},targets),"capture an enabled rectangular interaction");
        const auto rows=fieldEntities({},targets);
        check(rows.size()==1 && rows.front().name==name && rows.front().category==L"Event" &&
            rows.front().zone.talk && rows.front().zone.center.x==40 && rows.front().zone.center.z==-20 &&
            rows.front().zone.shape==3 && rows.front().zone.width==10 && rows.front().zone.depth==6,
            "the event uses the current Talk box without an actor or a guessed digit");
        const auto selected=targets.rows[0];
        check(currentTarget({},selected),"same active rectangle is still available");
        if(local==40) {
            automatic=true;
            command(VK_OEM_3);
            check(spoken.find(L"Cipher clue,")==0,"rectangular clue appears in the real browser");
            command(VK_OEM_5);
            check(spoken.find(L"Cipher clue. ")==0 && spoken.find(L"Auto walk")==spoken.npos,
                "rectangle gives manual route directions with auto walk enabled");
            automatic=false;
        }
        put(g+0x40,4.f);
        check(!currentTarget({},selected),"a changed rectangle reach retires old directions");
        put(g+0x40,5.f);
        put(w+0xab,uint8_t{0x10});
        check(!currentTarget({},selected) && fieldTargets({},targets) && fieldEntities({},targets).empty(),
            "crossing alone cannot activate a Talk clue");
        put(w+0xab,uint8_t{1});put(w+0x44,chunk+0x400);put(chunk+0x400,uint16_t{3});
        check(!currentTarget({},selected) && fieldTargets({},targets) && fieldEntities({},targets).empty(),
            "an overridden Talk callback invalidates a clue");
        put(w+0x44,uintptr_t{0});put(g+0x30,0.f);
        check(!currentTarget({},selected) && fieldTargets({},targets) && fieldEntities({},targets).empty(),
            "invalid half extent cannot create or retain a target");
        put(g+0x30,10.f);put(chunk,length+1);
        check(fieldTargets({},targets) && fieldEntities({},targets).empty(),"unknown script revision has no clue");
    };
    box("bsil0600",402468,49,40,L"Cipher clue");
    box("bsil0000",123402,55,31,L"Beach cipher clue A");
    box("bsil0000",123402,55,32,L"Beach cipher clue B");
    box("bsil0400",296909,30,25,L"Cipher clue");
    box("djyt0200",4604,12,9,L"Registration counter");
    box("luca0100",71624,61,48,L"Broadcast window");
    put(chunk,14597u);put(chunk+0x34,uint16_t{25});put(chunk+0x38+4*22,0x200u);
    std::memcpy(reinterpret_cast<void*>(chunk+0x300),"dome0500",9);
    put(w+0x2e,uint16_t{22});put(w+0xab,uint8_t{0x10});
    check(fieldTargets({},targets),"capture a rectangular exit");
    const auto exits=fieldEntities({},targets);
    check(exits.size()==1 && exits.front().name==L"The Beyond" && exits.front().category==L"Exit" &&
        exits.front().zone.shape==3 && exits.front().zone.crossing && !exits.front().zone.talk,
        "Great Hall exit uses a rectangle, not a line through its dimensions");
    put(w+0x44,chunk+0x400);put(chunk+0x408,uint16_t{2});
    check(fieldTargets({},targets) && fieldEntities({},targets).empty(),"box exit requires channel four entry four");
    put(w+0x44,uintptr_t{0});put(w+0xab,uint8_t{0x28});
    put(chunk,81968u);put(chunk+0x34,uint16_t{87});
    std::memcpy(reinterpret_cast<void*>(chunk+0x300),"kino0100",9);
    for(const auto local:std::array<uint16_t,3>{45,46,47}) {
        put(w+0x2e,local);put(chunk+0x38+4*local,0x200u);
        check(fieldTargets({},targets),"capture enabled lift");
        const auto lift=fieldEntities({},targets);
        check(lift.size()==1 && lift.front().name==(local==46?L"Lift down":L"Lift up") &&
            lift.front().category==L"Event" && lift.front().zone.shape==3 && lift.front().zone.crossing &&
            !lift.front().zone.talk,"lift action uses native rectangle and direction");
        const auto selected=targets.rows[0];
        check(currentTarget({},selected),"lift action and prompt still enabled");
        for(const auto flags:std::array<uint8_t,3>{0x08,0x20,0x10}) {
            put(w+0xab,flags);
            check(!currentTarget({},selected) && fieldTargets({},targets) && fieldEntities({},targets).empty(),
                "lift needs both action and prompt channels");
        }
        put(w+0xab,uint8_t{0x28});put(w+0x44,chunk+0x400);
        put(chunk+0x406,uint16_t{5});put(chunk+0x40a,uint16_t{7});
        check(!currentTarget({},selected) && fieldTargets({},targets) && fieldEntities({},targets).empty(),
            "lift rejects an alternate prompt");
        put(chunk+0x406,uint16_t{4});put(chunk+0x40a,uint16_t{6});
        check(!currentTarget({},selected) && fieldTargets({},targets) && fieldEntities({},targets).empty(),
            "lift rejects an alternate action");
        put(w+0x44,uintptr_t{0});
    }
    sceneData();

    const auto named=[&](const char* script,unsigned length,unsigned count,unsigned local,unsigned kind,
                          const char* model,const wchar_t* name,const wchar_t* category) {
        targets.count=1;
        auto& t=targets.rows[0];t={};t.kind=kind;t.entry=kind==2?4:2;
        strcpy_s(t.script,script);strcpy_s(t.modelKey,model);
        t.scriptLength=length;t.scriptWorkers=count;t.local=local;t.end={8,0,0};
        const auto rows=fieldEntities({},targets);
        check(rows.size()==1 && rows.front().name==name && rows.front().category==category &&
            rows.front().zone.crossing==(kind!=1),"verified Chapter 1 name, category and interaction");
        const auto unknown=[&] {
            const auto other=fieldEntities({},targets);
            const bool fallback=other.size()==1 && other.front().name!=name;
            check(kind==1 ? fallback : other.empty() || (fallback && other.front().name==L"Exit 2"),
                "wrong script, worker, model or callback cannot inherit a Chapter 1 identity");
        };
        ++t.scriptLength;unknown();--t.scriptLength;
        ++t.scriptWorkers;unknown();--t.scriptWorkers;
        ++t.entry;unknown();--t.entry;
        const auto saved=t.local;t.local=0;unknown();t.local=saved;
        if(kind==1) {strcpy_s(t.modelKey,"f999");unknown();}
    };
    named("bsil0200",142559,31,10,1,"f087",L"Cipher door",L"Event");
    named("bsil0800",24160,32,6,1,"f095",L"Sphere",L"Event");
    named("bsil0800",24160,32,8,1,"f094",L"Cave cipher switch",L"Event");
    named("bsil0800",24160,32,10,1,"f002",L"Treasure Chest",L"Treasure Chest");
    named("dome0300",21731,27,5,1,"n115",L"Tour guide",L"NPC");
    named("dome0700",23302,43,17,1,"n115",L"Lift guide",L"NPC");
    named("kino0000",103193,76,3,1,"n160",L"Clasko",L"NPC");
    named("genk0000",69900,58,3,1,"n166",L"Hypello assistant",L"NPC");
    named("genk0100",139197,62,3,1,"n148",L"Tobli",L"NPC");
    named("genk0500",22406,22,3,1,"n166",L"Shoopuf attendant",L"NPC");
    named("genk1200",21298,22,1,1,"n166",L"Shoopuf attendant",L"NPC");
    named("bika0800",848809,103,11,1,"n104",L"Pilot",L"NPC");
    named("bika0800",848809,103,38,1,"m267",L"Picket",L"Event");
    named("luca0100",71624,61,33,1,"n114",L"Broadcast staff 1",L"NPC");
    named("luca0100",71624,61,36,1,"n129",L"Broadcast staff 2",L"NPC");
    named("bsvr0000",152143,70,50,2,"",L"Shop",L"Exit");
    named("bsvr0000",152143,70,48,2,"",L"Lulu's house",L"Exit");
    named("bsil0600",402468,49,43,2,"",L"Ancient Road",L"Exit");
    named("klyt0000",104618,125,91,5,"",L"Voices in the trees",L"Event");
    named("klyt0100",149664,121,115,5,"",L"Password checkpoint",L"Event");
    named("dome0600",20675,22,20,5,"",L"Riddle",L"Event");
    named("dome0700",23302,43,36,2,"",L"Lift crossing 1",L"Exit");
    named("luca0100",71624,61,50,2,"",L"Bridge",L"Exit");
    named("guad0000",146121,71,62,5,"",L"Farplane guard",L"Event");
    named("djyt0000",53198,31,28,5,"",L"Interview",L"Event");
    named("kino0500",32074,44,33,5,"",L"Lift approach",L"Event");
    named("kino0100",81968,87,50,5,"",L"Sphere signal",L"Event");
    named("kino0100",81968,87,67,5,"",L"Lower ravine",L"Exit");
    named("kino1200",50996,30,26,5,"",L"Ravine encounter",L"Event");
    named("kino1200",50996,30,27,5,"",L"Ravine path",L"Exit");
}
