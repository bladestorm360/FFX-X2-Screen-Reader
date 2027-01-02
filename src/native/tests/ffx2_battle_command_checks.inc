void triggerHappyChecks() {
    const auto original=memory[AbilityText];
    memory[AbilityText]=kernelTable(0x32,0x18,{{0x3000,{"Attack","Mark one square."}},
        {0x3032,{"Trigger Happy","Tap \x1c twice to ring the bell."}},
        {0x3001,{"Item","Pick a sample."}}});
    constexpr uintptr_t bindings=0x2f00000,label=0x2f10000;
    put(battleAddress(Ffx2Only::InputConfig),bindings);
    put(battleAddress(Ffx2Only::IconDevice),0u);put(battleAddress(Ffx2Only::BindingLayout),uint8_t{0});
    put(bindings+0x1a4+10*4,31u);put(battleAddress(Ffx2Only::KeyNames)+31*4,label);
    memory[label]={'D',0};
    call(Ffx2Only::BattleCommandOpen);
    check(help(0x3000)==L"Yuna. Attack. Mark one square.","actor and first command");
    call(Ffx2Only::BattleCommandHelp,0x3032);
    memory[label]={'G',0};
    check(drain()==L"Trigger Happy. Tap D twice to ring the bell.",
        "battle help owns the key bound to action 10 at focus");
    check(help(0x3032).empty() && help(0x3001)==L"Item. Pick a sample.","same focus quiet, next command unaffected");
    setSetting(Setting::AutoDetail,0);
    check(help(0x3032)==L"Trigger Happy" && speechq::repeatLine==
        L"Trigger Happy. Tap G twice to ring the bell.","F11 retains the rebound key");
    setSetting(Setting::AutoDetail,1);
    put(battleAddress(Ffx2Only::IconDevice),1u);
    put(bindings+0x1a4+24*4,16u);put(battleAddress(Ffx2Only::PadNames)+16*4,label);
    memory[label]={'R','B',0};
    help(0x3000);
    check(help(0x3032)==L"Trigger Happy. Tap RB twice to ring the bell.",
        "main story pad layout uses the pad label");
    for(auto missing:{uintptr_t{0},bindings}) {
        memory[label]={' ',0};put(battleAddress(Ffx2Only::InputConfig),missing);
        help(0x3000);
        check(help(0x3032)==L"Trigger Happy. Tap the right shoulder button twice to ring the bell.",
            "missing or blank label uses logical button, never an empty instruction");
    }
    memory[AbilityText]=original;
}

