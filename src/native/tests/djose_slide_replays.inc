// Replay the recorded X/Z requests, deltas and edge transitions.
// Runs of similar frames repeat a representative sample. A two-hit record
// logs one pair, so exercise it with the preceding pair as the other retry.
template<class Hold,class Step,class Cues>
void replayDjoseSlides(Hold hold,Step step,Cues cues) {
    constexpr unsigned Left=0x8000,Down=0x4000,Right=0x2000,Up=0x1000;
    unsigned flags=0x4a7f1e00;
    const auto run=[&](int count,unsigned bits,std::initializer_list<FixtureEdge> edges,float rx,float rz,float dx,float dz) {
        for(int i=0;i<count;++i) {
            hold(static_cast<uint16_t>(bits));step(edges,rx,rz,dx,dz,flags,flags);
        }
    };
    const auto reset=[&] {hold(0);said.clear();};
    const FixtureEdge road{{-298,-3270,9808},{-443,-3270,10189}},next{{-443,-3270,10189},{-1062,-3270,11810}};
    reset();
    run(1,Left|Up,{},0,0,0,0);
    run(1,Left|Up,{road},-.618f,.265f,-.166f,.437f);
    cues(1,"Pilgrimage Road first ramp refusal cues immediately");
    run(1,Left|Up,{road},-.927f,.397f,-.235f,.661f);
    run(1,Left|Up,{next},-1.236f,.530f,-.320f,.880f);
    cues(1,"the ramp hits 68 ms apart are one diagonal contact across a shared vertex");

    const FixtureEdge a{{-6759,-2116,-25711},{-7146,-2117,-24606}},b{{-6507,-2116,-26097},a.a},
        c{{-6010,-2116,-26736},b.a},d{{-5348,-2116,-27177},c.a},
        e{{-4354,-2116,-27729},d.a},f{{-3362,-2116,-28410},e.a};
    reset();
    run(17,Left|Down,{a},-1.324f,-1.366f,.294f,-.800f);
    run(13,Left|Down,{b},-1.324f,-1.366f,.241f,-.345f);
    run(26,Left|Down,{c},-1.324f,-1.366f,.163f,-.210f);
    cues(1,"slide continues through three adjacent Temple edges");
    run(1,Left,{c},-1.412f,-1.275f,.086f,-.111f);
    run(1,0,{c},-1.412f,-1.275f,.086f,-.111f);
    cues(1,"key releases 7 ms apart straddle one input sample without a turn");
    reset();
    run(4,Left|Down,{c},-.242f,-.628f,.213f,-.274f);
    run(1,Left|Down,{c,d},-.685f,-1.775f,.781f,-.505f);
    checkSlidePacket("hits=2 corner=0");
    cues(1,"the two hits 133 ms apart are one moving contact, not a four-refusal corner");
    run(24,Left|Down,{d},-.685f,-1.775f,.352f,-.219f);
    run(54,Left|Down,{e},-.685f,-1.775f,.236f,-.117f);
    run(7,Left|Down,{f},-.685f,-1.775f,.363f,-.249f);
    cues(1,"the remainder of the three-second corner attempt stays silent");
    run(1,Left,{f},-.7f,-1.7f,0,0);
    cues(1,"one digital lift sample cannot confirm a turn");
    run(1,Left,{f},-.9f,-1.6f,0,0);
    cues(2,"a held cardinal after a long diagonal confirms on the next input sample");

    flags|=0x20;
    reset();
    run(1,Right|Up,{},.522f,1.829f,-.027f,.008f);
    run(15,Right|Up,{},.541f,1.824f,-.011f,.003f);
    cues(1,"Clasko's push can cue even when the bit was already set on entry");
    hold(0);
    run(26,Down,{},.311f,-1.877f,.311f,-1.877f);
    hold(0);
    run(15,Left,{},-1.9f,0,-1.9f,0);
    cues(1,"a retained actor push bit during two free starts stays silent");
    run(1,Left,{a},-1.9f,0,.5f,.7f);
    cues(2,"a real wall still cues after free motion with the bit retained");
    run(1,Left,{},-1.9f,0,-1.9f,0);
    run(1,Left,{a},-1.9f,0,.5f,.7f);
    cues(2,"a stale push bit on a free bounce does not renew the slide");

    const FixtureEdge r1{{-14456,-2326,-19458},{-13889,-2326,-19067}},
        r2{r1.b,{-12425,-2326,-18941}},r3{r2.b,{-10823,-2326,-18827}},
        l1{{-14671,-2326,-21186},{-14721,-2326,-20127}},
        l2{{-14141,-2326,-22208},l1.a},l3{{-12255,-2326,-23038},l2.a};
    reset();
    run(4,Right,{r1},.374f,.294f,.398f,.259f);
    run(13,Right,{r2},1.121f,.882f,1.188f,.102f);
    run(4,Right,{r3},1.495f,1.176f,1.571f,.112f);
    cues(1,"the 0.7 second Right run crosses two seams without renewing the wall");
    run(1,Left,{r3},1.121f,.882f,1.178f,.084f);
    run(1,Left,{r3},.748f,.588f,.785f,.056f);
    cues(1,"Right coasting hits do not speak for the new Left hold");
    run(1,Left,{},.374f,.294f,.374f,.294f);
    run(1,Left,{},0,0,0,0);
    run(25,Left,{},-1.597f,-1.034f,-1.597f,-1.034f);
    run(5,Left,{l1},-1.597f,-1.034f,.045f,-.956f);
    cues(2,"Left speaks on its own first contact after 27 free updates");
    const auto slideA=[&](int n) {run(n,Left,{l2},-1.597f,-1.034f,.084f,-.162f);};
    slideA(80);
    for(int gap:{5,4}) {
        run(1,Left,{l3},-1.597f,-1.034f,-.957f,.421f);
        slideA(gap);
    }
    run(1,Left,{l2,l3},-1.597f,-1.034f,.130f,-.057f);
    cues(2,"the five changes in 366 ms do not renew the contact");
    for(int gap:{5,4,5,4,5,4,5,4,4,5,4,5,4,5,4,5}) {
        run(1,Left,{l2,l3},-1.597f,-1.034f,.130f,-.057f);
        slideA(gap);
    }
    cues(2,"the 366 ms flip-flop and remaining ledge retries stay silent");
    run(1,Left,{r3},-1.597f,-1.034f,.5f,0);
    cues(3,"a disconnected wall with unchanged input still cues");
    // Synthetic controls. Opposite endpoint order, full-range signed
    // vertices, a 45-degree seam and a square turn at a shared endpoint.
    const FixtureEdge wide{{-32768,0,0},{16000,0,0}},bend{{30000,0,14000},wide.b},
        corner{bend.a,{29000,0,15000}};
    reset();
    run(1,Left,{wide},-1,0,0,0);
    run(1,Left,{bend},-1,0,0,0);
    cues(1,"the exact octant boundary folds with reversed endpoints");
    run(1,Left,{corner},-1,0,0,0);
    cues(2,"a perpendicular wall at a shared vertex cues immediately");
    run(1,Left,{corner,bend,corner,bend},-1,0,0,0);
    checkSlidePacket("hits=4 corner=1");
    cues(2,"four retries against the two already encountered faces cannot renew their contact");
    std::puts("PASS: Djose ramps, diagonal release, moving seams, retained NPC bit and courtyard reversals.");
}
