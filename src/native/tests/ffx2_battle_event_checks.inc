// Literal event layouts for the experimental hook fixture.
template<class Capture,class BeforeDrain>
void timedEvents(const char* scenario,Capture capture,BeforeDrain beforeDrain);
void scanChecks() {
    constexpr uintptr_t panel=0xdb8200,visible=0xdb7ce4,labels=0x2500000,description=0x2600000;
    const auto tick=[] {call(Ffx2Only::BattleMessageTick);};
    put(battleAddress(Ffx2Only::BattlePhase),uint8_t{1});
    put(address(visible),1u);
    put(address(0xa103b0),labels);put(address(0xa103a8),uint8_t{0});
    memory[labels]=kernelTable(0x20,8,{{0x11,{"Fire",""}},{0x19,{"Weak",""}}});
    memory[description]=encode("A guard.");
    put(address(panel+0x1ac),description);
    // The two 24-icon strips are sparse. Both captions rotate while every
    // occupied icon remains visible. A stale pointer in a blank cell is inert.
    constexpr uintptr_t poison=description+0x100,power=poison+0x100,sleep=power+0x100;
    memory[poison]=encode("Poison");memory[power]=encode("Power down");memory[sleep]=encode("Sleep");
    auto strip=[](uintptr_t at,unsigned slot,uint8_t id,int16_t amount,uintptr_t text) {
        auto& cells=memory[at];cells.resize(24*8,0xff);
        auto p=cells.data()+slot*8;p[0]=id;std::memcpy(p+2,&amount,2);std::memcpy(p+4,&text,4);
    };
    put(address(panel+0x25),uint8_t{2});put(address(panel+0xe8),uint8_t{1});
    strip(address(panel+0x28),0,0xff,0,sleep);
    strip(address(panel+0x28),3,2,1,poison);
    strip(address(panel+0x28),23,0x14,-2,power);
    strip(address(panel+0xec),7,5,1,sleep);
    auto& view=memory[address(panel)];
    view={1,3,0,16,16,0,0,0,120,0,0,0,144,1,0,0,10,0,0,0,20,0,0,0,0,255,255,255,255,255};
    tick();check(drain().empty(),"Scan opening animation reveals nothing");
    view[1]=4;put(address(visible),0u);tick();check(drain().empty(),"hidden Scan panel reveals nothing");
    put(address(visible),1u);
    put(address(0xa103a8),uint8_t{1});tick();tick();
    check(drain().empty(),"busy labels defer the whole Scan page");
    put(address(0xa103a8),uint8_t{0});
    timedEvents("first Scan with queue retry",[&]{queueReady=false;tick();queueReady=true;tick();tick();},[&]{
        memory[description]=encode("Later");view[8]=60;memory[poison]=encode("Different");
    });
    check(spoken==L"Scan. Goon: HP 120/400. MP 10/20. Fire: Weak. Status: Poison, Power down 2. Immune: Sleep. A guard." && emitted.size()==1,
        "Scan retries and copies name, pairs, elements, both sparse status strips and description once");
    put(address(panel+0x24),uint8_t{23});tick();
    check(drain().empty(),"rotating icon caption does not repeat Scan");
    view[1]=5;tick();view[1]=4;put(address(panel+0x25),uint8_t{});put(address(panel+0xe8),uint8_t{25});
    timedEvents("warm Scan",tick,[]{});
    check(spoken==L"Scan. Goon: HP 60/400. MP 10/20. Fire: Weak. Later","empty and malformed strips cannot leak old names");
    put(address(panel+0x25),uint8_t{24});put(address(panel+0xe8),uint8_t{24});
    for(unsigned i=0;i<24;++i) {
        strip(address(panel+0x28),i,2,1,poison);strip(address(panel+0xec),i,5,1,sleep);
    }
    timedEvents("four rapid Scan pages with 48 icons",[&]{
        for(unsigned i=0;i<4;++i) {view[1]=5;tick();view[1]=4;tick();}
    },[]{});
    check(emitted.size()==1 && spoken.find(L"Immune: Sleep")!=spoken.npos,"only the latest full Scan page survives");
    view[1]=5;tick();view[1]=4;view[8]=120;tick();view[0]=0;tick();
    check(drain().empty(),"closing Scan retires queued speech");
    view[0]=1;view[4]=255;tick();check(drain().empty(),"invalid Scan target is silent");
    view[4]=16;put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{1});tick();
    check(drain().empty(),"Last Mission cannot publish main-story Scan");
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{0});tick();call(Ffx2Only::BattleStart);
    check(drain().empty(),"battle start retires Scan");view[0]=0;
}
constexpr uintptr_t MessageText=0x610000,PopupBytes=0x620000;
void putSlot(unsigned slot,const unsigned char (&bytes)[16]) {
    std::memcpy(memory[battleAddress(Ffx2Only::BattleMessageQueue)].data()+slot*16,bytes,sizeof bytes);
}
template<class Capture,class BeforeDrain>
void timedEvents(const char* scenario,Capture capture,BeforeDrain beforeDrain) {
    const auto start=Clock::now();capture();
    const auto copied=Clock::now();beforeDrain();
    const auto ready=Clock::now();drain();
    const auto done=Clock::now();
    check(!emitted.empty(),"timed capture produces prepared speech");
    if(emitted.empty()) return;
    auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
    std::printf("Battle %s (ms): native %.3f, held %.3f, first prepared %.3f, all prepared %.3f\n",
        scenario,ms(start,copied),ms(copied,ready),ms(start,firstOutput),ms(start,done));
}
void busyChecks(const unsigned char (&learned)[16],const unsigned char (&steal)[16]) {
    const auto tick=[] {call(Ffx2Only::BattleMessageTick);};
    for(unsigned i=0;i<8;i+=2) {putSlot(i,learned);putSlot(i+1,steal);}
    timedEvents("eight occupied slots",tick,[]{memory[MessageText]=encode("Replacement");});
    check(emitted.size()==8,"all eight active slots survive one delayed drain");
    for(unsigned i=0;i<emitted.size();++i)
        check(emitted[i]==(i%2?L"Steal 20 gil":L"Learned X"),"queue order and owned pre-replacement text");
    call(Ffx2Only::BattleCommandOpen);call(Ffx2Only::BattleCommandHelp,0x3000);
    call(Ffx2Only::BattleStart);check(drain().empty(),"new encounter retires pending menu speech");
}
void messageChecks() {
    // Queue slot 0: active, actor 0, encoded pointer 0x610000, 16 frames.
    const unsigned char learned[16]={1,0,0,0,0x00,0x00,0x61,0x00,0,0,0,0,16,0,0,0};
    const unsigned char sameFewerFrames[16]={1,0,0,0,0x00,0x00,0x61,0x00,0,0,0,0,8,0,0,0};
    memory[MessageText]=encode("Learned X");putSlot(0,learned);
    const auto tick=[] {call(Ffx2Only::BattleMessageTick);};
    timedEvents("cold queue line",tick,[]{});check(spoken==L"Learned X","literal queue slot speaks a new battle message");
    putSlot(0,sameFewerFrames);call(Ffx2Only::BattleMessageTick);
    check(drain().empty(),"decreasing frames on the same active queue entry do not repeat");
    // A repeated action can reuse its pointer and actor. Once a renewed
    // countdown is observed, the old frame count cannot veto a retry.
    putSlot(0,learned);queueReady=false;tick();queueReady=true;
    check(drain().empty(),"busy speech queue declines a repeated action");
    putSlot(0,sameFewerFrames);tick();
    check(drain()==L"Learned X","retry a renewed action after its frames fall to the previous count");
    const unsigned char steal[16]={1,0,0,0,0x00,0x01,0x61,0x00,0,0,0,0,16,0,0,0};
    memory[MessageText+0x100]=encode("Steal 20 gil");putSlot(0,steal);
    timedEvents("warm queue line",tick,[]{});check(spoken==L"Steal 20 gil","new queue pointer speaks independently");

    // Exercise the actual 0x12 0x30 / 0x12 0x31 substitution controls.
    auto variableLine=encode("Learned ");variableLine.pop_back();
    variableLine.insert(variableLine.end(),{0x12,0x30});
    auto middle=encode(" from ");variableLine.insert(variableLine.end(),middle.begin(),middle.end()-1);
    variableLine.insert(variableLine.end(),{0x12,0x31});
    auto suffix=encode("!");variableLine.insert(variableLine.end(),suffix.begin(),suffix.end());
    memory[MessageText+0x200]=std::move(variableLine);
    constexpr uintptr_t ValueString=0x640000,ValueRecords=0x650000;
    memory[ValueString]=encode("Potion");
    std::vector<unsigned char> values(36,0);const std::uint32_t recordBase=ValueRecords;
    std::memcpy(values.data()+32,&recordBase,4);memory[battleAddress(Ffx2Only::ValueRecords)]=std::move(values);
    std::vector<unsigned char> records(32,0);records[1]=1;const std::int32_t learnedCount=17;
    std::memcpy(records.data()+4,&learnedCount,4);records[17]=0;
    const std::uint32_t valueString=ValueString;std::memcpy(records.data()+20,&valueString,4);
    memory[ValueRecords]=std::move(records);
    const unsigned char substituted[16]={1,0,0,0,0x00,0x02,0x61,0x00,0,0,0,0,16,0,0,0};
    putSlot(0,substituted);call(Ffx2Only::BattleMessageTick);
    memory[ValueRecords][4]=18;
    memory[ValueString]=encode("Ether");
    check(drain()==L"Learned 17 from Potion!","literal 12 30 numeric and 12 31 string substitutions decode");

    call(Ffx2Only::BattleMessageTick);
    check(drain()==L"Learned 18 from Ether!","same message with changed value owns a new line");
    call(Ffx2Only::BattleMessageTick);
    check(drain().empty(),"unchanged substituted message is not repeated");

    // An incomplete text pointer does not commit the seen slot. A later tick
    // retries and speaks once its owned bytes are available.
    const unsigned char unavailable[16]={1,0,0,0,0x00,0x03,0x61,0x00,0,0,0,0,16,0,0,0};
    putSlot(0,unavailable);call(Ffx2Only::BattleMessageTick);
    check(drain().empty(),"unreadable queue text remains silent without poisoning dedupe");
    put(battleAddress(Ffx2Only::Charset),0u);
    memory[MessageText+0x300]=encode("Oversoul!");tick();
    check(drain().empty(),"missing charset does not consume a retriable message");
    put(battleAddress(Ffx2Only::Charset),0x600000u);
    memory[MessageText+0x300]=encode("Oversoul!");call(Ffx2Only::BattleMessageTick);
    check(drain()==L"Oversoul!","same queue slot retries when text becomes readable");

    // Battle start retires per-battle queue dedupe so the same native slot in
    // the next encounter is a fresh event.
    call(Ffx2Only::BattleStart);putSlot(0,unavailable);call(Ffx2Only::BattleMessageTick);
    check(drain()==L"Oversoul!","battle start resets message dedupe for the next battle");
    putSlot(0,steal);call(Ffx2Only::BattleMessageTick);call(Ffx2Only::BattleStart);
    check(drain().empty(),"battle start retires a queued old-episode message before worker drain");
    call(Ffx2Only::BattleMessageTick);check(drain()==L"Steal 20 gil","fresh queue sample recovers after old-episode retirement");
    busyChecks(learned,steal);
}
void popupChecks() {
    // Popup: target 0x10, HP label, flags bit 0, signed HP damage 123.
    const unsigned char popup[20]={0x10,0,0,0,0,0,1,0,123,0,0,0,0,0,0,0,0,0,0,0};
    logCaptureHandler.store(captureTestLog);
    const auto before=unresolved;
    memory.erase(PopupBytes);call(Ffx2Only::BattlePopup,PopupBytes);
    check(drain().empty() && unresolved==before+1,"unreadable popup produces one worker diagnostic");
    putBytes(PopupBytes,popup,sizeof popup);call(Ffx2Only::BattlePopup,PopupBytes);
    check(drain()==L"Goon: 123 damage" && !interrupted,"literal HP popup uses noninterrupting shared damage wording");
    const unsigned char both[20]={0x18,0,0,0,0,0,3,0,123,0,0,0,0xf4,0xff,0xff,0xff,0,0,0,0};
    putBytes(PopupBytes,both,sizeof both);call(Ffx2Only::BattlePopup,PopupBytes);drain();
    check(emitted.size()==2 && emitted[0]==L"Thug: 123 damage" && emitted[1]==L"Thug: restored 12 MP",
        "HP then signed MP popup results preserve native field order and shared wording");
    const unsigned char heal[20]={0x10,0,0,0,0,0,1,0,0xed,0xff,0xff,0xff,0,0,0,0,0,0,0,0};
    putBytes(PopupBytes,heal,sizeof heal);call(Ffx2Only::BattlePopup,PopupBytes);
    check(drain()==L"Goon: healed for 19","negative popup amount uses shared healing wording");
    const unsigned char mpDamage[20]={0x10,0,0,0,0,0,2,0,0,0,0,0,7,0,0,0,0,0,0,0};
    putBytes(PopupBytes,mpDamage,sizeof mpDamage);call(Ffx2Only::BattlePopup,PopupBytes);
    check(drain()==L"Goon: 7 MP damage","positive MP popup uses shared damage wording");
    const unsigned char silentLabel[20]={0x10,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    putBytes(PopupBytes,silentLabel,sizeof silentLabel);call(Ffx2Only::BattlePopup,PopupBytes);
    check(drain()==L"Goon: Miss" && !interrupted,"enemy miss names the target without a numeric flag");
    auto miss=std::array<unsigned char,20>{1,1};
    putBytes(PopupBytes,miss.data(),miss.size());call(Ffx2Only::BattlePopup,PopupBytes);
    memory[chr(1)+NameOffset]=encode("Other");
    check(drain()==L"Rikku: Miss","party miss owns its name at popup time");
    memory[chr(1)+NameOffset]=encode("Rikku");
    const auto logged=popupLogs;
    auto silentLabelTwo=std::array<unsigned char,20>{0x10,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    putBytes(PopupBytes,silentLabelTwo.data(),silentLabelTwo.size());call(Ffx2Only::BattlePopup,PopupBytes);
    check(drain().empty() && popupLogs==logged+1 && lastPopupLog==2,"second unresolved label also stays silent and logs its value");
    auto unknown=silentLabelTwo;unknown[1]=9;
    putBytes(PopupBytes,unknown.data(),unknown.size());call(Ffx2Only::BattlePopup,PopupBytes);
    check(drain().empty() && popupLogs==logged+2 && lastPopupLog==9,"other unbound labels log without guessed words");
    logCaptureHandler.store(nullptr);

    putBytes(PopupBytes,both,sizeof both);
    timedEvents("eight rapid popups",[]{for(unsigned i=0;i<8;++i) call(Ffx2Only::BattlePopup,PopupBytes);},[]{});
    check(emitted.size()==16,"rapid HP and MP events keep all numeric results");
}
void deathChecks() {
    // Death hook is split around native mutation: the first half copies the
    // name and sees latch 0; only the after half sees the native latch become 1.
    const auto death=installed.at(battleAddress(Ffx2Only::BattleDeath));Event e;e.epoch=epoch;e.args[1]=0x10;
    death.first(e);memory[chr(0x10)+NameOffset]=encode("Thug");
    put(chr(0x10)+0x1787,uint8_t{1});death.second(e);
    check(drain()==L"Goon: KO","before/after death transition speaks the shared KO suffix");
    e={};e.epoch=epoch;e.args[1]=0x10;death.first(e);death.second(e);
    check(drain().empty(),"already-latched actor does not announce another death");

    put(chr(0x10)+0x1787,uint8_t{0});e={};e.epoch=epoch;e.args[1]=0x10;
    death.first(e);call(Ffx2Only::BattleStart);put(chr(0x10)+0x1787,uint8_t{1});death.second(e);
    check(drain().empty(),"an old death cannot follow a nested encounter reset");
}
void gameOverChecks() {
    const auto state=battleAddress(Ffx2Only::BattlePhase);
    const auto outcome=address(0x9f84b5);
    auto observe=[&](uint8_t phase,uint8_t result,uint8_t gameOver) {
        put(state,phase);put(outcome,result);put(outcome+2,gameOver);
        observeBattleOutcome(epoch);
    };
    call(Ffx2Only::BattleStart);
    observe(1,1,1);observe(0x1b,1,0);observe(0x1c,2,1);observe(0x21,1,0);
    check(drain().empty(),"an individual KO, pending check, victory or scripted loss cannot say game over");
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{1});observe(0x1c,1,1);
    check(drain().empty(),"Last Mission is independent");put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{0});
    queueReady=false;observe(0x1c,1,1);queueReady=true;
    check(drain().empty(),"a busy queue never blocks game over");
    timedEvents("committed defeat",[&]{observe(0x1d,1,1);observe(0x23,1,1);},[&]{put(outcome,uint8_t{});});
    check(emitted==std::vector<std::wstring>{L"Game over."} && interrupted,
        "game over interrupts once, independently of the title load and pending damage");
    observe(0x24,1,1);check(drain().empty(),"holding the outcome never repeats it");
    call(Ffx2Only::BattleStart);observe(0x1c,1,1);call(Ffx2Only::BattleStart);
    check(drain().empty(),"next battle retires a queued game over");
    observe(0x1c,1,1);check(drain()==L"Game over.","a new battle can report another defeat");
    put(state,uint8_t{});put(outcome,uint8_t{});put(outcome+2,uint8_t{});
}
void rewardChecks() {
    // Rewards: exp/gil at +0/+4; each item is count + id; names use the
    // already-built synthetic grid/dressphere tables.
    std::array<unsigned char,0x1c8> reward{};
    reward[0]=0x34;reward[1]=0x12;reward[4]=0x78;reward[5]=0x56;
    reward[0x182]=1;reward[0x184]=4;reward[0x185]=0x50;
    reward[0x1a4]=1;reward[0x1a6]=1;reward[0x1a7]=0x60;
    const uintptr_t accessories=0x2500000,keys=0x2600000;
    memory[accessories]=kernelTable(2,8,{{0x9001,{"Ring",""}}});
    memory[keys]=kernelTable(2,8,{{0x7002,{"Key",""}}});
    put(battleAddress(Ffx2Only::KernelAccessoryText),accessories);put(battleAddress(Ffx2Only::KernelKeyItemText),keys);
    reward[0x11c]=1;reward[0x11f]=0x20;reward[0x12e]=3;
    reward[0x13e]=1;reward[0x140]=1;reward[0x141]=0x90;reward[0x150]=2;
    reward[0x160]=1;reward[0x162]=2;reward[0x163]=0x70;reward[0x172]=1;
    std::memcpy(memory[battleAddress(Ffx2Only::BattleRewards)].data(),reward.data(),reward.size());
    const auto beforeWrongSource=presentedRewards.size();call(Ffx2Only::BattleResultsOpen,0,1);
    check(presentedRewards.size()==beforeWrongSource,"non-battle results source is ignored");
    call(Ffx2Only::BattleResultsOpen,0,2);
    check(presentedRewards.size()==beforeWrongSource+1,"battle results opening snapshots shared FFX review once");
    if(!presentedRewards.empty()) {
        const auto& got=presentedRewards.back();
        check(got.exp==0x1234 && got.gil==0x5678 && got.gridCount==1 && got.dressCount==1,
            "results snapshot retains totals and both reward counts");
        check(got.gridBytes && got.dressBytes,"results snapshot captures owned reward names");
        check(got.items[0].id==0x2000 && got.items[0].count==3 && got.items[0].size &&
              got.items[8].id==0x9001 && got.items[8].count==2 && got.items[8].size &&
              got.items[16].id==0x7002 && got.items[16].count==1 && got.items[16].size,
              "all three lists use the game draw order and quantity words");
        check(!got.ap[0].count && got.ap[1].size && got.ap[1].count==7,"only continuous AP increases survive through results");
    }
    call(Ffx2Only::BattleResultsUpdate);check(presentedRewards.size()==beforeWrongSource+1,"ready review does not resubmit unchanged totals");
    constexpr uintptr_t member=0x2700000,prompt=0x2800000;
    put(address(0x12bdb0c),1u);put(battleAddress(Ffx2Only::CharacterRosterCount),1u);
    put(battleAddress(Ffx2Only::CharacterRoster),member);put(member,uint8_t{1});
    put(battleAddress(Ffx2Only::NameTableIndex),0);memory[battleAddress(Ffx2Only::CharacterNames)+40]=encode("Rikku");
    auto update=[](unsigned phase) {put(battleAddress(Ffx2Only::BattleResultsState),phase);call(Ffx2Only::BattleResultsUpdate);};
    const auto marker=address(0x12beec8);
    put(marker,uint8_t{255});update(9);check(drain().empty(),"no level inferred from earned EXP");
    put(marker,uint8_t{0});queueReady=false;update(9);queueReady=true;
    put(marker,uint8_t{1});update(9);update(9);
    check(drain()==L"Rikku: Level up." && emitted.size()==1,"level banner retries and speaks once");
    put(marker,uint8_t{15});update(13);check(drain().empty(),"fast forward keeps the same banner");
    put(address(0x18ce9b0),prompt);memory[prompt]=encode("Next");
    put(address(0x12bee04),uint16_t{0});update(14);check(drain().empty(),"hidden results prompt stays silent");
    put(address(0x12bee04),uint16_t{1});update(14);update(14);
    check(drain()==L"Next" && emitted.size()==1,"award page does not announce Exit early");
    update(13);update(14);update(14);
    check(drain()==L"Next" && emitted.size()==1,"returning to state 14 announces the new prompt once");
    put(address(0x12bee04),uint16_t{0});update(14);
    put(address(0x12bee04),uint16_t{1});update(14);update(14);
    check(drain()==L"Next" && emitted.size()==1,"showing the hidden prompt again announces it once");
    memory[prompt]=encode("Exit");update(19);update(19);memory[prompt]=encode("Later");
    check(drain()==L"Exit" && emitted.size()==1,"visible final prompt is copied once");
    put(battleAddress(Ffx2Only::BattleResultsState),0x18u);call(Ffx2Only::BattleResultsUpdate);
    check(reviewCloses==1 && !rewardsActive(),"terminal results state closes the shared review");
    put(battleAddress(Ffx2Only::BattleResultsState),0u);
    reward[0]=0xcd;reward[1]=0xab;std::memcpy(memory[battleAddress(Ffx2Only::BattleRewards)].data(),reward.data(),reward.size());
    put(marker,uint8_t{0xff});
    call(Ffx2Only::BattleResultsOpen,0,2);
    check(presentedRewards.size()==beforeWrongSource+2 && presentedRewards.back().exp==0xabcd,
        "reopened results capture fresh totals");
    put(marker,uint8_t{0});update(9);
    put(marker,uint8_t{15});memory[prompt]=encode("Exit");update(14);
    check(drain()==L"Exit" && emitted==std::vector<std::wstring>{L"Rikku: Level up.",L"Exit"},
        "immediate skip preserves a new level and single-page Exit in order");
    // Leave the old saturated marker in place across this open.
    acceptRewards=false;call(Ffx2Only::BattleResultsOpen,0,2);
    memory[battleAddress(Ffx2Only::BattleRewards)].assign(0x1c8,0);acceptRewards=true;
    update(9);update(13);update(14);
    check(drain()==L"Exit" && emitted.size()==1,"a leftover frame 15 cannot announce another level");
    check(presentedRewards.size()==beforeWrongSource+3 && presentedRewards.back().exp==0xabcd,
        "retry keeps opening totals after the native countdown");
    call(Ffx2Only::BattleStart);
    check(!rewardsActive(),"next battle retires a review even without the final results update");
    reward[0x11c]=9;
    std::memcpy(memory[battleAddress(Ffx2Only::BattleRewards)].data(),reward.data(),reward.size());
    call(Ffx2Only::BattleResultsOpen,0,2);
    check(!presentedRewards.back().items[0].size && presentedRewards.back().items[8].size &&
          !presentedRewards.back().ap[1].count,"bad count cannot spill into the next list or restore old AP");
    call(Ffx2Only::BattleStart);
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{1});call(Ffx2Only::BattleResultsOpen,0,2);
    check(!rewardsActive() && presentedRewards.size()==beforeWrongSource+4,"Last Mission stays silent");
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{0});
}
