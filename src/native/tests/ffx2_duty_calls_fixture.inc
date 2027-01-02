// Synthetic identities, slots and value records. The installed replay checks
// the ATEL setters and the token positions used here against the Steam VBF.
void dutyChecks() {
    using namespace ffx;
    ++epoch;missionImage();spoken.clear();tones.clear();
    const uintptr_t Save=Base+0x9f8510,Controller=Base+0xd924d8,Worker=0x31000000,Chunk=0x32000000;
    const uintptr_t Values=Base+0x12ef5b0,Controls=0x35000000,Keys=0x36000000;
    iconBindings(false,false,4,51,"Enter");
    memory[Base+0x9f68a0]={0};
    memory[Save].resize(0x138);put<uint16_t>(Save,0,88);
    memory[Controller].resize(0x40);put<unsigned>(Controller,0x1c,Worker);
    memory[Worker].resize(0x30);put<unsigned>(Worker,4,Chunk);put<unsigned>(Worker,0,Chunk+0x88);
    memory[Chunk].resize(0xd318);
    put<unsigned>(Chunk,0,49853);put<unsigned>(Chunk,0xc,0x4c4);
    put<unsigned>(Chunk,0x20,0xd2d4);put<unsigned>(Chunk,0x30,0xb34);
    put<uint16_t>(Chunk,0x34,20);put<unsigned>(Chunk,0x38,0x88);put<uint16_t>(Chunk,0x88,1);
    std::memcpy(memory[Chunk].data()+0x4c4,"guad0700",9);
    put<unsigned>(Chunk,0x88+0x14,0x4d0);
    put<unsigned>(Chunk,0x4d0+14*8,0x5c000020);put<unsigned>(Chunk,0x4d0+14*8+4,1);
    put<unsigned>(Chunk,0x4d0+15*8,0x5c000024);put<unsigned>(Chunk,0x4d0+15*8+4,1);
    put<unsigned>(Chunk,0x4d0+17*8,0x5c000030);put<unsigned>(Chunk,0x4d0+17*8+4,1);
    const auto position=[=](unsigned spot) {put<unsigned>(Chunk,0xd304,spot);};
    position(1);
    memory[Window][1]=3;put<unsigned>(Base+Windows,12,Window);
    memory[Text].assign(110,0x31);memory[Text][109]=0;
    memory[Text][73]=0x12;memory[Text][74]=0x31;memory[Text][102]=0x12;memory[Text][103]=0x30;
    memory[Values].resize(32);put<unsigned>(Values,12,Records);
    memory[Records].assign(32,0);memory[Records][1]=memory[Records][17]=0x2c;
    const auto result=[=](unsigned round,unsigned score) {
        put<unsigned>(Records,4,score);put<unsigned>(Records,20,round);
    };
    put<unsigned>(Base+Windows,8,Controls);memory[Controls]=memory[Window];memory[Controls][1]=2;
    put<unsigned>(Controls,0xf4,Keys);memory[Keys].assign(37,0x31);memory[Keys][36]=0;
    memory[Keys][3]=memory[Keys][23]=0xb;memory[Keys][4]=0x40;memory[Keys][24]=0x35;
    const auto tick=[] {x2gagazet::observe(true);drain();};
    const auto line=[](const wchar_t* wanted) {return !spoken.empty() && spoken.back()==wanted;};
    using Clock=std::chrono::steady_clock;
    const auto milliseconds=[](auto span){return std::chrono::duration<double,std::milli>(span).count();};
    const auto start=Clock::now();
    invoke(Open,3);invoke(Ready,Window);drain();
    queueAccepted=false;tick();queueAccepted=true;tick();tick();
    check(spoken.size()==1 && line(L"Duty Calls. Reach 32 in 15 rounds. Hold a direction or release for center. Enter to massage. Center. Round 0 of 15. Satisfaction 0 of 32."),
           "opening owns the HUD, current action binding and rules, with capture retry");
    check(tones==std::vector<float>{880} && repeatAvailable(),"one prompt cue and status available");
    const auto opened=Clock::now();
    constexpr const wchar_t* spots[]={L"Up.",L"Center.",L"Down.",L"Left.",L"Right.",
        L"Up left.",L"Up right.",L"Down left.",L"Down right."};
    for(unsigned i=0;i<9;++i) {position(i);tick();check(line(spots[i]),"all nine selected spots");}
    check(spoken.size()==10 && tones.size()==1,"no repeat beeps for direction changes");
    position(5);x2gagazet::observe(true);position(4);tick();
    check(spoken.size()==11 && line(L"Right."),"rapid movement keeps only current focus");
    result(1,5);tick();tick();
    check(line(L"Round 1 of 15. Satisfaction 5 of 32.") && tones==std::vector<float>({880,1100}),"score gain once");
    result(2,5);tick();
    check(line(L"Round 2 of 15. Satisfaction 5 of 32.") && !tones.empty() && tones.back()==330,"a miss still advances the round");
    if(repeatAvailable()) repeatKey(false);
    result(3,8);position(3);drain();
    check(line(L"Right. Round 2 of 15. Satisfaction 5 of 32.") && interrupts.back() && tones.size()==3,
        "T uses owned score, round and selection without an extra beep");
    tick();check(line(L"Left. Round 3 of 15. Satisfaction 8 of 32."),"simultaneous position and score stay together");
    result(15,31);tick();
    check(line(L"Round 15 of 15. Satisfaction 31 of 32. Target missed.") && !tones.empty() && tones.back()==330,"missed target");
    memory[Window][0]=0;tick();check(!repeatAvailable(),"closed HUD releases T");
    memory[Window][0]=1;result(0,0);tick();
    result(15,35);tick();
    check(line(L"Round 15 of 15. Satisfaction 35 of 32. Target reached.") && !tones.empty() && tones.back()==1320,"over-target result");
    const auto count=spoken.size();
    result(16,35);tick();check(!repeatAvailable(),"out-of-range round");
    result(1,6);tick();check(!repeatAvailable(),"impossible score");
    result(1,3);memory[Records][1]=1;tick();check(!repeatAvailable(),"wrong numeric format");
    memory[Records][1]=0x2c;memory[Text][103]=0x31;tick();check(!repeatAvailable(),"wrong score token");
    memory[Text][103]=0x30;put<uint16_t>(Save,0,87);tick();check(!repeatAvailable(),"wrong room");
    put<uint16_t>(Save,0,88);memory[Base+0x9f68a0]={1};tick();check(!repeatAvailable(),"battle retains T");
    memory[Base+0x9f68a0]={0};memory[Base+0x9c5570]={1};tick();check(!repeatAvailable(),"Last Mission ignored");
    memory[Base+0x9c5570]={0};memory[Chunk][0x4c4]='x';tick();check(!repeatAvailable(),"wrong event");
    memory[Chunk][0x4c4]='g';x2gagazet::observe(true);x2gagazet::observe(false);drain();
    check(spoken.size()==count,"invalid and retired samples cannot announce a result");
    position(9);tick();check(!repeatAvailable(),"unrecognized selection");
    position(1);memory[Keys][24]=0x36;tick();check(!repeatAvailable(),"wrong control binding");
    memory[Keys][24]=0x35;put<unsigned>(Chunk,0x4d0+17*8,0x5c000028);tick();
    check(!repeatAvailable(),"wrong descriptor cannot expose the hidden answer");
    put<unsigned>(Chunk,0x4d0+17*8,0x5c000030);
    memory[IconName].clear();tones.clear();setSetting(Setting::MissionCues,0);
    tick();
    check(tones.empty() && line(L"Duty Calls. Reach 32 in 15 rounds. Hold a direction or release for center. Confirm to massage. Center. Round 1 of 15. Satisfaction 3 of 32."),
        "missing key label falls back to the action and muted cues retain speech");
    setSetting(Setting::MissionCues,1);
    result(15,32);x2gagazet::observe(true);
    for(auto& packet:pending) packet.header.queuedAt-=101;
    drain();
    check(tones.empty() && line(L"Round 15 of 15. Satisfaction 32 of 32. Target reached."),
        "exact target, with a stale tone suppressed");
    const auto before=spoken.size();
    const auto busy=Clock::now();
    for(unsigned i=0;i<100;++i) {position((i+2)%9);x2gagazet::observe(true);}
    const auto captured=Clock::now();drain();
    check(spoken.size()==before+1 && line(L"Down."),"busy worker only emits the last of 100 moves");
    std::printf("Duty Calls ms: opening with retry %.3f, warm sequence %.3f, burst capture %.3f, burst through prepared speech %.3f\n",
        milliseconds(opened-start),milliseconds(busy-opened),milliseconds(captured-busy),milliseconds(Clock::now()-busy));
    const auto closeHud=[=](unsigned round,unsigned score) {
        memory[Controls][0]=memory[Window][0]=0;
        put<unsigned>(Chunk,0xd2f4,round);put<unsigned>(Chunk,0xd2f8,score);
    };
    result(14,30);tick();spoken.clear();tones.clear();
    closeHud(15,32);queueAccepted=false;tick();queueAccepted=true;tick();tick();
    check(spoken==std::vector<std::wstring>{L"Round 15 of 15. Satisfaction 32 of 32. Target reached."} &&
        tones==std::vector<float>{1320} && !repeatAvailable(),"same-tick final update and close survives capture refusal");
    memory[Controls][0]=memory[Window][0]=1;tick();spoken.clear();
    closeHud(14,30);tick();check(spoken.empty(),"early closure never implies a result");
    memory[Controls][0]=memory[Window][0]=1;tick();spoken.clear();
    closeHud(15,36);tick();check(spoken.empty(),"impossible last-round gain stays silent");
    memory[Controls][0]=memory[Window][0]=1;tick();spoken.clear();
    result(15,30);x2gagazet::observe(true);closeHud(15,30);tick();tick();
    check(spoken==std::vector<std::wstring>{L"Round 15 of 15. Satisfaction 30 of 32. Target missed."},
        "already queued final survives window close exactly once");
}