void skillChecks() {
    const auto original=memory[AbilityText];
    auto& table=memory[AbilityText];
    table=kernelTable(0x69,0x8c,{{0x3065,{"Power Break","Lower Strength."}},{0x3069,{"Flametongue","Deal fire damage."}}});
    constexpr unsigned skill=32+0x65*0x8c;
    table[skill+0x26]=4;table[32+0x69*0x8c+0x26]=4;
    const auto paine=chr(0x14);
    put(battleAddress(Ffx2Only::BattleActor),uint16_t{0x14});put(battleAddress(Ffx2Only::BattlePhase),uint8_t{1});
    put(paine+0x3b8,2u);put(paine+0x434,0u);put(paine+0x650,uint8_t{0});
    put(paine+0x654,uint16_t{0});put(address(0x9f68c5),uint8_t{0});
    check(help(0xff)==L"Empty" && help(0xff).empty(),"empty Item cell speaks once");
    setSetting(Setting::AutoDetail,0);
    call(Ffx2Only::BattleCommandHelp,0x3065);table[skill+0x26]=9;
    check(drain()==L"Power Break, 4 MP" && speechq::repeatLine==L"Power Break, 4 MP. Lower Strength.",
        "skill owns the MP cost on focus and F11 includes help");
    table[skill+0x26]=4;
    setSetting(Setting::AutoDetail,1);
    check(help(0xff)==L"Empty","empty Swordplay cell clears the skill");
    check(help(0x3069)==L"Flametongue, 4 MP. Deal fire damage.","Autodetail adds help after MP");
    const auto confirm=[&](unsigned caller,unsigned accepted) {
        const auto found=installed.find(address(0x359b90));
        if(found!=installed.end()) {
            Event e;e.epoch=epoch;e.caller=address(caller);e.args[0]=0x14;e.args[1]=0x3065;e.result=accepted;
            if(found->second.first) found->second.first(e);
            if(found->second.second) found->second.second(e);
        }
        return drain();
    };
    check(confirm(0x351d8b,0).empty() && confirm(0x351dd7,1).empty(),"passive validation and successful confirm stay silent");
    check(confirm(0x351dd7,0)==L"Not enough MP." && interrupted,"rejected ability with two MP");
    check(confirm(0x351dd7,0)==L"Not enough MP.","another native refusal gets feedback");
    put(paine+0x654,uint16_t{4});
    check(help(0x3065)==L"Power Break, 2 MP. Lower Strength.","half MP follows battle cost");
    check(confirm(0x3514c6,0)==L"Unavailable.","enough MP never blames MP for another refusal");
    put(paine+0x654,uint16_t{8});
    check(help(0x3069)==L"Flametongue, 1 MP. Deal fire damage.","one MP modifier");
    table[skill+0x17]=0x10;
    check(help(0x3065)==L"Power Break. Lower Strength.","HP based cost is not MP");
    put(paine+0x434,0x2000u);
    check(help(0x3069)==L"Flametongue. Deal fire damage.","free casting omits MP");
    put(battleAddress(Ffx2Only::BattleActor),uint16_t{0});put(battleAddress(Ffx2Only::BattlePhase),uint8_t{0});
    table=original;
}

void leblancItemChecks() {
    // The saved inventory order differs from the battle menu order.
    const auto items=memory[ItemText];
    memory[ItemText]=kernelTable(0x43,0xa0,{{0x2000,{"Potion","Adds two blue beads."}},
        {0x2001,{"Hi-Potion","Adds five blue beads."}},
        {0x2006,{"Phoenix Down","Resets a fallen marker."}}});
    const auto ids=address(0x9ffe50),counts=address(0xa00050),reserved=address(0x9f847c);
    memory[ids]={0,0x20,6,0x20,1,0x20};memory[ids].resize(68*2);
    memory[counts]={41,6,1};memory[counts].resize(68);
    put(reserved,uint16_t{0});
    setCharacter(0x10,0x10f1,"Ormi",130,130);
    setCharacter(0x11,0x10f7,"Logos",100,100);
    setCharacter(0x12,0x10fc,"Leblanc",120,120);
    call(Ffx2Only::BattleTargetInit,1,0x3000);
    check(target(1u<<0x10)==L"Ormi" && target(1u<<0x11)==L"Logos" && target(1u<<0x12)==L"Leblanc",
        "identify each boss without disclosing hidden HP");
    check(help(0x3001)==L"Item","switch from targeting to Item");
    call(Ffx2Only::BattleCommandHelp,0x2000);
    memory[counts][0]=40;
    check(drain()==L"Potion, 41. Adds two blue beads.","first item owns the count at focus");
    check(help(0x2000).empty(),"idle item ticks do not repeat");
    check(help(0x2001)==L"Hi-Potion, 1. Adds five blue beads.","second item finds stock by ID");
    setSetting(Setting::AutoDetail,0);
    check(help(0x2006)==L"Phoenix Down, 6" && speechq::repeatLine==L"Phoenix Down, 6. Resets a fallen marker.",
        "revive count remains in the headline with Autodetail off");
    put(reserved,uint16_t{0x2000});
    check(help(0x2000)==L"Potion, 39","one reserved item is unavailable to the next actor");
    put(reserved,uint16_t{0x2001});
    check(help(0x2001)==L"Hi-Potion, 0","last copy already reserved");
    memory.erase(reserved);
    check(help(0x2006)==L"Phoenix Down","partial inventory cannot invent a count");
    memory.erase(ids);memory.erase(counts);memory[ItemText]=items;
    setCharacter(0x10,0x1001,"Goon",600,600);
    setSetting(Setting::AutoDetail,1);
}
