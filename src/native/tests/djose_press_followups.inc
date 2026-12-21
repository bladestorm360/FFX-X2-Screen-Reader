// Djose displacement replays. Each press sample logged
// its requests, its largest accepted update and its net travel. Poses
// between those values are modeled and say so.
template<class Held,class Move>
void djosePressReplays(const Held& held,const Move& move) {
    constexpr unsigned Left=0x8000,Down=0x4000,Right=0x2000,Up=0x1000;
    constexpr float Run=1.902f,Jitter=.045f;
    struct Axis {float x,z;};
    // Logged request directions.
    constexpr Axis Wall{-.998f,-.063f},Ledge{-1,-.001f},Again{-.786f,-.618f},Late{-.731f,-.683f};
    constexpr Axis Away{.731f,.683f},Back{-.817f,-.576f},North{-.679f,.734f},Corner{-.930f,-.370f};
    float px=60,pz=0;
    // One input frame and its movement update. The actor ends dx,dz further on.
    const auto frame=[&](unsigned bits,float dx,float dz,float rx,float rz) {
        held(bits);px+=dx;pz+=dz;move(px,pz,rx,rz);
    };
    // The logged ramp: no request on update one, a quarter run on update
    // two, three eighths on update three. Later updates are modeled.
    const auto ramp=[](int n) {return n<2?0.f:n<8?.2378f*n:1.902f;};
    const auto press=[&](unsigned bits,Axis a,int n,float accepted) {
        frame(bits,a.x*accepted,a.z*accepted,a.x*ramp(n),a.z*ramp(n));
    };
    // A pinned actor. Every update is accepted above the refusal limit, as
    // in the three to six silent seconds of each stationary re-press.
    const auto pin=[&](unsigned bits,Axis a,int first,int last,float jitter=.045f) {
        for(int n=first;n<=last;++n) {
            const float side=n%2?-jitter:jitter;
            frame(bits,a.z*side,-a.x*side,a.x*ramp(n),a.z*ramp(n));
        }
    };
    // Keys up. The actor first drifts off the wall by the logged rest distance.
    const auto release=[&](int frames,Axis a={},float rest=0) {
        for(int i=0;i<frames;++i) frame(0,i?0:-a.x*rest,i?0:-a.z*rest,0,0);
    };
    const auto oneCue=[](size_t start) {
        return said.size()==start+1 && said.back().first==L"Movement blocked" && !said.back().second;
    };
    // A logged first hold: two refused updates, then jitter and one bounce.
    const auto hold=[&](Axis a,float first,float dx,float dz,float bounce,int frames) {
        frame(Left,a.x*first,a.z*first,a.x*Run,a.z*Run);
        frame(Left,dx,dz,a.x*Run,a.z*Run);
        pin(Left,a,10,frames/2+6);
        frame(Left,-a.x*bounce,-a.z*bounce,a.x*Run,a.z*Run);
        for(int i=0;i<3;++i) frame(Left,a.x*bounce/3,a.z*bounce/3,a.x*Run,a.z*Run);
        pin(Left,a,10,frames/2+6);
    };
    // A logged re-press: update two, update three when the sample kept it,
    // then the pinned hold. No update is refused on its own.
    const auto repress=[&](Axis a,float rest,float second,float third,int frames,const char* name) {
        release(73,a,rest);
        const auto before=said.size();
        press(Left,a,1,0);press(Left,a,2,second);
        if(third>0) press(Left,a,3,third);
        else pin(Left,a,3,3);
        pin(Left,a,4,8);
        check(said.size()==before,"a re-press waits for eight requested updates");
        pin(Left,a,9,12);
        check(oneCue(before),name);
        pin(Left,a,13,frames);
        check(oneCue(before),"a pinned re-press stays at one cue for the entire hold");
    };

    // Temple. Open-ground start, free run, a 162-update
    // first hold whose largest update was 0.510, then two silent re-presses.
    release(2);auto before=said.size();
    press(Left,Wall,1,0);frame(Left,-.475f,-.030f,-.475f,-.030f);
    for(int n=3;n<=40;++n) press(Left,Wall,n,ramp(n));
    check(said.size()==before,"an open-ground start and free run stay quiet");
    hold(Wall,.032f,.021f,-.017f,.510f,162);
    check(oneCue(before),"Temple first hold speaks once across 162 updates and a 0.510 bounce");
    repress(Again,.210f,.047f,.044f,90,"Temple re-press with 0.091 net travel speaks once");
    repress(Again,.447f,.056f,0,180,"Temple second re-press with 0.056 net travel speaks once");

    // Courtyard. Down for 75 updates, Left for 99, then the ledge.
    px=120;pz=0;release(2);before=said.size();
    press(Down,{0,-1},1,0);frame(Down,-.006f,-.476f,-.006f,-.476f);
    for(int n=3;n<=75;++n) press(Down,{0,-1},n,ramp(n));
    frame(0,0,-Run,0,-Run);
    frame(Left,-.256f,-1.424f,-.256f,-1.424f);
    for(int n=2;n<=99;++n) press(Left,Ledge,8,Run);
    check(said.size()==before,"courtyard free approach stays quiet");
    hold(Ledge,.030f,.014f,-.006f,.490f,110);
    check(oneCue(before),"courtyard ledge speaks once across 110 updates and a 0.490 bounce");
    repress(Again,.274f,.047f,.044f,90,"courtyard ledge re-press speaks once");

    // Left re-press, Up added for four updates, Left lifted.
    // The Up refusal came 18 updates later, 0.085 from the Left pose.
    repress(Late,.487f,.128f,0,75,"a re-press with 0.128 net travel speaks once");
    before=said.size();
    frame(Up|Left,.199f,.199f,-1.541f,-1.116f);
    pin(Up|Left,Corner,10,12);pin(Up,North,10,26);
    frame(Up,0,.013f,-1.291f,1.397f);
    check(oneCue(before),"Left to Up through a four-update diagonal gives one roll cue");

    // The same turn held for 1.0 s is three pushes: the
    // Left re-press, the pinned diagonal and Up alone.
    repress(Late,.242f,.155f,0,76,"a re-press with 0.155 net travel speaks once");
    before=said.size();
    frame(Up|Left,.199f,.199f,-1.541f,-1.116f);
    pin(Up|Left,Corner,10,38);
    check(oneCue(before),"a pinned diagonal held for 1.0 s speaks once");
    pin(Up,North,10,18);frame(Up,0,.026f,-1.260f,1.426f);
    check(said.size()==before+2,"Up alone after a deliberate diagonal speaks once");

    // The whole 0.487 rest drift can come back inside the first window.
    release(73,Late,.487f);before=said.size();
    press(Left,Late,1,0);press(Left,Late,2,.128f);
    for(int n=3;n<=6;++n) press(Left,Late,n,.09f);
    pin(Left,Late,7,12);
    check(oneCue(before),"a re-press that first recovers its rest drift still speaks once");

    // No oblique hold was logged at full request. A bounce wider than the
    // eight-update window allows still has to speak.
    release(30);before=said.size();
    press(Left,Late,1,0);pin(Left,Late,2,16,1.2f);
    check(said.size()==before,"a 1.2 bounce waits for the 16-update window");
    pin(Left,Late,17,60,1.2f);
    check(oneCue(before),"a 1.2 bounce on every update speaks once");

    // Right off the wall, a free run back, then seven
    // seconds with no refusal record. Model the end of that hold as pinned.
    release(36,Late,.393f);before=said.size();
    press(Right,Away,1,0);frame(Right,.348f,.325f,.348f,.325f);
    for(int n=3;n<=22;++n) press(Right,Away,n,ramp(n));
    release(25);
    press(Left,Back,1,0);frame(Left,-.389f,-.274f,-.389f,-.274f);
    for(int n=3;n<=20;++n) press(Left,Back,n,ramp(n));
    check(said.size()==before,"leaving the wall and the free run back stay quiet");
    pin(Left,Back,21,210);
    check(oneCue(before),"a free run that ends pinned speaks once with no refused update");

    // Step 5d hold one. Update two and the 3.0 s total are logged: 1.2
    // steps, 0.149 per update. Model a steady slide along the wall.
    release(60,Late,.191f);before=said.size();
    press(Left,Late,1,0);press(Left,Late,2,.122f);
    for(int n=3;n<=90;++n) frame(Left,Late.z*.149f,-Late.x*.149f,Late.x*ramp(n),Late.z*ramp(n));
    check(said.size()==before,"the logged 1.2-step slide stays quiet");
    pin(Left,Late,91,110);
    check(oneCue(before),"a slide that ends pinned speaks once");
    repress(Late,.273f,.188f,0,90,"step 5d second hold with 0.188 net travel speaks once");
    release(30);before=said.size();
    press(Left,Late,1,0);
    for(int n=2;n<=30;++n) frame(Left,Late.z*Jitter,-Late.x*Jitter,Late.x*ramp(n),Late.z*ramp(n));
    check(oneCue(before),"a creep under five percent of the request counts as blocked");

    // An Up contact on the ledge, refused at once, then no travel.
    const auto upContact=[&] {
        release(30);press(Up,North,1,0);
        for(int i=0;i<100;++i) frame(Up,0,0,-1.282f,1.406f);
        return said.size();
    };
    // Left added for four updates. The third, a 0.183
    // correction, cancelled the fold live and gave a second cue. The
    // fourth is unlogged and closes the logged lift pose.
    before=upContact();
    frame(Up|Left,.006f,-.004f,-1.446f,1.236f);
    check(oneCue(before),"the Up to Left roll speaks at its refused diagonal");
    frame(Up|Left,.013f,-.010f,-1.584f,1.053f);
    frame(Up|Left,-.169f,-.070f,-1.678f,.896f);
    frame(Up|Left,0,.061f,-1.770f,.690f);
    frame(Left,-.001f,.013f,-1.853f,.431f);
    frame(Left,.013f,-.011f,-1.898f,.120f);
    pin(Left,Wall,10,97);
    check(oneCue(before),"Up to Left across a 0.183 correction gives one roll cue");
    // The unlogged third update is modeled at 0.104, the
    // travel between the logged second pose and the logged lift pose.
    before=upContact();
    frame(Up|Left,.026f,-.010f,-1.455f,1.226f);
    frame(Up|Left,.026f,-.012f,-1.592f,1.042f);
    frame(Up|Left,-.104f,0,-1.710f,.830f);
    frame(Left,-.034f,.002f,-1.814f,.572f);
    frame(Left,.001f,-.013f,-1.835f,.284f);
    pin(Left,Wall,10,97);
    check(oneCue(before),"Up to Left across a 0.104 correction gives one roll cue");
    // Left added to an Up contact for 1.0 s, then Up lifted.
    before=upContact();
    frame(Up|Left,.019f,0,-1.427f,1.258f);frame(Up|Left,.013f,-.011f,-1.568f,1.077f);
    for(int i=0;i<28;++i) frame(Up|Left,i%2?.015f:-.015f,0,-1.763f,.715f);
    check(oneCue(before),"a deliberate diagonal speaks once");
    frame(Left,-.013f,0,-Run,-.007f);
    check(said.size()==before+2,"lifting Up after 1.0 s speaks for Left");

    const auto controller=read<uintptr_t>(address(0xf26ae8));
    const auto control=read<uint8_t>(controller);
    const auto gated=[&](const char* name) {
        release(30);const auto start=said.size();
        press(Left,Late,1,0);pin(Left,Late,2,40);
        check(said.size()==start,name);
    };
    fixturePushing=true;gated("pedestal movement owns a pinned hold");fixturePushing=false;
    scene=4;gated("menus suppress a pinned hold");scene=0;
    write<uint8_t>(controller,0);gated("disabled field control suppresses a pinned hold");write<uint8_t>(controller,control);
    fixtureWalking=true;gated("Auto walk owns a pinned hold");fixtureWalking=false;
    // No contact is latched here. The window is also the first cue.
    release(30);before=said.size();
    press(Left,Late,1,0);pin(Left,Late,2,40);
    check(oneCue(before),"a pinned first hold speaks once with no refused update");

    // Both sides of the digital lift boundary.
    for(int frames:{33,8,9}) {
        release(2);frame(Left,0,0,-Run,0);
        before=said.size();
        for(int i=0;i<frames;++i) frame(Left|Up,0,0,-1,1);
        check(oneCue(before),"a held diagonal speaks once before the lift");
        held(Up);move(px,pz,0,1);move(px,pz,0,1);
        check(said.size()==before+(frames==8?1:2),"a lift folds at eight frames and speaks at nine or 33");
    }
}
