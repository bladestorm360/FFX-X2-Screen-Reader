static LogCapture slidePacket;
static unsigned slidePackets=0;
static void captureSlidePacket(const LogCapture& packet) noexcept {
    if(std::strstr(packet.format.data(),"event=slide ")) {slidePacket=packet;++slidePackets;}
}
static void checkSlidePacket(const char* expected) {
    char line[512]{};
    if(slidePacket.formatter) slidePacket.formatter(slidePacket,line,sizeof(line));
    check(std::strstr(line,expected)!=nullptr,expected);
}
struct FixtureEdge {
    using Vertex=std::array<int16_t,3>;
    Vertex a{-50,12,100},b{-50,12,200};
    bool readable=true;
    FixtureEdge(int edge):readable(edge!=0) {
        if(edge==2) b[0]=100;
        if(edge==-1) std::swap(a,b);
    }
    FixtureEdge(Vertex from,Vertex to):a(from),b(to) {}
};
#include "djose_slide_replays.inc"
// Synthetic field with the controlled actor in slot one. Drive the actual
// nested callbacks and overwrite the shared vertices before movement returns.
void nativeSlideFixture() {
    constexpr unsigned mover=0x43d3b0,slide=0x43e180,other=0x2240000,actor=other+0x880,controller=0x2250000;
    constexpr unsigned Left=0x8000,Up=0x1000;
    check(listeners[slide].size()==1 && listeners[slide][0].enter && !listeners[slide][0].leave,
        "installed slide has one enter-only listener");
    set<uintptr_t>(0x1fc44e4,address(other));set<unsigned>(0x1fc44e0,2);
    set<uintptr_t>(0xf00740,address(actor));set<uint16_t>(actor+2,1);
    set<uintptr_t>(0xf26ae8,address(controller));set<uint8_t>(controller,2);
    set<float>(0xf01a50,32);
    logCaptureHandler.store(captureSlidePacket);
    const auto hold=[](uint16_t bits) {
        set<uint16_t>(0xf27080,bits);event(0x471d10,0);
    };
    const auto hit=[&](unsigned who,FixtureEdge edge,unsigned parent=0x43d3b0) {
        write<uintptr_t>(testBase+0xf01aec,edge.readable?reinterpret_cast<uintptr_t>(edge.a.data()):0);
        write<uintptr_t>(testBase+0xf01af0,reinterpret_cast<uintptr_t>(edge.b.data()));
        Event e;e.rva=slide;e.parentRva=parent;e.epoch=generation();e.args[0]=address(who)+0x3c;
        listeners[slide][0].enter(e);
        edge.a[0]=edge.b[0]=0;
    };
    const auto step=[&](std::initializer_list<FixtureEdge> edges,float rx,float rz,float dx,float dz,unsigned before,unsigned flags) {
        set<float>(actor+0x4c,rx);set<float>(actor+0x54,rz);
        set<unsigned>(actor+0x194,before);
        const auto prior=slidePackets;
        event(mover,0,[&] {
            hit(other,2);hit(actor,2,0);
            for(const auto& edge:edges) hit(actor,edge);
            hit(other,2);
            check(slidePackets==prior,"slide entry never submits a log record");
            set<unsigned>(actor+0x194,flags);
            set<float>(actor+0xc,read<float>(address(actor+0xc))+dx);
            set<float>(actor+0x14,read<float>(address(actor+0x14))+dz);
        });
    };
    const auto move=[&](std::initializer_list<FixtureEdge> edges,float dx=0,float dz=0,unsigned flags=0x200) {
        step(edges,-1.9f,dz,dx,dz,0x200,flags);
    };
    const auto cues=[](size_t expected,const char* message) {
        check(said.size()==expected && (!expected || (said.back().first==L"Movement blocked" && !said.back().second)),message);
    };
    move({1});
    cues(0,"an actor update without a manual hold cannot cue");
    hold(Left);
    move({},-1.9f);
    checkSlidePacket("hits=0");
    for(int i=0;i<34;++i) move({});
    cues(0,"free moves, unexplained stillness and foreign slides cannot trigger the fallback");
    move({1},0,.75f);
    cues(1,"one refused edge speaks immediately despite accepted travel");
    checkSlidePacket("hits=1");
    checkSlidePacket("delta=0.000,0.750 edge=-50,12,100/-50,12,200 s=32.000000");
    move({-1},0,.75f);move({});move({1,1,1});
    checkSlidePacket("hits=3");
    cues(1,"reversed endpoints, a gap and slide retries keep the same contact");
    hold(0);move({1});hold(Left);move({},-.047f);
    cues(1,"release coasting and a free press ramp stay silent");
    move({1},.188f);move({1});
    cues(2,"stationary re-press speaks once at the first hit despite correction travel");
    hold(0);hold(Left);move({1});
    cues(3,"a release between movement updates re-arms the same wall");
    hold(Up|Left);
    for(int i=0;i<4;++i) move({1},0,1);
    hold(Up);move({1},0,1);
    cues(4,"a quick diagonal roll along one wall speaks once even after real slide travel");
    for(int i=0;i<25;++i) {hold(Up|Left);move({1},-1,1);}
    cues(5,"a held diagonal speaks once along one edge");
    hold(Left);move({1});hold(Left);move({1});
    cues(6,"a turn after a deliberate diagonal speaks again");
    move({1,2});move({2});
    cues(7,"a different vertex pair speaks once without a turn");
    hold(0);hold(Left);move({1,2,1,2});move({2,1,2,1});
    checkSlidePacket("hits=4 corner=1");
    cues(8,"four refusals in a corner speak once even when retry order changes");
    hold(0);hold(Left);move({},0,0,0x220);move({},0,0,0x220);
    checkSlidePacket("hits=0");
    checkSlidePacket("flagsBefore=0x200 flagsAfter=0x220");
    cues(9,"an NPC push set during the move retains displacement feedback");
    hold(0);hold(Left);
    for(int i=0;i<10;++i) move({},i%2?.045f:-.045f,0,0x220);
    cues(10,"an NPC hold with collision jitter retains the pinned fallback");
    hold(0);hold(Left);move({1},.5f,0,0x220);
    cues(11,"a player slide takes priority over a simultaneous actor push");
    hold(0);hold(Left);
    set<uint8_t>(controller,0);move({2});set<uint8_t>(controller,2);
    scene=4;move({2});scene=0;
    fixturePushing=true;move({2});fixturePushing=false;
    fixtureWalking=true;move({2},0,1);toggleAutoWalkOff();
    cues(11,"no manual edge cue during control loss, menus, pedestal assistance or Auto walk");
    move({0});move({1});move({1});
    cues(12,"unreadable vertices preserve the hit and recovery does not repeat it");
    move({2});
    cues(13,"the first readable pair becomes the contact after an unreadable hit");
    for(int i=0;i<12;++i) {
        hold(0);hold(Left);
        move({1,2,1,2,2,1,2,1},0,0,0x220);
        checkSlidePacket("hits=8");
        cues(14+i,"a rapid re-press with two full passes cues once in the same update");
        move({2,1,2,1,1,2,1,2},0,0,0x220);
        cues(14+i,"reordered full passes keep the corner latched");
    }
    replayDjoseSlides(hold,step,cues);
    logCaptureHandler.store(nullptr);
    std::puts("PASS: native player slide, free motion, corner, re-press, diagonal, edge change, NPC fallback and field gates.");
}
