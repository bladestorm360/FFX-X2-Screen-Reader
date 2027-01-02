// Independent addresses and mutations from the pinned x86 disassembly.
template<class Mutation>
void observeEffect(unsigned rva,Event e,Mutation mutate) {
    const auto found=installed.find(address(rva));
    check(found!=installed.end(),"event hook at the native address");
    if(found==installed.end()) return;
    e.epoch=epoch;
    const auto hook=found->second;
    if(hook.first) hook.first(e);
    mutate();
    if(hook.second) hook.second(e);
}
void readyChecks() {
    auto& queue=memory[address(0xdb63c0)];
    queue.assign(31*4,0xff);
    Event e;e.args[0]=1;e.result=2;e.caller=address(0x23466b);
    auto enqueue=[&] {
        observeEffect(0x35d000,e,[&]{queue[8]=static_cast<uint8_t>(e.args[0]);queue[9]=1;});
    };
    timedEvents("first ready cue",enqueue,[&]{memory[chr(1)+NameOffset]=encode("Other");});
    check(spoken==L"Rikku ready" && !interrupted,"new party queue entry keeps its actor name");
    memory[chr(1)+NameOffset]=encode("Rikku");
    enqueue();check(drain().empty(),"occupied slot cannot repeat a ready cue");
    queue[8]=0xff;e.args[0]=0x10;enqueue();check(drain().empty(),"enemy readiness is hidden");
    queue[8]=0xff;e.args[0]=1;e.result=31;
    observeEffect(0x35d000,e,[]{});check(drain().empty(),"full ready queue is silent");
    e.result=2;enqueue();call(Ffx2Only::BattleStart);
    check(drain().empty(),"new encounter retires queued readiness");
}
void actionChecks() {
    constexpr uintptr_t EnemyTable=0x2200000;
    memory[EnemyTable]=kernelTable(3,0x18,{{0x4002,{"Bite",""}}});
    put(address(0x9f8168),EnemyTable);
    auto act=[](unsigned who,unsigned target,unsigned command) {
        Event e;e.args[0]=who;e.args[1]=chr(who);e.args[2]=target;e.args[3]=chr(target);
        e.args[6]=command;
        observeEffect(0x2428e0,e,[]{});
    };
    timedEvents("rapid action results",[&] {
        act(1,0x10,0x3000);act(0x10,1,0x4002);act(0,1,0x2000);
    },[]{memory[chr(0x10)+NameOffset]=encode("Other");});
    check(emitted==std::vector<std::wstring>{L"Rikku: Attack on Goon",L"Goon: Bite on Rikku",L"Yuna: Potion on Rikku"},
          "applied results own actor, command and actual target in order");
    memory[chr(0x10)+NameOffset]=encode("Goon");
    act(1,1,0xff);check(drain().empty(),"periodic HP changes have no action");
    act(1,1,0x5004);check(drain().empty(),"only the committed change names the dressphere");
    const auto before=unresolved;
    act(1,1,0x4fff);check(drain().empty() && unresolved==before+1,"unknown command has one diagnostic and no guessed action");
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{1});act(1,1,0x2000);
    check(drain().empty(),"Last Mission shares no actions");
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{0});
    act(1,1,0x2000);++epoch;check(drain().empty(),"stale action stays silent");
}
void healingChecks() {
    const auto heal=[](unsigned before,unsigned after) {
        Event result;result.args[0]=1;result.args[1]=chr(1);
        result.args[2]=1;result.args[3]=chr(1);result.args[6]=0x2000;
        put(chr(1)+0x3b4,before);
        observeEffect(0x2428e0,result,[&] {
            put(chr(1)+0x3b4,after);
            Event nested;nested.args[6]=0xff;observeEffect(0x2428e0,nested,[]{});
            const unsigned char bytes[20]={1,0,1,0,0,0x20,1,0,0x18,0xfc,0xff,0xff};
            putBytes(PopupBytes,bytes,sizeof bytes);
            Event popup;popup.args[0]=PopupBytes;popup.caller=address(0x242df8);popup.parentRva=ffx2HookId(0x2428e0);
            observeEffect(0x35d3c0,popup,[]{});
        });
        put(chr(1)+0x3b4,0u);
        return drain();
    };
    put(chr(1)+0x384,241u);
    check(heal(1,241)==L"Rikku: healed for 240","1000 HP popup reports committed gain after a nested result");
    check(heal(241,241)==L"Rikku: healed for 0","capped healing never claims a gain or speaks damage");
    check(heal(0,40)==L"Rikku: healed for 40","revival reports the HP gained");
}
void killingHitChecks() {
    // The result calls death at 0x242d29, then optionally the numeric popup
    // at 0x242df3. Drain at the result return, before the next battle update.
    memory[chr(0x10)+NameOffset]=encode("Logos");
    memory[chr(0x18)+NameOffset]=encode("Leblanc");
    const auto hit=[](unsigned who,uint8_t target,uint8_t damage,void(*afterDeath)()=nullptr) {
        put(chr(target)+0x13,uint8_t{1});put(chr(target)+0x1787,uint8_t{0});
        Event result;result.args[0]=who;result.args[1]=chr(who);
        result.args[2]=target;result.args[3]=chr(target);result.args[6]=0x3000;
        observeEffect(0x2428e0,result,[&] {
            Event death;death.args[0]=who;death.args[1]=target;
            death.caller=address(0x242d2e);death.parentRva=ffx2HookId(0x2428e0);
            observeEffect(0x2424b0,death,[&] {put(chr(target)+0x1787,uint8_t{1});});
            if(afterDeath) afterDeath();
            if(!damage) return;
            const unsigned char bytes[20]={target,0,1,0,0,0x30,1,0,damage};
            putBytes(PopupBytes,bytes,sizeof bytes);
            Event popup;popup.args[0]=PopupBytes;popup.caller=address(0x242df8);popup.parentRva=death.parentRva;
            observeEffect(0x35d3c0,popup,[]{});
        });
    };
    timedEvents("lethal hits",[&]{hit(1,0x10,14);hit(0x18,1,32);hit(0x18,0x14,11);},[&]{
        memory[chr(0x10)+NameOffset]=encode("Goon");memory[chr(0x18)+NameOffset]=encode("Thug");
    });
    check(emitted==std::vector<std::wstring>{
        L"Rikku: Attack on Logos",L"Logos: 14 damage",L"Logos: KO",
        L"Leblanc: Attack on Rikku",L"Rikku: 32 damage",L"Rikku: KO",
        L"Leblanc: Attack on Paine",L"Paine: 11 damage",L"Paine: KO"} && !interrupted,
        "each lethal action announces damage before its own KO in the same update");
    hit(1,0x10,0);drain();
    check(emitted==std::vector<std::wstring>{L"Rikku: Attack on Goon",L"Goon: KO"},
        "a suppressed popup cannot strand a KO past result return");
    hit(1,0x10,8,[] {
        Event nested;nested.args[2]=1;nested.args[6]=0xff;
        observeEffect(0x2428e0,nested,[]{});
    });
    drain();
    check(emitted==std::vector<std::wstring>{L"Rikku: Attack on Goon",L"Goon: 8 damage",L"Goon: KO"},
        "a nested periodic result cannot consume the enclosing KO");
    hit(1,0x10,0,[]{call(Ffx2Only::BattleStart);});
    check(drain().empty(),"an encounter reset retires the entire lethal result");
    put(chr(0x10)+0x1787,uint8_t{0});
}
void statusChecks() {
    Event e;e.args[0]=1;
    auto& state=memory[chr(1)+0x434];state.assign(28,0);
    put(chr(1)+0x1784,uint8_t{1});
    observeEffect(0x236c70,e,[&]{state[0]=0x20;state[8]=3;});
    check(drain()==L"Rikku: poison, haste","effective flags and timed gains share one line");
    observeEffect(0x236c70,e,[&]{state[8]=2;});
    check(drain().empty(),"duration refresh is not a new gain");
    observeEffect(0x236c70,e,[&]{state[0]=0;state[8]=0;});
    check(drain()==L"Rikku: poison cured, haste ended","loss uses FFX status wording");
    observeEffect(0x236c70,e,[&]{state[4]=state[5]=state[6]=state[7]=state[9]=1;});
    check(drain()==L"Rikku: shell, protect, reflect, regen, slow","effect labels follow effective byte order");
    observeEffect(0x236c70,e,[&]{state[9]=0;state[10]=1;});
    check(drain()==L"Rikku: slow ended, stop","mutually exclusive speed changes");
    observeEffect(0x236c70,e,[&]{state.assign(28,0);});
    check(drain()==L"Rikku: shell ended, protect ended, reflect ended, regen ended, stop ended","timed effects expire once");
    state[0]=0x20;
    observeEffect(0x236c70,e,[&]{state.assign(28,0);state[0]=1;});
    check(drain().empty(),"death latch owns KO and cleanup");
    observeEffect(0x236c70,e,[&]{state[0]=0;});
    check(drain()==L"Rikku: revived","revival is a falling KO edge");
    const auto before=unresolved;
    observeEffect(0x236c70,e,[&]{state[3]=0x80;});
    check(drain().empty() && unresolved==before+1,"unmapped change logs once without guessing");
    e.args[0]=0x10;put(chr(0x10)+0x1784,uint8_t{1});
    auto& hidden=memory[chr(0x10)+0x434];hidden.assign(28,0);
    observeEffect(0x236c70,e,[&]{hidden[0]=0x20;});
    check(drain().empty(),"no unrevealed enemy statuses");
}
void sphereChecks() {
    Event e;e.args[0]=0;e.caller=address(0x23160c);
    const auto job=chr(0)+0x86a;
    put(job,uint16_t{0x5004});
    observeEffect(0x221ed0,e,[]{});check(drain().empty(),"unchanged dressphere stays silent");
    observeEffect(0x221ed0,e,[&]{put(job,uint16_t{0x501a});});
    put(job,uint16_t{0x5004});
    check(drain()==L"Yuna: Spherechange to Dark Knight","committed job is already remapped and copied");
    observeEffect(0x221ed0,e,[&]{put(job,uint16_t{0x501a});call(Ffx2Only::BattleStart);});
    check(drain().empty(),"encounter change inside the commit retires its observation");
}
void effectChecks() {
    put(battleAddress(Ffx2Only::BattlePhase),uint8_t{1});
    logCaptureHandler.store(captureTestLog);
    readyChecks();actionChecks();healingChecks();killingHitChecks();statusChecks();sphereChecks();
    logCaptureHandler.store(nullptr);
}
void apChecks() {
    Event e;e.args[0]=1;e.args[1]=99;
    put(chr(1)+0x670,12u);
    observeEffect(0x235590,e,[&]{put(chr(1)+0x670,15u);});
    observeEffect(0x235590,e,[]{});
    observeEffect(0x235590,e,[&]{put(chr(1)+0x670,19u);});
    e.args[0]=0;put(chr(0)+0x670,5u);
    observeEffect(0x235590,e,[&]{put(chr(0)+0x670,7u);});
    observeEffect(0x235590,e,[&]{put(chr(0)+0x670,1u);});
    check(drain().empty(),"AP waits for battle results");
}
