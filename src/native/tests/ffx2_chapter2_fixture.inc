template<class Cases>
void chapterRectangles(Cases cases) {
    using namespace x2nav;
    Targets targets{};
    const auto ctrl=target(Ffx2Only::FieldController),w=ptr(0x480000),chunk=ptr(0x490000);
    put(ctrl+0xc,uint16_t{1});put(ctrl+0x14,uint16_t{0});put(ctrl+0x18,uint16_t{1});put(ctrl+0x1c,w);
    put(chunk+0xc,0x400u);put(chunk+0x308,uint16_t{8});
    put(w,chunk+0x300);put(w+4,chunk);put(w+0x34,uint16_t{0x80});
    const auto box=[&](const char* script,unsigned length,uint16_t count,uint16_t local,uint8_t kind,
                       uint8_t flags,unsigned entry,const wchar_t* name,const wchar_t* category) {
        const auto g=w+(kind==6?0x284:0x558);
        put(chunk,length);put(chunk+0x34,count);put(chunk+0x38+4*local,0x300u);
        strcpy_s(reinterpret_cast<char*>(chunk+0x400),16,script);
        put(chunk+0x300,kind);put(w+0x2e,local);put(w+0xab,flags);
        put(g,40.f);put(g+8,-20.f);put(g+0x30,10.f);put(g+0x34,.3f);put(g+0x38,6.f);
        put(g+0x1c,-1.f);put(g+0x28,uint16_t{0xffff});put(g+0x40,5.f);
        const bool talk=kind==3 && entry==2;
        check(fieldTargets({},targets) && targets.count==1,"capture a chapter navigation rectangle");
        const auto selected=targets.rows[0];
        const auto rows=fieldEntities({},targets);
        check(selected.entry==entry && currentTarget({},selected) && rows.size()==1 &&
            rows[0].name==name && rows[0].category==category && rows[0].zone.shape==3 &&
            rows[0].zone.crossing!=talk && rows[0].zone.talk==talk && rows[0].zone.center.x==40 &&
            rows[0].zone.width==10 && rows[0].zone.depth==6,"chapter rectangle has the native action and shape");
        const auto inactive=[&] {
            return !currentTarget({},selected) && fieldTargets({},targets) && fieldEntities({},targets).empty();
        };
        if(kind==6) {
            put(g+0x28,uint16_t{400});
            check(inactive(),"a box monitoring another worker must never guide the player");
            put(g+0x28,uint16_t{0xffff});
            put(g+0x38,0.f);
            check(inactive(),"reject empty monitored rectangles");
            put(g+0x38,6.f);
            if(local==69 && std::strcmp(script,"stbv0300")==0) {
                automatic=true;command(VK_OEM_3);
                check(spoken.find(L"Blue tower A,")==0,"tower appears in the field browser");
                command(VK_OEM_5);
                check(spoken.find(L"Blue tower A. ")==0 && spoken.find(L"Auto walk")==spoken.npos,
                    "tower approach remains manual with Auto walk enabled");
                automatic=false;
            }
        }
        put(w+0xab,static_cast<uint8_t>(flags==0x10?0x20:0x10));
        check(inactive(),"a different channel cannot expose the control");
        put(w+0xab,flags);put(w+0x44,chunk+0x500);
        const auto slot=chunk+0x500+(talk?0:entry==4?8:entry==5?6:10);
        if(entry==5) put(chunk+0x50a,uint16_t{6});
        put(slot,static_cast<uint16_t>(entry));
        check(currentTarget({},selected),"matching callback override stays valid");
        put(slot,uint16_t{3});
        check(inactive(),"alternate callback retires the box");
        put(w+0x44,uintptr_t{0});put(chunk,length+1);
        check(fieldTargets({},targets) && fieldEntities({},targets).empty(),"unknown revision has no named box");
    };
    cases(box);
    put(ctrl+0x18,uint16_t{0});sceneData();
}

