// Field-text fixture native memory only. No save or game process is required.
void gagazetChecks() {
    using namespace ffx;
    if(!repeatKey || !repeatAvailable) {check(false,"visible timer has a key");return;}
    ++epoch;spoken.clear();missionImage();
    // The installed replay separately verifies the three line-break-only pages.
    for(int i=0;i<3;++i) {
        memory[Text]={3,0};invoke(Open,0);invoke(Ready,Window);drain();
    }
    check(spoken.empty(),"blank ruins captions stay silent");
    memory[Text]={0x31,0};invoke(Open,0);invoke(Ready,Window);drain();
    check(spoken==std::vector<std::wstring>{L"A"},"blank captions cannot suppress the next line");
    const uintptr_t Save=Base+0x9f8510,Controller=Base+0xd924d8,Worker=0x31000000,Chunk=0x32000000;
    const uintptr_t Effect=Base+0x96e400,Flags=Base+0xd934a4;
    ++epoch;spoken.clear();missionImage();
    memory[Base+0x9c5570]={0};memory[Base+0x9f68a0]={0};
    memory[Controller].resize(0x40);put<uint32_t>(Controller,0x1c,Worker);
    memory[Worker].resize(0x30);put<uint32_t>(Worker,4,Chunk);put<uint32_t>(Worker,0,Chunk+0x80);
    memory[Chunk].resize(0x100);put<uint32_t>(Chunk,0xc,0x60);put<uint32_t>(Chunk,0x38,0x80);
    put<uint16_t>(Chunk,0x80,1);
    const auto script=[=](const char* name,unsigned length,uint16_t count) {
        put<uint32_t>(Chunk,0,length);put<uint16_t>(Chunk,0x34,count);put<uint16_t>(Controller,0xc,count);
        std::memcpy(memory[Chunk].data()+0x60,name,9);
    };
    script("mtgz1200",96297,107);
    memory[Effect].resize(8);put<int>(Effect,0,718);put<int>(Effect,4,-1);
    memory[Flags].resize(4);put<unsigned>(Flags,0,0x40);
    const auto tick=[] {x2gagazet::observe(true);drain();};
    tick();check(spoken.empty(),"unloaded banner ignored");
    put<int>(Effect,4,0);tick();tick();
    check(spoken==std::vector<std::wstring>{L"Mission time."},"mission introduction once");
    put<unsigned>(Flags,0,0x140);tick();put<unsigned>(Flags,0,0x20);tick();
    check(spoken.size()==1,"retiring banner and wrong scene do not speak");
    put<int>(Effect,0,0);
    memory[Save].resize(0x138);put<int>(Save,0x12c,360);put<unsigned>(Save,0x134,6);
    memory[Base+0xd9f315]={0};memory[Base+0x9eaf7d]={0};
    memory[Text]={3,9,0x30,3,0x0a,0x88,0x12,0xe2,0};
    memory[Window][1]=3;put<unsigned>(Base+Windows,12,Window);
    invoke(Open,3);invoke(Ready,Window);
    queueAccepted=false;tick();check(spoken.size()==1,"refused timer capture retries");
    queueAccepted=true;tick();tick();
    check(spoken.size()==2 && spoken.back()==L"Mission timer. 6 minutes remaining.","one opening replaces raw timer page");
    const auto seconds=[=](int value) {put<int>(Save,0x12c,value);};
    seconds(301);tick();check(spoken.size()==2 && repeatAvailable(),"idle timer silent with T available");
    repeatKey(false);seconds(300);drain();
    check(spoken.back()==L"Mission timer. 5 minutes 1 second remaining." && interrupts.back(),"T owns the sampled time");
    tick();tick();check(spoken.size()==4 && spoken.back()==L"Mission timer. 5 minutes remaining.","one minute threshold");
    seconds(239);tick();check(spoken.back()==L"Mission timer. 3 minutes 59 seconds remaining.","missed tick reports current time");
    seconds(122);tick();++epoch;tick(); // Map request, still on the outgoing script.
    const auto beforeLoad=spoken;
    memory[Window][0]=0;++epoch;tick();
    script("mtgz1400",11916,50);memory[Window][0]=1;tick();
    check(spoken==beforeLoad && spoken.back()==L"Mission timer. 2 minutes 2 seconds remaining.",
        "restored Passage timer cannot repeat the outgoing map request");
    repeatKey(false);drain();
    check(spoken.size()==beforeLoad.size()+1 && interrupts.back(),"T still repeats the same time");
    seconds(120);tick();check(spoken.back()==L"Mission timer. 2 minutes remaining.","next crossing survives room deduplication");
    seconds(60);tick();check(spoken.back()==L"Mission timer. 1 minute remaining.","singular minute");
    tones.clear();
    seconds(30);tick();check(spoken.back()==L"Mission timer. 30 seconds remaining.","half minute");
    seconds(10);tick();check(spoken.back()==L"Mission timer. 10 seconds remaining.","ten seconds");
    seconds(5);tick();check(spoken.back()==L"Mission timer. 5 seconds remaining.","five seconds");
    seconds(0);put<int>(Save,0x130,12);tick();repeatKey(false);drain();
    check(spoken.back()==L"Mission timer. Less than a second remaining.","zero seconds with frames is still running");
    const auto beforeExpiry=spoken.size();
    put<int>(Save,0x130,0);put<int>(Save,0x134,0);tick();tick();
    check(spoken.size()==beforeExpiry+1 && spoken.back()==L"Mission timer. Time's up.","final frame clears countdown mode");
    check(repeatAvailable(),"visible expired timer still owns T");
    repeatKey(false);drain();
    check(spoken.size()==beforeExpiry+2 && interrupts.back() && spoken.back()==L"Mission timer. Time's up.",
        "T repeats expiry while the clock page remains");
    memory[Window][0]=0;tick();memory[Window][0]=1;tick();
    check(!repeatAvailable() && spoken.size()==beforeExpiry+2,"an unarmed stopped clock is silent");
    put<int>(Save,0x134,6);tick();tick();++epoch;tick();tick();
    check(spoken.size()==beforeExpiry+2,"a restored expired clock does not repeat expiry");
    repeatKey(false);drain();
    check(spoken.size()==beforeExpiry+3 && spoken.back()==L"Mission timer. Time's up.","T still reads the restored expiry");
    memory[Window][0]=0;tick();memory[Window][0]=1;
    check(tones==std::vector<float>({660,880,1100,330}),"one tone per urgent mark, none for T or fractional zero");
    spoken.clear();
    script("mtgz1400",11916,50);seconds(91);tick();
    check(spoken==std::vector<std::wstring>{L"Mission timer. 1 minute 31 seconds remaining."},"interior resumes at the visible value");
    seconds(60);x2gagazet::observe(true);
    memory[Window][0]=0;tick();check(spoken.size()==1 && !repeatAvailable(),"closing retires pending timer and T");
    memory[Window][0]=1;memory[Text][7]=0xe3;tick();check(!repeatAvailable(),"wrong token");
    memory[Text][7]=0xe2;put<unsigned>(Save,0x134,5);tick();check(!repeatAvailable(),"count-up ignored");
    put<unsigned>(Save,0x134,6);seconds(361);tick();check(!repeatAvailable(),"invalid seconds");
    seconds(60);memory[Base+0x9f68a0]={1};tick();check(!repeatAvailable(),"battle owns T");
    memory[Base+0x9f68a0]={0};memory[Base+0x9c5570]={1};tick();check(!repeatAvailable(),"Last Mission ignored");
    memory[Base+0x9c5570]={0};script("mtgz1200",96296,107);tick();check(!repeatAvailable(),"wrong script extent");
    script("mtgz1500",9507,18);put<int>(Effect,0,718);put<unsigned>(Flags,0,0x20);
    x2gagazet::observe(false);check(!repeatAvailable() && pending.empty(),"inactive owner");
    x2gagazet::observe(true);++epoch;drain();check(spoken.size()==1,"retired mission result");
    tick();tick();check(spoken.size()==2 && spoken.back()==L"Mission complete.","confirmed summit banner once");
    ++epoch;spoken.clear();tones.clear();script("mtgz1200",96297,107);
    put<int>(Effect,0,0);iconBindings(false,false,5,51,"X");
    memory[Window][1]=4;put<unsigned>(Base+Windows,16,Window);
    memory[Text]={9,0x30,3,0x0b,0x36,0x3a,0x59,0x84,0x7c,0x7f,0};
    for(char c:std::string("Jump")) memory[Charset][c=='J'?0x29:c-'a'+0x40]=static_cast<uint8_t>(c);
    memory[Charset][10]=' ';
    invoke(Open,4);invoke(Ready,Window);invoke(Ready,Window);drain();
    check(spoken==std::vector<std::wstring>{L"X Jump"} && tones==std::vector<float>{1320},
        "the revealed action prompt keeps its binding and gives one jump cue");
    invoke(Open,4);invoke(Ready,Window);invoke(Open,4);drain();
    check(tones.size()==1,"retired jump page is silent");
    script("mtgz1400",11916,50);invoke(Ready,Window);drain();
    check(tones.size()==1,"unrelated slot four cannot cue a jump");
}
