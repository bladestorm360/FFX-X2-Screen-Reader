void fieldObjectNames() {
    using namespace x2nav;
    Targets targets{};targets.count=1;
    auto& t=targets.rows[0];
    t.kind=1;t.entry=2;t.worker=42; // Runtime slot is independent of script local.
    nav::Browser browser;
    nav::CameraScope camera({0,0,1},{1,0,0},true);
    const auto row=[&] {
        const auto rows=fieldEntities({},targets);
        check(rows.size()==1 && rows.front().worker==42,"naming retains one selectable actor");
        return rows.front();
    };
    const auto unknown=[&] {
        const auto e=row();
        check(e.name==L"Object 43" && e.category==L"Object","unverified chest retains the numbered fallback");
    };
    const auto chests=[&](unsigned first,unsigned last) {
        for(t.local=first;t.local<=last;++t.local) {
            const auto e=row();
            check(e.name.find(L"Treasure Chest")==0 && e.category==L"Treasure Chest",
                "bound treasure uses the FFX chest category and never reveals its contents");
        }
        unknown();
        t.local=first-1;unknown();
        t.local=first;t.entry=6;unknown();t.entry=2;
        ++t.scriptWorkers;unknown();--t.scriptWorkers;
        ++t.scriptLength;unknown();--t.scriptLength;
        t.script[7]='1';unknown();t.script[7]='0';
        t.modelKey[3]='0';unknown();
    };
    strcpy_s(t.script,"hiku3100");t.scriptLength=49680;t.scriptWorkers=65;
    strcpy_s(t.modelKey,"f006");chests(15,18);
    {
        Targets engine{};engine.count=4;
        for(unsigned i=0;i<engine.count;++i) {
            auto& chest=engine.rows[i];chest=t;strcpy_s(chest.modelKey,"f006");
            chest.local=15+i;chest.worker=42+i;
            chest.position={i%2?14.0:-14.0,0,i<2?501.0:460.0};
        }
        const auto rows=fieldEntities({},engine);
        check(rows.size()==4,"four independent Engine Room Talk entries survive equal distances");
        constexpr const wchar_t* labels[]={L"far left",L"far right",L"near left",L"near right"};
        for(unsigned i=0;i<engine.count;++i) {
            const auto found=std::find_if(rows.begin(),rows.end(),[&](const auto& e){
                return e.worker==static_cast<int>(42+i);
            });
            const auto name=std::wstring(L"Treasure Chest, ")+labels[i]+L" from elevator";
            check(found!=rows.end() && found->name==name,"Engine Room chests use stable positions from the elevator");
            check(browser.rowLine(*found,{},4,false,[]{return true;},L"",L"").find(name+L": ")==0 &&
                  browser.rowLine(*found,{},4,true,[]{return true;},L"",L"").find(name+L", ")==0,
                "equal distance pairs keep their distinct positions on P and the indexed row");
        }
    }
    strcpy_s(t.script,"mtgz1200");t.scriptLength=96297;t.scriptWorkers=107;
    strcpy_s(t.modelKey,"f002");chests(18,23);
    strcpy_s(t.modelKey,"f002");t.local=23;t.position={0,0,-76};
    const auto chest=row();
    check(browser.rowLine(chest,{},10,true,[]{return true;},L"",L"")==L"Treasure Chest, 6.8 steps south, 1 of 10",
        "indexed chest uses shared row punctuation");
    strcpy_s(t.modelKey,"f001");t.local=31;t.position={0,0,-88};
    const auto sphere=row();
    check(browser.rowLine(sphere,{},7,true,[]{return true;},L"",L"")==L"Save Sphere, 7.9 steps south, 1 of 7" &&
          browser.rowLine(sphere,{},7,false,[]{return true;},L"",L"")==L"Save Sphere: 7.9 steps south",
        "indexed Save Sphere and P distance use the same wording as FFX");
}

