// Drive the registered keys and complete draw callbacks, including a frame
// which never enters the party panel. All data are synthetic.
bool pressReview(unsigned key,bool shift=false) {
    const auto binding=reviewKeys.find(key|(shift?0x10000u:0));
    if(binding==reviewKeys.end() || !binding->second.available()) return false;
    binding->second.press(shift);
    return true;
}
std::wstring review(unsigned key,bool shift=false) {
    check(pressReview(key,shift),"battle key available during main-story play");
    return drain();
}
void drawParty(unsigned caller=0x358dbd,bool empty=false) {
    const auto frame=installed.at(battleAddress(Ffx2Only::BattleHudFrame));
    const auto row=installed.at(battleAddress(Ffx2Only::BattleHudRow));
    const auto gauge=installed.at(battleAddress(Ffx2Only::BattleHudGauge));
    Event e;e.epoch=epoch;frame.first(e);
    for(unsigned i=0;!empty && i<3;++i) {
        Event p;p.epoch=epoch;p.args[0]=i;p.caller=address(caller);
        row.first(p);
        Event g;g.epoch=epoch;g.caller=address(0x35665c);g.args[0]=i;
        const float fill=i==0?1.0f:i==1?3.0f:0.0f,maximum=3.0f;
        std::memcpy(&g.args[3],&fill,sizeof fill);std::memcpy(&g.args[4],&maximum,sizeof maximum);
        g.args[5]=i==0?5:i==1?0x100:1; // The last row has a charge bar.
        gauge.first(g);
    }
    frame.second(e);
}
void partyChecks() {
    for(unsigned key:{'T','H','O'}) check(!pressReview(key) && !pressReview(key,true),"field retains battle keys");
    put(battleAddress(Ffx2Only::BattlePhase),uint8_t{1});
    put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{1});
    check(!pressReview('T'),"no main-story review in Last Mission");put(battleAddress(Ffx2Only::LastMissionFlag),uint8_t{0});
    put(battleAddress(Ffx2Only::BattleActor),uint16_t{1});put(chr(1)+0x3b8,17);put(chr(1)+0x450,0x400u);
    timedEvents("cold H",[]{pressReview('H');},[]{
        put(battleAddress(Ffx2Only::BattleActor),uint16_t{0});put(chr(1)+0x3b8,18);memory[chr(1)+NameOffset]=encode("Other");
    });
    check(interrupted && spoken==L"Rikku HP 95 MP 17","H owns name, current values and no invented status");
    check(review('T')==L"Command: Yuna" && interrupted,"T identifies the new commander separately from target speech");
    memory[chr(1)+NameOffset]=encode("Rikku");put(battleAddress(Ffx2Only::BattleActor),uint16_t{1});
    put(battleAddress(Ffx2Only::Charset),0u);
    check(review('T')==L"Command unavailable.","unreadable names never reuse a previous commander");
    put(battleAddress(Ffx2Only::Charset),0x600000u);
    put(chr(1)+0x450,1u);put(chr(1)+HpOffset,0);
    check(review('H')==L"Rikku HP 0 MP 18. Status: KO","only proven KO is named");
    put(chr(1)+HpOffset,95);put(chr(1)+0x450,0u);
    memory.erase(chr(1)+0x3b8);
    check(review('H').empty(),"missing MP never invents zero");put(chr(1)+0x3b8,18);
    check(review('T',true)==L"No turn order displayed","no CTB forecast from the internal ready queue");
    check(review('O').empty(),"no gauge without displayed data");
    for(unsigned i=0;i<3;++i) {
        const auto base=battleAddress(Ffx2Only::BattleHudRows)+i*0x11c;
        put(base,static_cast<uint16_t>(i==0?0x14:i==1?1:0));
        put(base+0x14,200-static_cast<int>(i)*10);put(base+0x18,410);
        put(base+0x40,40+static_cast<int>(i));put(base+0x44,80);
    }
    drawParty();
    timedEvents("three panels and rapid reviews",[]{
        pressReview('H',true);pressReview('O',true);pressReview('O');pressReview('H');pressReview('H');
    },[]{drawParty(0,true);});
    check(emitted==std::vector<std::wstring>{
        L"Paine HP 200 MP 40, Rikku HP 190 MP 41, Yuna HP 180 MP 42",
        L"Paine ATB 33%, Rikku ATB 100%",L"Rikku ATB 100%",
        L"Rikku HP 95 MP 18",L"Rikku HP 95 MP 18"},"HUD order, animated values, ATB fill and repeated active requests");
    check(review('H',true)==L"No HP or MP panels displayed" && review('O',true)==L"No ATB meters displayed",
        "hidden frame retires the entire display");
    put(battleAddress(Ffx2Only::BattleHudRows)+2*0x11c,uint16_t{0x10});
    drawParty(0x359063);
    check(review('H',true)==L"Paine HP 200/410, Rikku HP 190/410","HP-only rows exclude enemy slots");
    drawParty(0x359293);
    check(review('H',true)==L"Paine MP 40/80, Rikku MP 41/80","MP-only rows retain their drawn maximum");
    drawParty(0x1234);
    check(review('H',true)==L"No HP or MP panels displayed","unknown caller is never a panel");
    for(unsigned owner:{0x10u,0xffu,31u}) {
        put(battleAddress(Ffx2Only::BattleActor),static_cast<uint16_t>(owner));
        check(review('T')==L"No active command." && review('H').empty() && review('O').empty(),
            "T answers between commands without exposing enemy or invalid actors");
    }
    put(battleAddress(Ffx2Only::BattleActor),uint16_t{1});
    queueReady=false;check(review('T').empty(),"busy queue refuses immediately");queueReady=true;
    check(review('T')==L"Command: Rikku","new key recovers at the same actor");
    drawParty();pressReview('H');++epoch;
    check(drain().empty() && review('O').empty(),"generation retires requests and drawn frames");
    // The sink drops prepared speech whose ticket changed before delivery.
    const auto delivered=[]{return !emittedHeader.ticketSource || emittedHeader.ticketSource->load()==emittedHeader.ticket;};
    const auto closes=reviewCloses; // Later results checks count their own closes.
    drawParty();check(!review('H').empty() && delivered(),"combat review keeps its ticket until results open");
    call(Ffx2Only::BattleResultsOpen,0,2);
    check(!delivered(),"opening results retires combat review prepared before it");
    drain();call(Ffx2Only::BattleStart);
    drawParty();pressReview('H');call(Ffx2Only::BattleResultsOpen,0,2);
    check(drain().find(L"HP")==std::wstring::npos,"combat review queued as results open is never prepared");
    call(Ffx2Only::BattleStart);reviewCloses=closes;
    drawParty();pressReview('H',true);call(Ffx2Only::BattleStart);
    check(drain().empty() && review('O').empty(),"new encounter invalidates old rows and queued speech");
    put(battleAddress(Ffx2Only::BattlePhase),uint8_t{0x23});
    check(!pressReview('H') && !pressReview('O',true),"ending battle releases bindings");
}