void chapterTwoRectangles() {
    chapterRectangles([](const auto& box) {
        box("stbv0300",64410,100,69,6,0x20,2,L"Blue tower A",L"Event");
        box("stbv0300",64410,100,74,6,0x20,2,L"Red tower C",L"Event");
        box("bvyt0500",52100,65,56,6,0x20,2,L"Central lift",L"Exit");
        box("guad0500",18694,25,16,3,0x10,4,L"Living room",L"Exit");
        box("guad0600",29659,30,22,3,1,2,L"Hidden passage switch",L"Event");
        box("guad0800",104964,87,57,3,1,2,L"Security override 1",L"Event");
        box("guad0800",104964,87,58,3,1,2,L"Security override 2",L"Event");
        box("guad0800",104964,87,59,3,1,2,L"Security override 3",L"Event");
        box("guad0800",104964,87,60,3,1,2,L"Security door control",L"Event");
        box("bvyt1100",22450,48,23,3,1,2,L"Lift destination switch",L"Event");
        box("stbv0600",10362,27,16,3,0x20,6,L"Labyrinth switch A",L"Event");
        box("nagi0500",54608,63,34,3,0x28,5,L"Cavern warp 1",L"Event");
        box("kami0300",212949,65,45,3,1,2,L"North calibration tower D",L"Event");
        box("kami0300",212949,65,47,3,0x10,4,L"Remote calibration",L"Event");
        box("nagi0000",500068,183,155,3,1,2,L"Travel counter",L"Event");
    });
}

template<class Cases>
void chapterNames(Cases cases) {
    using namespace x2nav;
    Targets targets{};targets.count=1;
    auto& t=targets.rows[0];
    const auto named=[&](const char* script,unsigned length,unsigned count,unsigned local,unsigned kind,
                         const char* model,const wchar_t* name,const wchar_t* category,unsigned entry=2) {
        t={};t.kind=kind;t.entry=kind==2?4:entry;t.local=local;t.end={8,0,0};
        strcpy_s(t.script,script);strcpy_s(t.modelKey,model);
        t.scriptLength=length;t.scriptWorkers=count;
        const auto rows=fieldEntities({},targets);
        check(rows.size()==1 && rows.front().name==name && rows.front().category==category &&
            rows.front().zone.crossing==(kind!=1),"chapter target has the expected destination and category");
        const auto unknown=[&] {
            const auto other=fieldEntities({},targets);
            check(other.empty() || other.front().name!=name,"mismatched chapter binding stays unnamed");
        };
        ++t.scriptLength;unknown();--t.scriptLength;
        t.script[0]='!';unknown();t.script[0]=script[0];
        ++t.scriptWorkers;unknown();--t.scriptWorkers;
        // Celsius Bridge crew are named by model in any story Talk entry or local.
        const bool crew=std::strncmp(script,"hiku",4)==0 && (std::strcmp(model,"n191")==0 ||
            std::strcmp(model,"n063")==0 || std::strcmp(model,"n316")==0);
        if(!crew) {
            ++t.entry;unknown();--t.entry;
            t.local=0;unknown();t.local=local;
        }
        if(kind==1) {
            strcpy_s(t.modelKey,"n999");unknown();strcpy_s(t.modelKey,model);
            if(t.modelKey[0]=='n' || t.modelKey[0]=='c') {
                t.shop=true;unknown();t.shop=false;t.party=1;unknown();t.party=-1;
                t.speaker=true;t.labelBytes=3;unknown();
            }
        }
    };
    cases(named);
}

void chapterTwoNames() {
    chapterNames([](const auto& named) {
        named("kino0400",34546,44,14,1,"f095",L"Lost sphere",L"Event");
        named("kino0400",34546,44,39,5,"",L"Highroad search 1",L"Event");
        named("mtgz1300",80669,74,47,5,"",L"Spring encounter",L"Event");
        named("mtgz1300",80669,74,42,2,"",L"Scar Cave 1",L"Exit");
        named("bika0000",47247,51,47,5,"",L"Oasis approach",L"Event");
        named("bika0800",848809,103,8,1,"n108",L"Nhadala",L"NPC");
        named("guad0000",146121,71,51,2,"",L"Chateau entrance",L"Exit");
        named("guad0700",49853,20,18,5,"",L"Duty Calls approach",L"Event");
        named("guad0800",104964,87,41,1,"f002",L"Treasure Chest",L"Treasure Chest");
        named("bvyt0500",52100,65,25,1,"f084",L"Central lift switch A",L"Event");
        named("stbv0300",64410,100,14,1,"f084",L"Security instructions",L"Event");
        named("bvyt1300",5399,15,9,5,"",L"Restricted area",L"Exit");
        named("stbv0400",49963,106,34,5,"",L"Moving platforms",L"Event");
        named("stbv0700",37433,51,35,5,"",L"Labyrinth encounter",L"Event");
        named("stbv0500",99187,38,36,5,"",L"Sanctum approach",L"Event");
        named("nagi0700",5016,15,3,1,"n160",L"Clasko",L"NPC");
        named("nagi0000",500068,183,136,1,"f002",L"Treasure Chest",L"Treasure Chest");
        named("nagi0800",186881,102,54,1,"f002",L"Treasure Chest",L"Treasure Chest");
        named("dome0100",35096,43,4,1,"f013",L"Monkey 1",L"Event");
    });
}
