#include "djose_press_followups.inc"
void djoseMovementFixture(unsigned actors) {
    // Djose logged separate requests 599 ms apart and a nine-cue ledge
    // hold. The positions below exercise reset paths, not captured poses.
    constexpr unsigned Left=0x8000,Up=0x1000,Right=0x2000;
    const auto held=[&](unsigned bits) {
        set<uint16_t>(0xf27080,static_cast<uint16_t>(bits));
        event(0x471d10,0);
    };
    const auto move=[&](float x,float z,float requestX=-1,float requestZ=0) {
        set<float>(actors+0x4c,requestX);set<float>(actors+0x54,requestZ);
        event(0x43d3b0,0,[=]{set<float>(actors+0xc,x);set<float>(actors+0x14,z);});
    };
    set<float>(actors+0xc,-2);
    held(Left);
    const auto count=said.size();
    move(-2,0);
    check(said.size()==count+1 && said.back().first==L"Movement blocked","first held Left refusal speaks immediately");
    for(int i=1;i<=18;++i) {held(Left);move(-2-.08f*i,.4f*i);}
    move(-3.44f,7.2f);
    check(said.size()==count+1,"sliding across an angled wall does not renew the held contact");
    for(int i=1;i<=12;++i) move(-3.44f-.25f*i,7.2f+.06f*i);
    move(-6.44f,7.92f);
    check(said.size()==count+1,"a shallow slide along the same wall is still deflected travel");
    for(int i=0;i<9;++i) {
        held(Left);move(-4.5f,7.92f);move(-6.9f,7.91f);
        move(-6.44f,7.92f);move(-6.445f,7.916f);
    }
    check(said.size()==count+1,"ledge push-back, bounce and jitter stay one contact");
    const float x=-6.445f,z=7.916f;
    held(Left);move(x,z,0,-1);move(x,z);
    check(said.size()==count+1,"deflected actor requests cannot turn a held Left key");
    held(0);held(Left);move(x,z);move(x,z);
    check(said.size()==count+2,"release and re-press between movement callbacks renews contact once");
    held(Left|Up);move(x,z);
    check(said.size()==count+3,"a physical diagonal turn counts even before the actor vector turns");
    held(0);fixtureStick.lx=-24000;held(0);move(x,z);
    for(int i=0;i<80;++i) {
        fixtureStick.ly=i%2?2800:-2800;held(0);move(x,z);
    }
    fixtureStick.ly=0;fixtureStick.lx=-4950;held(0);fixtureStick.lx=-5100;held(0);move(x,z);
    check(said.size()==count+4,"one left-stick contact survives direction and deadzone noise");
    fixtureStick={};held(0);fixtureStick.lx=-24000;held(0);move(x,z);
    check(said.size()==count+5,"re-centering and pressing the stick renews the cue");
    move(x-1,z);move(x-2,z);move(x-2,z);
    check(said.size()==count+6,"actual held-direction travel reaches the next obstruction");

    auto before=said.size();
    fixtureStickReady=false;held(0);move(x-2,z);
    fixtureStickReady=true;held(0);move(x-2,z);
    check(said.size()==before,"an unavailable controller sample is not a release");
    before=said.size();
    held(Left);fixtureStick={};held(Left);move(x-2,z);
    check(said.size()==before,"overlapping stick and digital Left keep the same contact");
    held(Right);move(x-2,z,1);before=said.size();
    fixtureStick.lx=24000;held(Right);move(x-2,z,1);
    check(said.size()==before,"digital Right agrees with positive stick X");

    fixtureStick={};held(0);held(Left);move(x-2,z);before=said.size();
    held(Up);move(x-2,z+2,0,1);held(Left);move(x-2,z+2);move(x-2,z+2);
    check(said.size()==before+1,"turning along the wall and returning to Left renews the cue once");
    held(0);held(Left);move(x-2,z+2);before=said.size();
    move(x-2,z+2.2f,0,1);move(x-2,z+2.2f,0,1);
    check(said.size()==before,"a deflected request with little accepted motion cannot move the baseline");
    move(x-2,z+3.2f,0,1);move(x-2,z+4.2f,0,1);move(x-2,z+4.2f,0,1);move(x-2,z+4.2f,0,1);
    check(said.size()==before+1,"unchanged Left after a camera turn can reach another wall along world Z");
    before=said.size();
    move(x-2,z+2.2f,0,-2);move(x-2,z+4.2f,0,2);move(x-2,z+4.2f,0,1);
    check(said.size()==before,"a reversing request that bounces back to the same point stays quiet");

    // The next run recorded a release, then no refusal until a later turn.
    // Model a stationary probe with corrections above the single-step limit.
    held(0);move(x,0,0);before=said.size();
    for(int i=0;i<90;++i) {held(Left);move(x,0,-1.902f);}
    check(said.size()==before+1,"a held Temple wall still gives only its first cue");
    before=said.size();
    held(0);move(x,0,0);held(0);move(x,0,-1.902f);
    check(said.size()==before,"a released direction cannot speak for residual motion");
    for(int i=0;i<90;++i) {held(Left);move(x+(i%2?0.f:.045f),0,-1.902f);}
    check(said.size()==before+1 && said.back().first==L"Movement blocked",
        "a fresh Left press with no net travel renews the wall once despite collision jitter");
    before=said.size();held(0);move(x,-1.2f,0);held(Left);move(x,-1.2f,0);
    for(int i=1;i<=12;++i) {held(Left);move(x,-1.2f+.145f*i,-1.902f);}
    check(said.size()==before,"a fresh press with idle startup then a continuous slide stays quiet");
    move(x,.54f,-1.902f);move(x,.54f,-1.902f);
    check(said.size()==before+1,"the first actual refusal after the slide speaks once");
    before=said.size();
    held(0);held(Left);move(x-.045f,.54f,-1.902f);
    held(Right);move(x,.54f,1.902f);
    held(0);held(Left);move(x-.045f,.54f,-1.902f);
    check(said.size()==before,"neither a reversal nor a release joins two different movement attempts");
    move(x,.54f,-1.902f);move(x,.54f,-1.902f);
    check(said.size()==before+1,"a stationary ledge re-press and later refusal give one cue together");

    // Two refused diagonal updates 33 ms apart, then Left at 66 ms.
    held(Up);move(x,.54f,0,1);before=said.size();
    held(Up|Left);move(x-.009f,.57f,-1.353f,1.337f);
    held(Up|Left);move(x-.026f,.558f,-1.504f,1.165f);
    held(Left);move(x-.032f,.523f,-1.590f,.867f);
    for(int i=0;i<90;++i) {held(Left);move(x-.032f,.523f,-1.902f);}
    check(said.size()==before+1,"Up through a two-update diagonal to blocked Left gives one turn cue");
    before=said.size();
    for(int i=0;i<12;++i) {held(Left|Up);move(x-.032f,.523f);}
    check(said.size()==before+1,"a sustained blocked diagonal still speaks once");
    held(Up);move(x-.032f,.523f,0,1);move(x-.032f,.523f,0,1);
    check(said.size()==before+2,"a new blocked direction after a settled diagonal speaks once");
    before=said.size();
    for(int i=0;i<3;++i) {held(Up|Left);move(x-i,0,-1,1);}
    move(x-2,0,-1,1);held(Left);move(x-2,0);
    check(said.size()==before+2,"a long diagonal approach stays distinct even when Left follows the refusal immediately");
    djosePressReplays(held,move);
    held(0);move(2,0,1);
}
