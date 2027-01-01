// Synthetic records and panels. None of these labels come from the archive.
namespace lmMenus {
template<class T> void put(uintptr_t target,T value) {
    auto& bytes=lmMenuMemory[target];bytes.resize(sizeof value);
    std::memcpy(bytes.data(),&value,sizeof value);
}
std::vector<uint8_t> kernelTable(unsigned last,unsigned stride,
                                const std::map<unsigned,std::pair<std::string,std::string>>& rows) {
    const unsigned pool=32+(last+1)*stride;
    std::vector<uint8_t> bytes(pool+4096);
    const uint32_t table[]={1,0,0,0,last,stride,(last+1)*stride,32};
    std::memcpy(bytes.data(),table,sizeof table);
    unsigned offset=0;
    constexpr std::string_view Font=" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?,/:.()-@_";
    for(const auto& [key,labels]:rows) {
        const unsigned record=key&0x0fff;
        check(record<=last,"synthetic record fits its table");
        const std::string* text[]={&labels.first,&labels.second};
        for(unsigned field=0;field<2;++field) {
            const auto word=static_cast<uint16_t>(offset);
            std::memcpy(bytes.data()+32+record*stride+4*field,&word,2);
            for(char c:*text[field]) bytes[pool+offset++]=static_cast<uint8_t>(0x30+Font.find(c));
            bytes[pool+offset++]=0;
        }
    }
    return bytes;
}
template<class Fn> void frame(Ffx2Only key,uintptr_t panel,Fn game) {
    Event e{};e.epoch=epoch;e.args[0]=panel;
    const auto hook=sites.at(ffx2HookId(ffx2Rva(key)));
    hook.before(e);game();hook.after(e);
}
template<class Fn> std::wstring say(Ffx2Only key,uintptr_t panel,Fn game) {
    spoken.clear();speechq::repeatLine.clear();frame(key,panel,game);drain();return spoken;
}
void dungeonMenus() {
    constexpr uintptr_t MenuText=0x3700000;
    const auto at=[](Ffx2Only key){return target(key);};
    put(at(Ffx2Only::MenuTextSpaces)+12+8,MenuText);
    const auto autoDetail=[](bool enabled){autodetail=enabled;};
    using K=Ffx2Only;
    const auto panel=[](unsigned n){return address(0x16c9a00+n*0x60);};
    const auto open=[&](unsigned n,unsigned callback,unsigned count) {
        auto& p=lmMenuMemory[panel(n)];p.assign(0x60,0);p[5]=1;p[6]=1;
        p[0x1e]=static_cast<unsigned char>(count);
        const auto selector=address(callback);
        std::memcpy(p.data()+0x3c,&selector,4);
    };
    const auto focus=[&](unsigned n,unsigned row) {
        return say(K::PanelUpdate,panel(n),[&]{lmMenuMemory[panel(n)][8]=static_cast<unsigned char>(row);});
    };
    const auto table=[&](unsigned kind,unsigned stride,unsigned field,const char* title,const std::string& detail) {
        const auto dest=0x3200000+kind*0x10000;
        put(at(K::LmTables)+kind*4,dest);
        auto& t=lmMenuMemory[dest];t=kernelTable(96,stride,{{1,{title,detail}}});
        if(field!=4) std::memcpy(t.data()+32+stride+field,t.data()+32+stride+4,2);
    };
    const auto root=0x3000000u;
    put(at(K::LmDungeon),root);
    table(9,8,4,"Pack","Inspect pack.");
    put(address(0x946a18),0x9001u);
    put(address(0x946a18)+12,0x9001u);
    put(address(0x946a18)+16,0x9002u);
    open(3,0x179890,7);
    autoDetail(0);
    put(at(K::LastMissionFlag),uint8_t{1});
    Event shared{};shared.epoch=epoch;shared.args[0]=panel(3);
    shared.before[0]=11;shared.before[1]=12;shared.before[2]=13;
    const auto panelHook=sites.at(ffx2HookId(ffx2Rva(K::PanelUpdate)));
    panelHook.before(shared);
    check(shared.before[0]==11 && shared.before[1]==12 && shared.before[2]==13,
        "the Last Mission listener preserves the garment grid's saved state");
    check(focus(3,0)==L"Pack" && speechq::repeatLine==L"Pack. Inspect pack.","dungeon menu uses selected message and F11 help");
    check(focus(3,0).empty(),"stationary dungeon panel stays quiet");
    navigationCaptureAllowed=false;
    check(focus(3,3).empty(),"queue refusal leaves the row pending");
    navigationCaptureAllowed=true;
    check(focus(3,0)==L"Pack","returning to an invalidated row can read it again");
    frame(K::PanelUpdate,panel(3),[&]{lmMenuMemory[panel(3)][8]=3;});
    open(18,0x1768e0,8);
    check(focus(18,1).empty(),"an unresolved new panel retires the previous panel's queued row");
    autoDetail(1);
    check(focus(3,3)==L"Pack. Inspect pack.","non-contiguous menu ID comes from the selector array");
    check(focus(3,7).empty(),"cursor past count is silent");
    lmMenuMemory[panel(3)][4]=1;
    check(focus(3,0).empty(),"covered dungeon panel is silent");
    lmMenuMemory[panel(3)][4]=0;
    check(focus(3,0)==L"Pack. Inspect pack.","uncover restores dungeon focus");
    open(3,0x179891,7);
    check(focus(3,1).empty(),"wrong selection callback is rejected");
    open(20,0x176cd0,3);put(address(0x946ef0)+8,0x9001u);
    lmMenuMemory[0x3290000]=kernelTable(96,8,{{1,{"Pack","Inspect pack."}},{0x20,{"Stereo",""}},{0x21,{"Mono",""}}});
    put(address(0xa0e718)+8,1u);put(address(0x946f10)+2*4,0x9021u);put(address(0x946f10)+3*4,0x9020u);
    check(focus(20,2)==L"Pack, Stereo. Inspect pack.","dungeon Config uses its own array and speaks the stored value");
    put(address(0xa0e718)+8,0u);
    check(focus(20,2)==L"Pack, Mono. Inspect pack.","a changed Config value speaks the row again");
    open(20,0x176cd0,4);put(address(0x946ef0)+12,0x9001u);put(address(0xa0e718)+12,1u);
    check(focus(20,3)==L"Pack, option 2. Inspect pack.","unlabeled Vibration value speaks its option number");
    open(21,0x176df0,2);lmMenuMemory[panel(21)][0x10]=2;
    check(focus(21,1)==L"Stereo","Config value list names the option");
    check(focus(21,0)==L"Mono","Config value list follows the cursor");
    lmMenuMemory[panel(21)][0x10]=3;
    check(focus(21,1)==L"Option 2","unlabeled Config value list speaks the option number");
    lmMenuMemory[panel(21)][0x10]=4;
    check(focus(21,0).empty(),"Config value list rejects an unknown parent row");
    open(19,0x179770,2);put(address(0x946ee0),0x9001u);
    check(focus(19,0)==L"Pack. Inspect pack.","sort menu uses its own array");
    open(16,0x176550,16);
    table(5,0x28,8,"Cloth",std::string(310,'D'));
    put(address(0x9f2638+0x338),1u);
    put(address(0x9f2638+0x318),uint16_t{0x5001});
    check(focus(16,0)==L"Cloth. "+std::wstring(310,L'D'),"long dress description survives worker preparation");
    check(focus(16,1).empty(),"row beyond built command list is silent");
    open(22,0x1791b0,8);
    put(root+0x10470,1u); // Fixture records start at 1.
    table(0,0x28,4,"Yuna","Carefree.");
    check(focus(22,1)==L"Yuna. Carefree.","status row 1 names the player record with its short text");
    table(5,0x28,4,"Cloth","Light.");
    const auto nested=[&](unsigned n,unsigned key,unsigned caller,unsigned id,int cursorAfter=-1,int cursorBefore=-1) {
        return say(K::PanelUpdate,panel(n),[&] {
            auto hook=sites.find(ffx2HookId(key));
            if(hook==sites.end()) return;
            if(cursorBefore>=0) lmMenuMemory[panel(n)][8]=static_cast<unsigned char>(cursorBefore);
            put(at(K::LmArgument),id);
            Event e{};e.epoch=epoch;e.caller=address(caller);
            e.parentRva=ffx2HookId(ffx2Rva(K::PanelUpdate));e.args[0]=id>>12;e.args[1]=id&0xfff;
            hook->second.before(e);
            if(cursorAfter>=0) lmMenuMemory[panel(n)][8]=static_cast<unsigned char>(cursorAfter);
        });
    };
    table(2,0x3c,8,"Hammer","Break a lock.");
    open(4,0x178a40,20);
    check(nested(4,0x162cf0,0x178b4a,0x2001).empty(),"arbitrary item lookup cannot announce a selection");
    check(nested(4,0x162cf0,0x178b49,0x2001)==L"Hammer. Break a lock.","item focus resolves the native UID result");
    check(nested(4,0x162cf0,0x178b49,0x2001).empty(),"unchanged item stays quiet");
    check(focus(4,1).empty(),"unresolved next row never reuses last item");
    table(6,0x34,8,"Ring","Steady grip.");
    check(nested(4,0x162cf0,0x178b49,0x6001)==L"Ring. Steady grip.","accessory focus and description");
    autoDetail(0);
    check(nested(4,0x162cf0,0x178b49,0x2001,2)==L"Hammer" &&
        speechq::repeatLine==L"Hammer. Break a lock.","item lookup before cursor write speaks the returned row and help");
    check(focus(4,2).empty() && nested(4,0x162cf0,0x178b49,0x2001).empty(),
        "late cursor write leaves the final row settled");
    autoDetail(1);
    check(nested(4,0x162cf0,0x178b49,0x6001,-1,3)==L"Ring. Steady grip.",
        "item lookup after cursor write speaks the returned row");
    check(nested(4,0x162cf0,0x178b49,0x2001,5,4).empty(),"a transient cursor cannot label the final row");
    check(nested(4,0x162cf0,0x178b49,0x6001,20).empty(),"late cursor past count rejects the lookup");
    check(focus(4,3).empty(),"a rejected lookup never carries into another update");
    table(3,0x44,8,"(D)Spin","Hit twice.");
    open(18,0x1768e0,8);
    check(nested(18,0x203960,0x176b1c,0x3001)==L"Spin. Hit twice.","ability callback reads second label");
    check(focus(18,1).empty(),"missing callback retires old ability");
    check(nested(18,0x203960,0x176b1c,0x2001).empty(),"wrong table is rejected");
    lmMenuMemory[0x3230000][32+0x44+0x2a]=6;
    check(nested(18,0x203960,0x176b1c,0x3001)==L"Spin, 6 MP. Hit twice.","ability row speaks its MP cost");
    {
        auto& t=lmMenuMemory[0x3230000];t=kernelTable(96,0x44,{{0x13,{"(P)Staccato","Shoot."}}});
        std::memcpy(t.data()+32+0x13*0x44+8,t.data()+32+0x13*0x44+4,2);
        auto& player=lmMenuMemory[0x3480000];player.assign(0x200,0);
        const uint32_t links[]={0,0,0x0001};std::memcpy(player.data(),links,sizeof links);
        player[0x184]=10;
        put(at(K::LmNodeHead),0x3480000u);
        check(nested(18,0x203960,0x176b1c,0x3013)==L"Staccato, 10 bullets. Shoot.","Staccato speaks the bullet count");
        put(at(K::LmNodeHead),0u);
        nested(18,0x203960,0x176b1c,0x3001); // Retire the Staccato row so it speaks again.
        check(nested(18,0x203960,0x176b1c,0x3013)==L"Staccato. Shoot.","Staccato without a player node omits bullets");
    }
    open(5,0x178700,20);
    check(nested(5,0x203960,0x17891c,0x9001)==L"Pack. Inspect pack.","selected action resolves message table");
    const auto exitMessages=0x3290000u;
    lmMenuMemory[exitMessages]=kernelTable(96,8,{{10,{"Lift","Inspect lift."}},{15,{"Ascend","Go up."}},{71,{"---",""}}});
    open(17,0x1782d0,2);
    check(nested(17,0x163bb0,0x178683,0x900a)==L"Lift. Inspect lift.","underfoot exit uses its selected message");
    open(15,0x177f60,4);
    check(nested(15,0x163bb0,0x178250,0x900f)==L"Ascend. Go up.","elevator action follows native row substitution");
    check(nested(15,0x163bb0,0x1782cc,0x9047)==L"Unavailable","disabled save action cannot promise a save");
    check(nested(15,0x163bb0,0x1782cc,0x900a).empty(),"underfoot labels cannot leak into exit commands");
    // Owner 0x100 carries a dress and a hammer and wears the dress in slot 0.
    const auto node=[&](uintptr_t at,uint32_t next,uint32_t uid,uint32_t id) {
        auto& m=lmMenuMemory[at];m.assign(0x200,0);
        const uint32_t links[]={next,uid,id};std::memcpy(m.data(),links,sizeof links);
    };
    node(0x3400000,0x3401000,0x100,0x0001);
    node(0x3401000,0x3402000,0x200,0x5001);
    node(0x3402000,0,0x201,0x2001);
    put(at(K::LmNodeHead),0x3400000u);
    put(root+0x10478,0x100u);
    {
        auto& ownerNode=lmMenuMemory[0x3400000];
        const uint32_t items[]={2,0x200,0x201};std::memcpy(ownerNode.data()+0xb0,items,sizeof items);
        const uint32_t worn[]={0x200,~0u,~0u,~0u,~0u};std::memcpy(ownerNode.data()+0x154,worn,sizeof worn);
    }
    table(5,0x28,8,"Cloth","Light.");
    lmMenuMemory[exitMessages]=kernelTable(96,8,{{0x27,{"Complete!",""}},{0x2a,{"None",""}},{0x2c,{"Remove",""}}});
    const auto mode=address(0x9f2638+0x258);
    put(mode,1u);open(9,0x176ec0,2);
    check(focus(9,1)==L"Hammer. Break a lock.","dress picker names the committed row");
    check(focus(9,0)==L"Cloth. Light.","dress picker moving back names the first row");
    put(mode,2u);open(9,0x176ec0,3);
    check(focus(9,1)==L"Hammer. Break a lock.","worn-slot picker keeps rows on their slots");
    check(focus(9,0)==L"Cloth. Light.","worn-slot picker row 0 is inventory slot 0");
    check(focus(9,2)==L"Remove","worn-slot picker ends with Remove");
    open(9,0x176ec0,21);
    check(focus(9,20)==L"Remove","Remove alone on the last page is spoken");
    // Layout 8 pages ten rows; moving between pages names the new page.
    lmMenuMemory[panel(9)][0x18]=8;lmMenuMemory[panel(9)][0x1c]=10;
    check(focus(9,1)==L"Page 1 of 3. Hammer. Break a lock.","page change names the page and the row");
    check(focus(9,0)==L"Cloth. Light.","moving within a page does not repeat the page");
    lmMenuMemory[panel(9)][0x18]=0;lmMenuMemory[panel(9)][0x1c]=0;
    {const uint32_t uid=~0u;std::memcpy(lmMenuMemory[0x3400000].data()+0xb4+3*4,&uid,4);}
    check(focus(9,3)==L"Empty","blank picker row says Empty like the item box");
    put(mode,0u);
    check(focus(9,1).empty(),"other picker modes still need a native lookup");
    open(11,0x178d40,6);
    check(focus(11,0)==L"Cloth. Light.","dress slot names the worn dress");
    check(focus(11,1)==L"None","empty dress slot is spoken");
    check(focus(11,5)==L"Complete!","dress slots end with Complete");
    open(4,0x178a40,5);
    check(focus(4,1)==L"Hammer. Break a lock.","item box resolves the raw cursor row");
    {const uint32_t uid=~0u;std::memcpy(lmMenuMemory[0x3400000].data()+0xb4+2*4,&uid,4);}
    check(focus(4,2)==L"Empty","unused item box slot is empty");
    {const uint32_t uid=~0u;std::memcpy(lmMenuMemory[0x3400000].data()+0xb4,&uid,4);}
    check(focus(4,0)==L"Empty","item box row with no UID is empty");
    check(focus(4,1)==L"Hammer. Break a lock.","item box row after a hole keeps its item");
    {const uint32_t uid=0x200u;std::memcpy(lmMenuMemory[0x3400000].data()+0xb4,&uid,4);}
    put(root+0x10478,0x200u);
    check(focus(11,0).empty(),"only a type 0 owner has dress slots");
    lmMenuMemory[exitMessages]=kernelTable(96,8,{{0x58,{"Confirm changes?",""}}});
    lmMenuMemory[MenuText]=kernelTable(0x93,8,{{0x1092,{"Yes",""}},{0x1093,{"No",""}}});
    open(25,0x1799b0,1); // The live panel count byte stays 1.
    check(focus(25,0)==L"Confirm changes? Yes","dress confirmation leads with its prompt");
    check(focus(25,1)==L"No","dress confirmation moves to No");
    check(focus(25,0)==L"Yes","dress confirmation keeps the prompt to its first row");
    open(25,0x1799b1,2);
    check(focus(25,1).empty(),"other panel 25 callbacks stay silent");
    lmMenuMemory[exitMessages]=kernelTable(96,8,{{0x3f,{"Overall Status","Displaying Overall Status"}}});
    put(at(K::LmNodeHead),0x3400000u);put(root+0x10478,0x100u);
    {
        const int32_t vitals[]={1,9,15,16,16,12};std::memcpy(lmMenuMemory[0x3400000].data()+0x10,vitals,sizeof vitals);
        const int16_t stats[]={6,5,7,6,10,2};std::memcpy(lmMenuMemory[0x3400000].data()+0x34,stats,sizeof stats);
        const int32_t earned=12;std::memcpy(lmMenuMemory[0x3400000].data()+0x8c,&earned,sizeof earned);
        // Worn Cloth: level 1, HP 16/16, bonus Physical Def. 1 and Accuracy 2.
        const int32_t dress[]={1,16,16};std::memcpy(lmMenuMemory[0x3401000].data()+0x24,dress,sizeof dress);
        const int16_t bonus[]={0,0,1,0,2,0};std::memcpy(lmMenuMemory[0x3401000].data()+0x30,bonus,sizeof bonus);
        // EXP table 0x13: level 1 needs 40.
        const auto exp=0x3200000+0x13*0x10000;
        put(at(K::LmTables)+0x13*4,exp);
        auto& t=lmMenuMemory[exp];t=kernelTable(96,8,{{1,{"",""}}});
        const uint16_t need=40;std::memcpy(t.data()+32+8+2,&need,sizeof need);
    }
    open(22,0x1791b0,8);
    check(focus(22,0)==L"Overall Status. Displaying Overall Status. Level 1, HP 9/15, MP 16/16. Cloth Lv. 1, HP 16/16. "
        L"Physical Att. 6, Magic 5, Physical Def. 8, Magic Def. 6, Accuracy 12, Evasion 2. EXP 12. EXP to next level 28",
        "overall status totals worn bonuses and reads EXP to next level");
    check(focus(22,1)==L"Yuna. Carefree.","status player row has no dress line");
    check(focus(22,2)==L"Cloth. Light. Lv. 1, HP 16/16","status dress slot 1 adds the worn dress level and HP");
    put(root+0x10478,0x200u);focus(22,7);
    check(focus(22,0)==L"Overall Status. Displaying Overall Status","overall status without a player node keeps its label");
    put(at(K::LmNodeHead),0u);
    table(9,8,4,"Pack","Inspect pack.");
    open(3,0x179890,7);
    frame(K::PanelUpdate,panel(3),[]{});
    check(!packet.empty(),"focus waiting on preparation");
    lmMenuMemory[panel(3)][6]=5;
    check(focus(3,0).empty(),"closing panel cancels queued selection");
    lmMenuMemory[panel(3)][6]=1;
    put(at(K::LastMissionFlag),uint8_t{0});
    check(focus(3,0).empty(),"main story cannot read a dungeon panel");
    put(at(K::LastMissionFlag),uint8_t{1});
    put(at(K::LmDungeon),0u);
    check(focus(3,3).empty(),"no dungeon means no dungeon speech");
    put(at(K::LastMissionFlag),uint8_t{0});
    lmMenuMemory.clear();
}
}
