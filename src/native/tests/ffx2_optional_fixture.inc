// Synthetic active windows, values and ATEL banks. The installed replay
// checks the independent script identities, page layouts and setters.
namespace optionalFixture {
using namespace storyFixture;
using namespace ffx;
uintptr_t windowAt(unsigned id) {return 0x41000000+id*0x1000;}
uintptr_t textAt(unsigned id) {return 0x42000000+id*0x1000;}
uintptr_t valuesAt(unsigned id) {return 0x43000000+id*0x1000;}
void panel(unsigned id,unsigned size,std::initializer_list<std::pair<unsigned,unsigned>> tokens) {
    const auto address=textAt(id);
    slot(id,size,windowAt(id),address);
    memory[address][0]=9;memory[address][1]=0x30;memory[address][2]=3;
    for(auto token:tokens) put<uint16_t>(address,token.first,static_cast<uint16_t>(token.second));
}
void value(unsigned id,unsigned index,unsigned type,int number) {
    const auto address=valuesAt(id);
    memory[Base+0x12ef5b0].resize(32);
    put<unsigned>(Base+0x12ef5b0,id*4,address);
    memory[address].resize(16*16);
    memory[address][16*index+1]=static_cast<uint8_t>(type);
    put<int>(address,16*index+4,number);
}
float latestTone() {return tones.empty()?0.f:tones.back();}
void review() {
    const auto count=tones.size();
    check(repeatAvailable(),"active optional display has T");
    if(repeatAvailable()) repeatKey(false);
    drain();check(tones.size()==count,"review never sounds a timing cue");
}
void dig() {
    start(233,"bika0700",345703,49,0xb88,0x56ba8);
    panel(2,18,{{0,0x0a03},{2,0x6388},{8,0x3212},{11,0x3112},{14,0x3012},{16,0x410a}});
    value(2,0,0x2b,0);value(2,1,0x2c,60);value(2,2,0x2c,0);
    invoke(Open,2);invoke(Ready,windowAt(2));drain();
    check(spoken.empty(),"dig clock has one speech owner");
    queueAccepted=false;tick();queueAccepted=true;tick();tick();
    check(spoken.size()==1 && line(L"Digging. 1 minute remaining."),"dig opening retries without blocking");
    value(2,1,0x2c,59);tick();check(spoken.size()==1,"no running chatter");
    value(2,1,0x2c,29);tick();check(line(L"Digging. 29 seconds remaining.") && tones==std::vector<float>{660},"skipped threshold");
    value(2,1,0x2c,11);review();check(line(L"Digging. 11 seconds remaining."),"fresh dig time");
    value(2,1,0x2c,10);x2gagazet::observe(true);
    value(2,1,0x2c,5);tick();
    check(line(L"Digging. 5 seconds remaining.") && tones==std::vector<float>({660,1100}),"latest urgency wins");
    value(2,0,0x2b,4);value(2,1,0x2c,0);tick();review();
    check(line(L"Digging. Less than a second remaining.") && tones.size()==2,"fractional zero");
    value(2,0,0x2b,0);tick();tick();
    check(line(L"Digging. Time's up.") && tones.size()==3 && latestTone()==330,"zero once, no result guessed");
    value(2,1,0x2c,30);tick();check(line(L"Digging. 30 seconds remaining."),"short restart");
    value(2,1,0x2b,9);tick();check(!repeatAvailable(),"wrong clock record type");
    value(2,1,0x2c,9);memory[textAt(2)][8]=0;tick();check(!repeatAvailable(),"truncated clock");
    memory[textAt(2)][8]=0x12;memory[Base+0x9f68a0][0]=1;tick();check(!repeatAvailable(),"battle keeps T");
    memory[Base+0x9f68a0][0]=0;put<unsigned>(Chunk,0,123);tick();check(!repeatAvailable(),"wrong script");
    put<unsigned>(Chunk,0,345703);x2gagazet::observe(true);
    memory[windowAt(2)][0]=0;tick();check(!repeatAvailable() && line(L"Digging. 30 seconds remaining."),"exit retires pending timer");
}
void gauntlet() {
    start(136,"bsyt0100",691996,75,0x1154,0xc5134);
    descriptor(6,0x50000180);descriptor(7,0x20000184);descriptor(8,0x3000018a);
    descriptor(9,0x3000018c);descriptor(11,0x1000192,2);
    put<unsigned>(Globals,0x180,12600);put<uint16_t>(Globals,0x18a,30);put<uint16_t>(Globals,0x18c,10);
    tick();check(!repeatAvailable(),"temple rescue ignores old course values");
    memory[Globals][0x192]=0x10;tick();tick();
    check(spoken.size()==1 && line(L"Gauntlet. 7 minutes remaining. HP 30. Ammo 10. Score 0."),"course opens with resources");
    put<unsigned>(Globals,0x180,12599);put<uint16_t>(Globals,0x18c,9);tick();
    check(spoken.size()==1,"ordinary shot does not chatter");
    put<uint16_t>(Globals,0x184,5);tick();check(line(L"Score 5.") && latestTone()==1100,"score change");
    put<uint16_t>(Globals,0x18a,20);put<uint16_t>(Globals,0x184,4);tick();
    check(line(L"HP 20. Score 4.") && latestTone()==330,"damage and lost points");
    put<uint16_t>(Globals,0x18c,2);tick();check(line(L"Ammo 2.") && latestTone()==660,"low ammo");
    put<unsigned>(Globals,0x180,301);tick();check(line(L"Gauntlet. 10 seconds remaining."),"native ticks supply seconds");
    memory[Globals][0x192]=0x18;tick();check(!repeatAvailable(),"stopped countdown withdraws T");
    memory[Globals][0x192]=0x10;descriptor(8,0x30000188);tick();check(!repeatAvailable(),"wrong HP descriptor");
}
void sphere() {
    start(188,"card0000",1214142,69,0xf88,0x129fd4);
    panel(0,67,{{63,0x3012}});panel(2,56,{{42,0x3212},{48,0x3012},{54,0x3112}});
    value(0,0,0x2b,4);value(2,0,0x2c,3);value(2,1,0x2e,150);value(2,2,0x2b,5);
    tick();check(line(L"Coin 5. Stock 3. Value 150 gil. Choose 4."),"entry selection");
    value(0,0,0x2b,3);tick();check(tones==std::vector<float>{1100} && line(L"Choose 3."),"remaining selections");
    start(189,"card0100",2144982,33,0x7a8,0x20d0dc);
    panel(3,53,{{9,0x3012},{12,0x3112},{23,0x3d12},{26,0x3c12},{29,0x3b12},{41,0x3212},{44,0x3412}});
    panel(0,31,{{5,0x3012},{16,0x3112},{23,0x3212},{26,0x3312}});
    value(3,0,0x2b,2);value(3,1,0x2b,15);value(3,2,0x2b,3);value(3,4,0x2b,20);
    value(3,11,0x2b,0);value(3,12,0x2c,45);value(3,13,0x2c,0);
    descriptor(224,0x0c000006);descriptor(262,0x5c00004c);
    memory[Chunk][shared+6]=1;
    value(0,0,0x2b,37);value(0,1,0x2b,8);value(0,2,0x2b,16);value(0,3,0x2b,24);
    descriptor(277,0x5c00008c);put<unsigned>(Chunk,shared+0x8c,8);
    panel(5,79,{{6,0x7d54},{23,0x3012},{33,0x3112},{47,0x3212},{67,0x4747},{77,0x410a}});
    value(5,0,0x2b,5);value(5,1,0x2b,150);value(5,2,0x2b,3);
    using Clock=std::chrono::steady_clock;
    const auto begin=Clock::now();
    x2gagazet::observe(true);const auto captured=Clock::now();drain();const auto cold=Clock::now();
    tick();
    check(spoken.size()==1 && line(L"Core 8. Entry 5. Sum 0. Next 8, 16, 24. Turn 2 of 15. Quota 3 of 20. 45 seconds remaining."),"board and first coin");
    panel(5,40,{{6,0x7e51},{24,0x3012},{35,0x8358}});
    put<unsigned>(Chunk,shared+0x4c,5);memory[Chunk][shared+6]=0;
    check(!repeatAvailable(),"prior sum cannot leak across phase change");
    value(0,0,0x2b,5);value(5,0,0x2b,3);tick();
    const auto warm=Clock::now();
    check(line(L"Sum 5. Next 8. Border 3. Item.") && latestTone()==880,"confirmed sum and focused border trait");
    for(unsigned i=0;i<100;++i) {value(5,0,0x2b,i%8+1);x2gagazet::observe(true);}
    const auto queued=Clock::now();drain();const auto done=Clock::now();
    const auto ms=[](auto span){return std::chrono::duration<double,std::milli>(span).count();};
    std::printf("Sphere Break ms: cold capture %.3f, through prepared speech %.3f, warm %.3f, 100 moves capture %.3f, through speech %.3f, final queue and preparation %.3f\n",
        ms(captured-begin),ms(cold-begin),ms(warm-cold),ms(queued-warm),ms(done-warm),ms(done-queued));
    check(spoken.size()==3 && line(L"Border 4. Item."),"100 moves reach only current coin");
    value(5,0,0x2b,9);x2gagazet::observe(true);
    for(auto& packet:pending) packet.header.queuedAt-=101;
    drain();check(spoken.size()==3,"late focus drops");
    value(5,0,0x2b,2);tick();
    check(line(L"Border 2. Item."),"latest coin survives rapid movement");
    value(3,12,0x2c,5);tick();check(line(L"5 seconds remaining.") && latestTone()==1100,"break time");
    review();check(line(L"Core 8. Border 2. Item. Sum 5. Next 8, 16, 24. Turn 2 of 15. Quota 3 of 20. 5 seconds remaining."),"T restores current board");
    panel(3,96,{{9,0x3012},{12,0x3112},{23,0x3d12},{26,0x3c12},{29,0x3b12},{41,0x3212},{44,0x3412},
        {62,0x3512},{68,0x3612},{86,0x3712},{92,0x3812}});
    for(unsigned i=5;i<=8;++i) value(3,i,0x2b,i-3);
    panel(5,47,{{6,0x7e51},{24,0x3012},{36,0x3112},{39,0x7e72}});
    memory[textAt(5)][35]=0x47;value(5,1,0x2b,2);tick();review();
    check(line(L"Core 8. Border 2. Minus 2 coins. Sum 5. Next 8, 16, 24. Turn 2 of 15. Quota 3 of 20. Coin count 2 times 3. Multiplier 4 times 5. 5 seconds remaining."),"both visible echoes, signed trait");
    panel(5,18,{{6,0x7e5d}});tick();check(line(L"No coin."),"empty position");
    value(0,2,0x2b,17);tick();check(!repeatAvailable(),"torn multiples");
    value(0,2,0x2b,16);put<unsigned>(Chunk,shared+0x8c,7);tick();check(!repeatAvailable(),"prior turn core");
    put<unsigned>(Chunk,shared+0x8c,8);memory[windowAt(3)][0]=0;tick();check(!repeatAvailable(),"board exit");
}
void regional() {
    start(41,"mihn0800",53517,64,0xeb0,0x13a8c);
    panel(3,35,{{33,0xe112}});
    put<unsigned>(at(Ffx2Only::FieldSave),0x12c,4);put<unsigned>(at(Ffx2Only::FieldSave),0x134,6);tick();
    check(line(L"Chocobo chase. 4 seconds remaining.") && tones==std::vector<float>{1100},"lost-sight countdown");
    put<unsigned>(at(Ffx2Only::FieldSave),0x134,0);tick();check(!repeatAvailable(),"paused or unloaded clock");
    panel(7,67,{{33,0x3012},{65,0x3112}});value(7,0,0x2c,1);value(7,1,0x2c,3);
    tick();check(line(L"Machina. Gullwings 1. Al Bhed 3."),"separate Machina standings");
    start(284,"bika0600",83583,70,0x1060,0x174d0);
    panel(3,9,{{0,0x0903},{2,0x0a30},{5,0xe212},{7,0x410a}});
    put<unsigned>(at(Ffx2Only::FieldSave),0x12c,10);put<unsigned>(at(Ffx2Only::FieldSave),0x134,6);tick();
    check(line(L"Passage of Sand. 10 seconds remaining.") && tones==std::vector<float>{880},"sand countdown");
    start(37,"mihn0400",244147,103,0x17b8,0x446e8);
    panel(5,21,{{19,0xe212}});put<unsigned>(at(Ffx2Only::FieldSave),0x12c,150);put<unsigned>(at(Ffx2Only::FieldSave),0x134,6);tick();
    check(line(L"Mi'ihen. 2 minutes 30 seconds remaining."),"Mi'ihen switched rooms");
    start(57,"genk0000",69900,58,0xd60,0x175cc);
    panel(2,46,{{31,0x3012},{40,0x3112},{44,0x3212}});
    value(2,0,0x2c,2);value(2,1,0x2c,1);value(2,2,0x2f,250);tick();
    check(line(L"Pitched 2 of 10. Sold 1. Profit 250 gil."),"Tobli pitch totals");
    value(2,0,0x2c,3);tick();tick();check(tones==std::vector<float>{330},"no sale");
    value(2,1,0x2c,4);tick();check(!repeatAvailable(),"sold cannot exceed pitched");
    start(167,"luca0100",71624,61,0xe48,0x1749c);
    panel(1,25,{{23,0x3012}});value(1,0,0x2c,10);tick();
    value(1,0,0x2c,9);tick();check(line(L"Balloons left. 9.") && tones==std::vector<float>{1100},"moogle handout");
    start(212,"nagi0800",186881,102,0x1700,0x33548);
    panel(2,28,{{26,0x3012}});value(2,0,1,3);tick();review();
    check(line(L"Real fiends left. 3."),"ranch count never guesses an illusion");
    start(297,"sabo0100",16717,12,0x330,0x4cd4);
    panel(3,95,{{23,0x350b},{54,0x330b},{91,0x3012}});
    panel(6,21,{{11,0x5f57},{17,0x3012}});panel(7,34,{{14,0x3012},{30,0x3112}});
    value(3,0,0x2c,12);value(6,0,0x2b,10);value(7,0,0x2b,0);value(7,1,0x2b,-1);tick();
    check(line(L"Cactuar HP 10. Ammo 12. Score 0. Chain 0."),"duel resources");
    value(3,0,0x2b,11);value(6,0,0x2b,9);tick();check(tones==std::vector<float>{1100},"visible HP loss");
    memory[windowAt(6)][0]=0;tick();check(!repeatAvailable(),"no stale opponent");
}
void calm() {
    start(100,"nagi0000",500068,183,0x2958,0x84368);
    panel(2,173,{{10,0x3012},{42,0x3112},{159,0x350b}});
    value(2,0,0x31,10);value(2,1,0x31,250);tick();review();
    check(line(L"Bet 10. Credits left 250."),"Sky Slots and Gull Force wager");
    value(2,0,0x31,20);value(2,1,0x31,240);tick();
    check(tones==std::vector<float>{880} && line(L"Bet 20. Credits left 240."),"wager edits");
    memory[windowAt(2)][0]=0;
    panel(2,77,{{18,0x3012},{41,0x3112},{75,0x3212}});
    value(2,0,0x2d,0);value(2,1,0x2d,0);value(2,2,0x30,98);tick();review();
    check(line(L"Tickets 0. Cost 0. Credits left 98."),"Sky Slots purchase review");
    value(2,0,0x2d,1);value(2,1,0x2d,1);value(2,2,0x30,97);tick();
    check(line(L"Tickets 1. Cost 1. Credits left 97."),"Sky Slots ticket purchase");
    memory[windowAt(2)][0]=0;
    {
        // Sky Slots reels: three rows of nine fiends pass the cursor at x -434.
        const uintptr_t actors=0x44000000,count=at(Ffx2Only::FieldActorCount);
        memory[actors].assign(28*Ffx2ActorStride,0);memory[count].resize(8);
        put<unsigned>(count,0,28u);put<unsigned>(count,4,static_cast<unsigned>(actors));
        const auto reel=[&](unsigned i,unsigned model,float x,float y,float speed) {
            const auto offset=i*Ffx2ActorStride;
            put<uint16_t>(actors,offset,static_cast<uint16_t>(model));memory[actors][offset+2]=1;
            put<float>(actors,offset+0xc,x);put<float>(actors,offset+0x10,y);put<float>(actors,offset+0x154,speed);
        };
        const auto spin=[&](unsigned stopped,unsigned bottom) {
            reel(27,20567,-434,40,0);
            for(unsigned i=0;i<27;++i) {
                const unsigned row=i/9,k=i%9;
                reel(i,k!=4?4128:row==2?bottom:4125,-434.f+(float(k)-4)*50,10.f+20*row,row<stopped?0.f:80.f);
            }
        };
        spin(0,4125);tick();
        check(line(L"Reels spinning."),"Sky Slots spin start");
        spin(1,4125);tick();
        check(line(L"Top, Peregrine."),"Sky Slots top row stops");
        spin(2,4125);tick();spin(3,4125);tick();
        check(line(L"Bottom, Peregrine. All three match."),"Sky Slots matching column");
        review();
        check(line(L"Top, Peregrine. Middle, Peregrine. Bottom, Peregrine. All three match."),"Sky Slots reel review");
        spin(0,4130);tick();spin(3,4130);tick();
        check(line(L"Top, Peregrine. Middle, Peregrine. Bottom, Vespa."),"Sky Slots stops in one frame");
        spin(0,4128);tick();spin(2,4128);tick();
        panel(2,77,{{18,0x3012},{41,0x3112},{75,0x3212}});
        value(2,0,0x2d,0);value(2,1,0x2d,0);value(2,2,0x30,96);spin(3,4128);tick();
        check(line(L"Bottom, Assassin Bee."),"Sky Slots bottom row stops as the purchase panel returns");
        spin(3,4125);tick();
        check(!line(L"Tickets 0. Cost 0. Credits left 96."),"reel changes keep the purchase panel quiet");
        value(2,0,0x2d,1);value(2,1,0x2d,1);value(2,2,0x30,95);tick();
        check(line(L"Tickets 1. Cost 1. Credits left 95."),"purchase after a spin");
        memory[windowAt(2)][0]=0;
        put<unsigned>(count,0,0u);tick();
    }
    panel(3,167,{{22,0x3012},{54,0x3112},{80,0x3212},{104,0x3312},{121,0x3412}});
    value(3,0,1,2);value(3,1,0x2b,3);value(3,2,1,10);value(3,3,1,9);value(3,4,0x2d,30);tick();review();
    check(line(L"Entrant 2. Tickets 3 of 9. Cost 30 credits."),"Lupine win wager");
    panel(3,175,{{26,0x3012},{31,0x3112},{63,0x3212},{89,0x3312},{113,0x3412},{130,0x3512}});
    value(3,1,1,5);value(3,2,0x2b,1);value(3,3,1,4);value(3,4,1,8);value(3,5,0x2d,4);tick();review();
    check(line(L"Entrants 2 and 5. Tickets 1 of 8. Cost 4 credits."),"double wager");
    panel(3,157,{{32,0x3012},{58,0x3112},{82,0x3212},{102,0x3312},{111,0x3412}});
    value(3,0,0x2b,2);value(3,1,1,10);value(3,2,1,20);value(3,3,1,250);value(3,4,0x2d,20);tick();review();
    check(line(L"Credits 250. Tickets 2 of 20. Cost 20 credits."),"ticket cost");
    value(3,4,0x2d,10);tick();check(!repeatAvailable(),"stale price");
    memory[windowAt(3)][0]=0;
    panel(5,32,{{25,0x3012}});value(5,0,0x2e,500);tick();
    check(line(L"Time tally 500."),"time tally");
    panel(3,157,{{32,0x3012},{58,0x3112},{82,0x3212},{102,0x3312},{111,0x3412}});
    value(3,0,0x2b,1);value(3,1,1,1);value(3,2,1,5);value(3,3,1,99);value(3,4,0x2d,1);tick();
    value(3,0,0x2b,2);value(3,4,0x2d,2);tick();
    check(line(L"Credits 99. Tickets 2 of 5. Cost 2 credits."),"Reptile Run wager over the time tally");
    memory[windowAt(3)][0]=0;
    memory[windowAt(5)][0]=0;
    panel(4,21,{{19,0x3012}});value(4,0,0x2e,31);tick();
    value(4,0,0x2e,30);tick();check(line(L"Reptile Run. Time left 30.") && latestTone()==660,"tally units, not invented seconds");
    panel(3,33,{{9,0x3012},{12,0x3112},{19,0x3212}});
    panel(4,22,{{9,0x3012},{20,0x3112}});
    value(3,0,1,1);value(3,1,1,2);value(3,2,1,4);value(4,0,0x2c,3);value(4,1,0x2c,1);tick();
    check(line(L"Gull Force. Stage 1, 2. Hits 3 of 4. Misses 1."),"Gull Force stage and target");
    value(4,1,0x2c,2);tick();check(latestTone()==330,"miss tone");
    memory[windowAt(3)][0]=0;memory[windowAt(4)][0]=0;
    panel(1,111,{{23,0x3012},{43,0x3112},{61,0x3212},{75,0x3512},{91,0x3312},{95,0x3412},{109,0x3612}});
    value(1,0,1,100);value(1,1,0x2d,50);value(1,2,0x2d,1);value(1,3,0x2d,1);value(1,4,0x2b,5);
    value(1,5,1,3);value(1,6,1,2);tick();review();
    check(line(L"Weight 50 of 100. Chests 1. Rikku 3. Paine 2. Payout 1.05."),"monkey HUD including hundredths");
    value(1,1,0x2d,66);tick();check(latestTone()==1100,"weight gain");
}
void towerAndLock() {
    start(96,"kami0000",279470,82,0x1320,0x48e28);
    panel(4,38,{{13,0x3012},{24,0x3112},{36,0x3212}});value(4,0,1,2);value(4,1,0x2f,3);value(4,2,0x2b,0);
    tick();review();check(line(L"Tower 2. Hits 3. Misses 0."),"tower score");
    value(4,1,0x2f,4);tick();check(spoken.size()==2 && tones==std::vector<float>{1100},"hit tone leaves instructions clear");
    iconBindings(false,false,4,51,"Enter");
    slot(2,5);memory[Text]={9,0x30,3,0x0b,0x35,0};invoke(Open,2);invoke(Ready,Window);drain();
    check(line(L"Enter") && latestTone()==1320,"calibration announces bound action");
    start(100,"nagi0000",500068,183,0x2958,0x84368);
    slot(2,34);put<uint16_t>(Text,32,0x5310);numberImage(250,3);invoke(Open,2);invoke(Number,2);drain();
    check(line(L"0 2 5 0. Digit 4 of 4. 0."),"credit purchase keeps zeroes");
    start(190,"bsil0800",24160,32,0x80c,0x7ab0);
    slot(3,34);put<uint16_t>(Text,32,0x5310);numberImage(99,1);invoke(Open,3);invoke(Number,3);drain();
    check(line(L"0 0 9 9. Digit 2 of 4. 0."),"second lock preserves zeroes");
    slot(0,18);memory[Text][0]=9;memory[Text][1]=0x30;memory[Text][2]=3;memory[Text][17]=0x3b;
    invoke(Open,0);invoke(Ready,Window);drain();check(tones==std::vector<float>{1320},"cave approval");
}
}
void optionalChecks() {
    using namespace optionalFixture;
    dig();gauntlet();sphere();regional();calm();towerAndLock();
}
