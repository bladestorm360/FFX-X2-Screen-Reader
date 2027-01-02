// Synthetic native pages, ATEL descriptors and sprite states. No game files.
namespace storyFixture {
constexpr uintptr_t Worker=0x31000000,Chunk=0x32000000;
constexpr uintptr_t Globals=0x33000000,Root=0x34000000,Layers=0x35000000;
unsigned table,shared;
void start(unsigned room,const char* name,unsigned length,uint16_t count,unsigned pool,unsigned data) {
    ++epoch;missionImage();spoken.clear();tones.clear();
    memory[Base+0x9c5570]={0};memory[Base+0x9f68a0]={0};
    const auto Save=Base+0x9f8510,Controller=Base+0xd924d8;
    memory[Save].resize(0x138);put<uint16_t>(Save,0,static_cast<uint16_t>(room));
    memory[Controller].resize(0x40);put<unsigned>(Controller,0x1c,Worker);
    memory[Globals].resize(0xb00);put<unsigned>(Controller,0x2c,Globals);
    memory[Worker].resize(0x30);put<unsigned>(Worker,4,Chunk);
    const unsigned head=0x38+count*4;
    put<unsigned>(Worker,0,Chunk+head);
    table=pool;shared=data;
    memory[Chunk].resize(data+0x100);
    put<unsigned>(Chunk,0,length);put<unsigned>(Chunk,0xc,pool-12);
    put<unsigned>(Chunk,0x20,data);put<uint16_t>(Chunk,0x34,count);
    put<unsigned>(Chunk,0x38,head);put<uint16_t>(Chunk,head,1);put<unsigned>(Chunk,head+0x14,pool);
    std::memcpy(memory[Chunk].data()+pool-12,name,9);
    memory[Base+0x135427c].resize(4);put<unsigned>(Base+0x135427c,0,Root);
    memory[Root].resize(48);put<unsigned>(Root,0,Root+8);put<unsigned>(Root,16,Root+24);
    put<unsigned>(Root,28,52);put<unsigned>(Root,32,Layers);
    memory[Layers].assign(52*0xc0,1);
    memory[Charset].assign(208,'x');memory[Charset].push_back(0);
    for(unsigned i=0;i<10;++i) memory[Charset][i]=static_cast<uint8_t>('0'+i);
    memory[Charset][10]=' ';memory[Charset][20]='*';
}
void descriptor(unsigned id,unsigned spec,unsigned count=1) {
    put<unsigned>(Chunk,table+8*id,spec);put<unsigned>(Chunk,table+8*id+4,count);
}
void slot(unsigned id,unsigned length,uintptr_t window=Window,uintptr_t source=Text) {
    memory[window].resize(0x5a0);memory[window][0]=1;memory[window][1]=static_cast<uint8_t>(id);
    put<unsigned>(Base+Windows,4*id,window);put<unsigned>(window,0xf4,source);
    memory[source].assign(length+1,0x31);memory[source][length]=0;
}
void show(unsigned id,unsigned variant=0) {
    put<unsigned>(Layers,0xc0*id,0);put<uint16_t>(Layers,0xc0*id+0x96,static_cast<uint16_t>(variant));
}
void hide(unsigned id) {put<unsigned>(Layers,0xc0*id,1);}
void tick() {ffx::x2gagazet::observe(true);drain();}
bool line(const wchar_t* value) {return !spoken.empty() && spoken.back()==value;}
void fieldPages() {
    start(121,"bsil0200",142559,31,0x7b4,0x3daa8);
    slot(1,26);
    memory[Text][0]=9;memory[Text][1]=0x30;memory[Text][2]=3;
    memory[Text][20]=0x4a;memory[Text][21]=0x3a;
    memory[Text][22]=0x44;memory[Text][23]=0x30;memory[Text][24]=0x30;memory[Text][25]=0x44;
    invoke(Open,1);invoke(Ready,Window);drain();
    check(line(L"Collected ciphers. Missing, 0, 0, missing."),"missing places and repeated zero clues survive punctuation settings");
    slot(3,34);put<uint16_t>(Text,32,0x5310);numberImage(77,1);
    invoke(Open,3);invoke(Number,3);drain();
    check(line(L"0 0 7 7. Digit 2 of 4. 0."),"Besaid entry reads leading zeros and focused place");
    if(!headers.empty() && live(headers.back())) speechq::acknowledgeDelivery(headers.back());
    memory[Window][0x148]=2;invoke(Number,3);drain();
    check(line(L"Digit 3 of 4. 7."),"cursor movement identifies the place without repeating the code");
    put<unsigned>(Window,0x150,7007);invoke(Number,3);drain();
    check(line(L"7 0 0 7. Digit 3 of 4. 0."),"edit announces all places");
    slot(0,18);memory[Text][0]=9;memory[Text][1]=0x30;memory[Text][2]=3;memory[Text][17]=0x3b;
    invoke(Open,0);invoke(Ready,Window);drain();
    check(tones==std::vector<float>{1320},"first door approval cue");
    slot(0,19);memory[Text][0]=9;memory[Text][1]=0x30;memory[Text][2]=3;memory[Text][18]=0x48;
    invoke(Open,0);invoke(Ready,Window);drain();
    check(tones==std::vector<float>({1320,330}),"rejected code gives the lower cue");
    start(178,"dome0600",20675,22,0x57c,0x6438);
    slot(1,0);memory[Text]={0x10,0x30,0x30,0x10,0x32,0x32,0x10,0x33,0x33,0x10,0x34,0x34,0x10,0x31,0x31,0};
    memory[Window][0x146]=1;put<uint16_t>(Window,0x144,1);invoke(Open,1);invoke(Ready,Window);
    for(int i:{0,2,3,4,1}) {memory[Window][0x148]=static_cast<uint8_t>(i);invoke(Choice,1);drain();}
    check(spoken==std::vector<std::wstring>({L"0",L"2",L"3",L"4",L"1"}),"Zanarkand follows native row ids, including the last reply");
    start(205,"stbv0400",49963,106,0x1800,0xf68c);iconBindings(false,false,7,51,"Y");
    for(unsigned size:{18,16}) {
        slot(1,size);memory[Text][0]=9;memory[Text][1]=0x30;memory[Text][2]=3;
        put<uint16_t>(Text,3,0x370b);
        invoke(Open,1);invoke(Ready,Window);invoke(Ready,Window);drain();
    }
    check(spoken.size()==2 && spoken.back().find(L"Y")!=std::wstring::npos &&
           tones==std::vector<float>({880,1320}),"Bevelle signal and stop retain their bound action and cue once");
    check(!repeatAvailable(),"the Bevelle stop cue leaves T available to other readers");
    start(245,"wegn0000",220184,325,0x4888,0x3d3f8);
    slot(2,0);memory[Text]={9,0x30,3,0x91,0x3a,0x5c,0x78,0xec,0x3a,0x91,0};
    memory[Charset][0x2c]='M';memory[Charset][0x48]='i';
    memory[Charset].erase(memory[Charset].begin()+0xbc);
    memory[Charset].insert(memory[Charset].begin()+0xbc,{0xe2,0x98,0x85});
    invoke(Open,2);invoke(Ready,Window);drain();
    check(line(L"x high Mi x"),"the star in a revealed fragment has an audible name");
}
void progress() {
    start(193,"hiku3000",80679,68,0xf70,0x16ca4);
    descriptor(22,0x5c000000);descriptor(32,0x5c000028);descriptor(33,0x5c00002c);
    tick();put<unsigned>(Chunk,shared,1);tick();tick();
    check(spoken.size()==1 && line(L"Musicians aboard. 1 of 3.") && !repeatAvailable(),"only an observed musician crossing");
    put<unsigned>(Chunk,shared+0x28,1);show(24);show(26);tick();tones.clear();
    put<unsigned>(Chunk,shared+0x2c,2);tick();
    check(tones.empty(),"hidden rehearsal symbol stays quiet");
    show(23,0);tick();tick();hide(23);tick();
    put<unsigned>(Chunk,shared+0x2c,1);show(23,1);tick();
    check(tones==std::vector<float>({1320,880}),"strong and regular rehearsal beats once each");
    start(224,"guad0800",104964,87,0x1438,0x1dad8);descriptor(13,0x0100008f,6);
    memory[Globals][0x90]=8;tick();check(spoken.empty(),"no invented progress at room load");
    memory[Globals][0x90]=24;tick();tick();
    check(line(L"Override 2 active. 2 of 3."),"new Chateau override");
    memory[Globals][0x90]=0x78;tick();check(line(L"Override 3 active. 3 of 3."),"third override distinct from opening door");
    memory[Globals][0x90]=0xf8;tick();check(line(L"Security door open."),"observed manual door change");
    start(53,"djyt0600",27448,60,0xdb0,0x88bc);descriptor(2,0x010000e9);
    tick();memory[Globals][0xe9]=4;tick();tick();
    check(spoken.size()==1 && line(L"Current stopped.") && !repeatAvailable(),"Djose confirms the observed effect only");
}
void gate() {
    using namespace ffx;
    start(183,"ptkl2100",192010,126,0x1cc0,0x372b0);
    for(unsigned i=44;i<=47;++i) descriptor(i,0x0c000002+i-44);
    slot(3,36);put<uint16_t>(Text,5,0x350b);put<uint16_t>(Text,21,0x330b);
    tick();check(repeatAvailable() && line(L"Gate closed."),"actual run HUD");
    memory[Chunk][shared+2]=1;tick();check(line(L"Guard watching."),"open gate alone never says run");
    tones.clear();memory[Chunk][shared+3]=1;queueAccepted=false;tick();queueAccepted=true;tick();tick();
    check(line(L"Run now.") && tones==std::vector<float>{1320},"both live conditions, retry once, no idle repeat");
    if(repeatAvailable()) repeatKey(false);
    drain();check(tones.size()==1 && line(L"Run now."),"T reports the current gate without cue");
    memory[Chunk][shared+2]=0;tick();
    memory[Chunk][shared+2]=1;x2gagazet::observe(true);
    memory[Chunk][shared+3]=0;tick();check(line(L"Guard watching.") && tones.back()==330,"stale run suppressed");
    tones.clear();memory[Chunk][shared+3]=1;x2gagazet::observe(true);
    for(auto& p:pending) p.header.queuedAt-=101;
    drain();check(!line(L"Run now.") && tones.empty(),"late run instruction retired with tone");
    memory[Chunk][shared+5]=2;memory[Window][0]=0;tick();tick();
    check(line(L"Run missed.") && !repeatAvailable(),"observed real failure, no HUD after exit");
    slot(3,59);put<uint16_t>(Text,5,0x350b);put<uint16_t>(Text,22,0x330b);put<uint16_t>(Text,40,0x360b);
    memory[Chunk][shared+4]=1;tick();check(repeatAvailable() && line(L"Run now."),"practice retry uses its own legend");
    memory[Chunk][shared+2]=2;tick();check(!repeatAvailable(),"invalid gate flags");
    memory[Chunk][shared+2]=1;descriptor(45,0x0c000004);tick();check(!repeatAvailable(),"unrelated descriptors");
}
void checkpoint() {
    constexpr uintptr_t actors=0x5620000;
    constexpr unsigned stride=0x910;
    room(71);
    put(at(Ffx2Only::FieldActors),static_cast<uint32_t>(actors));
    put(at(Ffx2Only::FieldActorCount),7u);
    put(at(Ffx2Only::ControlledActor),0u);
    const auto actor=[&](unsigned i,uint16_t model,uint8_t active,float x,float z) {
        const auto record=actors+i*stride;
        region(record,std::vector<uint8_t>(24));
        poke(record,model);poke(record+2,active);poke(record+12,x);poke(record+20,z);
    };
    actor(0,1,1,100,100);
    actor(1,8277,1,100,165);actor(2,8278,1,100,166);actor(3,8279,1,100,170);
    actor(4,8277,0,100,140);actor(5,8290,1,100,140);actor(6,8277,1,100,NAN);
    page(pageBytes({"The password is...",{3},{0x10,0x30},"Craven Monkey",{3},{0x10,0x31},"One",
        {3},{0x10,0x32},"Two",{3},{0x10,0x33},"Carved Monkey"}));
    focus(0);
    clear();invoke(Ffx2Only::FieldTextOpen,0);invoke(Ffx2Only::FieldTextPage,Window);
    poke(actors+stride+20,180.f);
    drain();
    check(spoken==Lines{L"2 guards. The password is...",L"Craven Monkey"},
        "Kilika uses owned positions, party lead fallback, active guard models and inclusive 66-unit reach");
    focus(3);
    check(choice()==Lines{L"Carved Monkey"},"Kilika does not repeat the count on a choice move");
    room(70);
    check(open()==Lines{L"1 guard. The password is...",L"Carved Monkey"},"the other checkpoint says singular guard");
    put(at(Ffx2Only::ControlledActor),static_cast<uint32_t>(actors+stride));
    check(open()==Lines{L"2 guards. The password is...",L"Carved Monkey"},
        "a valid controlled actor is the origin and is excluded from its own count");
    put(at(Ffx2Only::FieldActorCount),513u);
    check(open()==Lines{L"The password is...",L"Carved Monkey"},"invalid actor count leaves the choice readable");
    put(at(Ffx2Only::FieldActorCount),7u);
    room(69);
    check(open()==Lines{L"The password is...",L"Carved Monkey"},"non-checkpoint rooms keep ordinary choice speech");
    room(70);unfocus();
    page(pageBytes({"Move along."}));
    check(open()==Lines{L"Move along."},"checkpoint dialogue without four choices stays unchanged");
}
void network() {
    using namespace ffx;
    start(285,"tusinsel",27450,14,0x380,0x73c0);
    descriptor(19,0x5c000018);descriptor(20,0x5c00001c);
    slot(1,57);memory[Text][0]=9;memory[Text][1]=0x30;memory[Text][2]=3;
    const auto focus=[](unsigned row) {
        show(10,row);show(26);put<unsigned>(Layers,26*0xc0+0x10,114+17*row);
        put<unsigned>(Chunk,shared+0x18,row);put<unsigned>(Chunk,shared+0x1c,114+17*row);
    };
    focus(0);tick();tick();check(spoken.size()==1 && line(L"Besaid Island. 1 of 15."),"first network row");
    focus(1);x2gagazet::observe(true);focus(4);tick();
    check(spoken.size()==2 && line(L"Mushroom Rock Road. 5 of 15."),"rapid reversal keeps latest location");
    focus(11);tick();check(line(L"Bevelle. 12 of 15."),"network has its own order");
    focus(14);tick();check(line(L"Zanarkand Ruins. 15 of 15."),"final row");
    focus(15);tick();check(!repeatAvailable(),"network row outside list");
    focus(1);hide(26);tick();check(!repeatAvailable(),"hidden cursor");
    focus(1);show(10,2);tick();check(!repeatAvailable(),"stale picture");
    focus(1);memory[Window][0]=0;tick();check(!repeatAvailable(),"analysis retires destination");
}
void keyboard(unsigned count) {
    using namespace ffx;
    start(245,"wegn0000",220184,325,0x4888,0x3d3f8);
    descriptor(28,0x5c000054);descriptor(62,0x0c0000a1);
    const unsigned first=count==3?3:count==4?6:10;
    slot(0,count==3?33:32);
    memory[Text][0]=9;memory[Text][1]=0x30;memory[Text][2]=3;memory[Text][8]=count==3?0x83:0x75;
    memory[Text][9]=count==3?0x77:count==4?0x7e:0x78;
    constexpr uintptr_t Legend=0x36000000;
    slot(1,47,0x37000000,Legend);
    put<uint16_t>(Legend,3,0x480b);put<uint16_t>(Legend,5,0x420b);
    put<uint16_t>(Legend,23,0x350b);put<uint16_t>(Legend,39,0x360b);
    show(0);show(1);show(first);show(25);
    const auto note=[](unsigned value) {
        hide(25+memory[Chunk][shared+0x54]);put<unsigned>(Chunk,shared+0x54,value);show(25+value);
    };
    tick();check(repeatAvailable() && line(L"Note 1. Do."),"keyboard initial pitch");
    note(1);x2gagazet::observe(true);note(9);tick();
    check(spoken.size()==2 && line(L"High Mi."),"current high note only");
    memory[Chunk][shared+0xa1]=1;tick();tick();
    check(line(L"Played high Mi.") && tones.size()==1,"confirmed note once");
    show(first+1);tick();memory[Chunk][shared+0xa1]=0;tick();
    check(line(L"Note 2. High Mi."),"same pitch on next place is new focus");
    hide(first+1);tick();check(line(L"Note 1. High Mi."),"back restores previous place");
    if(repeatAvailable()) repeatKey(false);
    drain();check(line((L"Note 1 of "+std::to_wstring(count)+L". High Mi.").c_str()),"T owns shown keyboard count");
    note(4);x2gagazet::observe(true);memory[Legend][24]=0x36;tick();
    check(!repeatAvailable() && !line(L"So."),"retired focus and bad legend");
    memory[Legend][24]=0x35;note(7);hide(32);tick();check(!repeatAvailable(),"hidden selected note");
    show(32);memory[Base+0x9f68a0]={1};tick();check(!repeatAvailable(),"battle retains status key");
    memory[Base+0x9f68a0]={0};memory[Base+0x9c5570]={1};tick();check(!repeatAvailable(),"Last Mission excluded");
    memory[Base+0x9c5570]={0};put<unsigned>(Chunk,0,220185);tick();check(!repeatAvailable(),"wrong script length");
    put<unsigned>(Chunk,0,220184);
    const unsigned firstFlag=first+60;
    for(unsigned i=0;i<count;++i) {
        show(first+i);
        descriptor(firstFlag+i,0x0c0000a2+firstFlag-63+i);
        memory[Chunk][shared+0xa2+firstFlag-63+i]=static_cast<uint8_t>(count==4 && !i?0:1);
    }
    tick();spoken.clear();tones.clear();
    memory[Chunk][shared+0xa1]=1;tick();
    hide(32);show(25);tick();tick();
    check(spoken.size()==1 && line(L"Played high Do."),"playback animation does not replace the final input");
    memory[Chunk][shared+0xa1]=0;memory[Window][0]=memory[0x37000000][0]=0;
    queueAccepted=false;tick();queueAccepted=true;x2gagazet::observe(true);tick();tick();
    check(spoken.size()==2 && line(count==4?L"Melody incorrect.":L"Melody accepted.") && !repeatAvailable(),
        "only the aggregate outcome after the final confirmation, playback and closure survives a refused capture");
}
void latency() {
    using namespace ffx;
    using Clock=std::chrono::steady_clock;
    const auto ms=[](auto span){return std::chrono::duration<double,std::milli>(span).count();};
    start(285,"tusinsel",27450,14,0x380,0x73c0);
    descriptor(19,0x5c000018);descriptor(20,0x5c00001c);
    slot(1,57);memory[Text][0]=9;memory[Text][1]=0x30;memory[Text][2]=3;
    const auto focus=[](unsigned row) {
        show(10,row);show(26);put<unsigned>(Layers,26*0xc0+0x10,114+17*row);
        put<unsigned>(Chunk,shared+0x18,row);put<unsigned>(Chunk,shared+0x1c,114+17*row);
        x2gagazet::observe(true);
    };
    const auto startTime=Clock::now();
    focus(0);const auto captured=Clock::now();drain();const auto cold=Clock::now();
    focus(1);drain();const auto warm=Clock::now();
    for(unsigned i=0;i<100;++i) focus(i%15);
    const auto queued=Clock::now();drain();const auto done=Clock::now();
    check(spoken.size()==3 && line(L"Macalania Woods. 10 of 15."),"100 rapid network moves retain only the final location");
    std::printf("CommSphere ms: cold capture %.3f, through prepared speech %.3f, warm %.3f, 100 moves capture %.3f, through speech %.3f, final queue and preparation %.3f\n",
        ms(captured-startTime),ms(cold-startTime),ms(warm-cold),ms(queued-warm),ms(done-warm),ms(done-queued));
}
}
void missionStoryChecks() {
    using namespace storyFixture;
    fieldPages();progress();gate();network();
    for(unsigned n=3;n<=5;++n) keyboard(n);
    latency();
}