void celsiusPeople() {
    using namespace x2nav;
    Targets targets{};targets.count=1;
    auto& t=targets.rows[0];
    t.kind=1;t.worker=8;t.local=8;t.entry=2;
    const auto named=[&](const wchar_t* name) {
        const auto rows=fieldEntities({},targets);
        check(rows.size()==1 && rows[0].category==L"NPC" && rows[0].name==name,
            "Celsius cabin identity requires the verified actor, script, local and Talk entry");
    };
    for(bool alternate:{false,true}) {
        strcpy_s(t.script,alternate?"hiku3500":"hiku3000");
        t.scriptLength=alternate?80702:80679;t.scriptWorkers=alternate?69:68;
        t.local=8;t.entry=2;strcpy_s(t.modelKey,"n149");
        named(L"O\u2019aka");
        t.entry=3;named(L"Person 9");t.entry=2;
        t.local=6;named(L"Person 9");
        strcpy_s(t.modelKey,"n166");t.entry=21;named(L"Barkeep");
        t.local=8;named(L"Person 9");t.local=6;
        ++t.scriptWorkers;named(L"Person 9");
    }
    strcpy_s(t.script,"hiku2903");t.scriptLength=123570;t.scriptWorkers=69;
    t.local=10;t.entry=2;named(L"Hypello 1"); // Same model, empty speaker line.
    t.local=11;named(L"Hypello 2");
    t.local=12;named(L"Person 9");
    // hiku2900 Bridge crew use story Talk entries without a captured heading.
    strcpy_s(t.script,"hiku2900");t.scriptLength=84310;t.scriptWorkers=56;
    t.local=3;t.entry=22;strcpy_s(t.modelKey,"n191");named(L"Brother");
    t.speaker=true;t.labelBytes=1;named(L"Brother");t.speaker=false;t.labelBytes=0;
    t.local=6;t.entry=20;strcpy_s(t.modelKey,"n063");named(L"Shinra");
    t.local=5;t.entry=18;strcpy_s(t.modelKey,"n316");named(L"Buddy");
    strcpy_s(t.modelKey,"n149");named(L"Person 9");
    strcpy_s(t.modelKey,"n063");++t.scriptLength;named(L"Person 9");
}

void residentNames() {
    using namespace x2nav;
    Target t;t.kind=1;t.entry=2;t.worker=42;t.local=7;
    strcpy_s(t.script,"bika0100");t.scriptLength=95742;t.scriptWorkers=63;
    strcpy_s(t.modelKey,"n106");
    const auto named=[&](const wchar_t* name,const char* what) {
        Entity e;nameTalkEntity(t,{},e);
        check(e.category==L"NPC" && e.name==name,what);
    };
    named(L"Camp worker 5","resident name uses the qualified script, local, model and Talk entry");
    t.local=10;named(L"Camp worker 7","same-model residents have distinct names");
    t.local=11;named(L"Camp worker 8","same-model residents keep their own numbers");
    t.local=8;named(L"Person 43","incorrect local keeps numbered fallback");
    t.local=7;++t.entry;named(L"Person 43","alternate Talk entry keeps numbered fallback");
    --t.entry;++t.scriptWorkers;named(L"Person 43","incorrect bank worker count keeps numbered fallback");
    --t.scriptWorkers;++t.scriptLength;named(L"Person 43","incorrect bank length keeps numbered fallback");
    --t.scriptLength;t.script[7]='1';named(L"Person 43","incorrect bank name keeps numbered fallback");
    t.script[7]='0';strcpy_s(t.modelKey,"n107");named(L"Person 43","incorrect model keeps numbered fallback");
}

void formattedSpeakers() {
    // 09 30 precedes a complete name token on several Celsius Talk pages.
    const auto source=ptr(0x31000)+8;
    for(const char* name:{"Shinra","Buddy","Barkeep"}) {
        namedTalkActor(name);
        const uint8_t heading[]={9,0x30,0x19,0x30,3};
        std::memcpy(reinterpret_cast<void*>(source),heading,sizeof heading);
        command(VK_OEM_3);
        const std::wstring expected(name,name+std::strlen(name));
        check(spoken==expected+L", 2.7 steps east, 1 of 1","formatted dictionary heading names the person");
        put(source+4,uint8_t{0});command(VK_OEM_3);
        check(spoken.find(L"Person 1,")==0,"a formatted mention without a heading stays unnamed");
    }
    writeText(source+2,"Pukutak",3);
    command(VK_OEM_3);
    check(spoken.find(L"Pukutak,")==0,"formatted literal name before the separator names a Macalania speaker");
    writeText(source+2,"Pukutak",0);
    command(VK_OEM_3);
    check(spoken.find(L"Person 1,")==0,"a formatted literal needs a speaker separator");
    const uint8_t empty[]={9,0x30,3,0x19,0x30,3};
    std::memcpy(reinterpret_cast<void*>(source),empty,sizeof empty);
    command(VK_OEM_3);
    check(spoken.find(L"Person 1,")==0,"empty formatted heading cannot leak a name from the body");
}
