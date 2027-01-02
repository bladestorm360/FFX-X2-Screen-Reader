namespace lmFixture {
using K=Ffx2Only;
void install(bool optionalMismatch=false) {
    uint8_t floor[]={0xb8,0,0,0,0,0x99};
    const uint32_t relocated=static_cast<uint32_t>(ptr(0x9f2638));
    std::memcpy(floor+1,&relocated,4);
    const uint8_t battle[]={0x55,0x8b,0xec,0x83,0xec,0x58},level[]={0x55,0x8b,0xec,0x83,0xec,0x24},
        hp[]={0x55,0x8b,0xec,0x56,0x8b,0x75};
    std::memcpy(reinterpret_cast<void*>(ptr(0x2018b0)),hp,sizeof hp);
    std::memcpy(reinterpret_cast<void*>(ptr(0x1b85f0)),floor,sizeof floor);
    std::memcpy(reinterpret_cast<void*>(ptr(0x1fb010)),battle,sizeof battle);
    check(!installFfx2LastMission(),"incomplete signatures refuse LM readers");
    std::memcpy(reinterpret_cast<void*>(ptr(0x1feac0)),level,sizeof level);
    const uint8_t exp[]={0x55,0x8b,0xec,0x83,0xec,0x30};
    std::memcpy(reinterpret_cast<void*>(ptr(0x1fe050)),exp,sizeof exp);
    const uint8_t terrain[]={0x55,0x8b,0xec,0x8b,0x45,0x08,0x99,0x56};
    std::memcpy(reinterpret_cast<void*>(ptr(0x1a0af0)),terrain,sizeof terrain);
    std::memcpy(reinterpret_cast<void*>(ptr(0x1de7b0)),lm::PopupCode,sizeof lm::PopupCode);
    const uint8_t panel[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x8b,0x5d,0x08,0x56};
    const uint8_t object[]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57};
    const uint8_t lookup[]={0x55,0x8b,0xec,0xff,0x75,0x10,0x8b,0x45,0x08};
    uint8_t message[]={0x8b,0x0d,0,0,0,0};
    const auto stack=static_cast<uint32_t>(ptr(0xa498d0));
    std::memcpy(message+2,&stack,4);
    std::memcpy(reinterpret_cast<void*>(target(K::PanelUpdate)),panel,sizeof panel);
    std::memcpy(reinterpret_cast<void*>(target(K::LmObjectText)),object,sizeof object);
    std::memcpy(reinterpret_cast<void*>(target(K::LmLookup)),lookup,sizeof lookup);
    std::memcpy(reinterpret_cast<void*>(target(K::LmMessage)),message,sizeof message);
    const auto original=sites.size();
    const K required[]={K::LmFloorWrite,K::LmBattle,K::LmLevel,K::LmHpWrite,K::LmExp,
        K::PanelUpdate,K::LmObjectText,K::LmLookup,K::LmMessage};
    for(const auto key:required) {
        const auto saved=read<uint8_t>(target(key));
        put(target(key),uint8_t{0xcc});
        check(!installFfx2LastMission() && sites.size()==original,"a mismatch installs no part of Last Mission");
        put(target(key),saved);
    }
    failedHook=ffx2HookId(ffx2Rva(K::LmLookup));
    check(!installFfx2LastMission() && sites.size()==original,"attachment refusal withdraws all Last Mission listeners");
    failedHook=0;
    if(optionalMismatch) put(target(K::LmPopup),uint8_t{0xcc});
    check(installFfx2LastMission(),"install relocated dungeon hooks even if an optional prologue differs");
    for(const auto key:required)
        check(sites.count(ffx2HookId(ffx2Rva(key)))==1,"required dungeon listener is installed");
    check(sites.count(ffx2HookId(ffx2Rva(K::LmTerrainCheck)))==1,"matching terrain listener is installed");
    check((sites.count(ffx2HookId(ffx2Rva(K::LmPopup)))!=0)==!optionalMismatch,"popup listener requires its own matching prologue");
}
void drain() {
    if(packet.empty()) return;
    auto bytes=std::move(packet);packet.clear();
    owner=false;receivers.at(packetDomain)(header,bytes);owner=true;
}
template<class Fn> void call(K key,Fn native,uintptr_t argument=0) {
    packet.clear();spoken.clear();Event e{};e.epoch=epoch;e.args[0]=argument;
    const auto site=sites.at(ffx2HookId(ffx2Rva(key)));
    if(site.before) site.before(e);
    native();
    if(site.after) site.after(e);
    drain();
}
uintptr_t table(unsigned type,unsigned first,unsigned last,unsigned stride) {
    const auto p=ptr(0x940000+type*0x2000);
    put(ptr(0x9f6388)+4*type,p);
    const uint32_t tableHeader[]={1,0,0,first,last,stride,(last-first+1)*stride,32};
    std::memcpy(reinterpret_cast<void*>(p),tableHeader,sizeof tableHeader);return p+32;
}
void floors(uintptr_t root) {
    auto floor=table(8,1,80,2);
    for(unsigned i=0;i<80;++i) {put(floor+i*2,uint16_t(i*2));put(floor+160+i*2,uint8_t(0x31+i%26));}
    const std::string alphabet=" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?,/:.()-@_";
    auto font=alphabet;
    for(unsigned i=0;i<118;++i) font+="\xc3\xa9";
    std::memcpy(reinterpret_cast<void*>(ptr(0x930000)),font.data(),font.size());put(target(K::Charset),ptr(0x930000));
    put(ptr(0x9f2638),root);put(ptr(0xa49740),2u);
    call(K::LmFloorWrite,[]{});check(spoken.empty(),"main game ignores dungeon hooks");
    put(ptr(0x9c5570),uint8_t{1});
    for(unsigned i=1;i<=80;++i) {
        put(ptr(0xa49740),2*i);call(K::LmFloorWrite,[]{});
        check(spoken==std::wstring(1,wchar_t(L'A'+(i-1)%26)),"whole floor comes from its loaded record");
    }
    call(K::LmFloorWrite,[]{});check(spoken.empty(),"repeated setter is silent");
    check(lmFloorRecord(9)==104 && lmFloorRecord(3)==101 && lmFloorRecord(159)==179,"half floors use records 101-179");
    check(!lmFloorRecord(0) && !lmFloorRecord(1) && !lmFloorRecord(161) && !lmFloorRecord(162),"unbound floor values have no record");
    put(ptr(0xa49740),3u);call(K::LmFloorWrite,[]{});check(spoken.empty(),"missing half floor record is silent");
    put(ptr(0xa49740),162u);call(K::LmFloorWrite,[]{});check(spoken.empty(),"unbound floor number stays silent");
    put(ptr(0xa49740),2u);navigationCaptureAllowed=false;call(K::LmFloorWrite,[]{});
    navigationCaptureAllowed=true;call(K::LmFloorWrite,[]{});
    check(spoken==L"A","refused floor capture is retried");
}
void descriptions() {
    const unsigned families[]={2,5,6,7,9};
    for(auto family:families) {
        const auto record=table(family,1,1,12);
        const uint16_t id=static_cast<uint16_t>((family<<12)|1);
        put(record+4,uint16_t{2});put(record+8,uint16_t{4});
        put(record+12,uint8_t{0x31});put(record+14,uint8_t{0x32});put(record+16,uint8_t{0x33});
        uint8_t out[4]{};
        if(family==2) check(!captureFfx2LmText(id,4,out,sizeof out),"item parameter is not a short description");
        else check(captureFfx2LmText(id,4,out,sizeof out)==2 && out[0]==0x32,"effect or message help");
        if(family==9) check(!captureFfx2LmText(id,8,out,sizeof out),"message has no third string");
        else check(captureFfx2LmText(id,8,out,sizeof out)==2 && out[0]==0x33,"item, dress, accessory and trap detail");
    }
}
void commands() {
    const auto cmd=table(3,19,19,0x44);
    const unsigned fields[]={LmCommandName,LmCommandSecondLabel,LmCommandHelp};
    for(unsigned i=0;i<3;++i) {
        put(cmd+i*8,uint16_t(i*2));put(cmd+0x44+i*2,uint8_t(0x31+i));
    }
    uint8_t out[4]{};
    for(unsigned i=0;i<3;++i) {
        check(captureFfx2LmText(0x3013,fields[i],out,sizeof out)==2 && out[0]==0x31+i,
            "command ID 19 has distinct name, second label and help");
        check(!captureFfx2LmText(0x3014,fields[i],out,sizeof out) && !captureFfx2LmText(0xb013,fields[i],out,sizeof out),
            "absent record and unknown type do not fall back");
    }
    check(!captureFfx2LmText(0x3013,2,out,sizeof out),"an unknown command parameter is not text");
    put(cmd-16,20u);
    check(!captureFfx2LmText(0x3013,0,out,sizeof out),"one record cannot cover a two-record range");
    put(cmd-16,19u);
    put(cmd-4,0u);
    check(!captureFfx2LmText(0x3013,0,out,sizeof out),"a record overlapping the header is invalid");
}
void browse(unsigned key,bool shift=false) {
    packet.clear();spoken.clear();speechCalls.clear();(shift?shifted:keys).at(key)(shift);drain();
    pumpLmBrowserName();drain();
}
void browser(uintptr_t root) {
    const auto item=table(2,0x24,0x24,8),monster=table(1,1,1,8);
    put(item+8,uint8_t{0x31});put(monster+8,uint8_t{0x32});
    const auto obj=[&](unsigned slot,unsigned id,int x,int z,bool explored) {
        const auto entry=root+0x7770+slot*0x40;
        put(entry+0x26,uint16_t(id));put(entry+0x20,int16_t(x));put(entry+0x24,int16_t(z));
        put(entry+0x36,uint8_t{1});
        if(x<0 || x>=64 || z<0 || z>=64) return;
        const auto row=root+0x72e0+8*z;
        const auto mask=uint64_t{1}<<x,bits=read<uint64_t>(row);
        put(row,explored?bits|mask:bits&~mask);
    };
    obj(0,1,2,2,true);obj(1,0x1001,5,6,true);obj(127,0x2024,2,3,true);
    obj(2,0x2024,1,0,false);obj(3,0x1001,-1,1,true);
    obj(6,0x1001,1,2,true);
    put(root+0x7770+6*0x40+0x36,uint8_t{0}); // Map off despite a discovered cell.
    put(root+0x50e0+64,uint8_t{1}); // Inside targeting range, outside the discovered map.
    check(guards.at(VK_OEM_3)() && guards.at(VK_OEM_6)() && guards.at('P')() && guards.at(VK_OEM_5)(),
        "browser and route keys activate in the dungeon");
    check(guards.at('M')(),"position available in a dungeon");
    const auto rotation=root+0x7770+0x28;
    const wchar_t* headings[]={L"Z -1",L"X +1, Z -1",L"X +1",L"X +1, Z +1",
        L"Z +1",L"X -1, Z +1",L"X -1",L"X -1, Z -1"};
    for(int16_t i=0;i<8;++i) {
        put(rotation,i);browse('M');
        check(spoken==std::wstring(L"X 2, Z 2, facing ")+headings[i],"eight signed grid directions");
    }
    for(const int16_t invalid:{int16_t{-1},int16_t{8},int16_t{256}}) {
        put(rotation,invalid);browse('M');
        oneSpeech(L"X 2, Z 2","invalid rotation never wraps to a valid heading");
    }
    put(rotation,int16_t{4});
    browse('M',true);
    check(spoken.find(L"Ahead, Z +1: object")!=spoken.npos && spoken.find(L"enemy")==spoken.npos,
        "adjacent review includes explored objects only");
    browse(VK_OEM_5);oneSpeech(L"Select a destination first.","route needs a browsed row");
    browse(VK_OEM_3);headingAndRow(L"2 All",L"A, 1 step, Z +1","explored destinations nearest first, including last slot");
    browse(VK_OEM_6);oneSpeech(L"B, 4 steps, X +3, Z +4, 2 of 2","next dungeon object");
    browse('P');oneSpeech(L"B: 4 steps, X +3, Z +4","distance counts grid moves with axis offsets");
    browse(VK_OEM_4);oneSpeech(L"A, 1 step, Z +1, 1 of 2","previous dungeon object");
    browse(VK_OEM_5);oneSpeech(L"Route to A: Z +1.","route walks discovered cells to the selected row");
    keys.at('P')(false);drain();speechCalls.clear();
    obj(127,0x2024,2,5,true);pumpLmBrowserName();drain();
    oneSpeech(L"A: 3 steps, Z +3","selected distance uses the latest visible position");
    keys.at('P')(false);drain();speechCalls.clear();
    obj(127,0x2024,2,6,false);pumpLmBrowserName();drain();
    check(speechCalls.empty(),"movement into an unexplored cell before name capture retires the row");
    obj(127,0x2024,2,3,true);
    keys.at('P')(false);drain();speechCalls.clear();
    put(root+0x7770+127*0x40+0x36,uint8_t{0});pumpLmBrowserName();drain();
    check(speechCalls.empty(),"map-off transition before name capture retires the row");
    obj(127,0x2024,2,3,true);
    put(ptr(0x9f6388)+8,uintptr_t{0});
    browse('P');check(speechCalls.empty(),"an unresolved ID cannot produce a guessed category row");
    put(ptr(0x9f6388)+8,item-32);
    obj(4,0x7001,2,3,true);obj(5,0xa001,2,3,true);
    put(root+0x7770+4*0x40+0x36,uint8_t{0});
    browse(VK_OEM_3);headingAndRow(L"2 All",L"A, 1 step, Z +1","unproven trap reveal and other-object names stay silent");
    obj(4,0x7001,2,3,true);obj(5,0x8001,3,2,true);obj(6,0x8002,4,2,true);
    obj(7,0x8003,3,2,true);
    const auto messages=table(9,10,11,8);
    put(messages,uint16_t{0});put(messages+8,uint16_t{2});
    put(messages+16,uint8_t{0x34});put(messages+17,uint8_t{0});
    put(messages+18,uint8_t{0x35});put(messages+19,uint8_t{0});
    browse('M',true);
    check(spoken.find(L"trap")==spoken.npos && spoken.find(L"elevator")!=spoken.npos &&
        spoken.find(L"teleporter")==spoken.npos,"nearby map markers exclude nonadjacent exits");
    browse(VK_OEM_3);headingAndRow(L"5 All",L"D, 1 step, X +1","even a mapped trap is withheld");
    browse('P');oneSpeech(L"D: 1 step, X +1","distance review skips the withheld trap");
    browse(VK_OEM_6,true);headingAndRow(L"category: Exit, 3",L"D, 1 step, X +1","elevator label uses message ten");
    browse(VK_OEM_6);oneSpeech(L"Exit, 1 step, X +1, 2 of 3","another type 8 exit is named Exit");
    browse(VK_OEM_6);oneSpeech(L"E, 2 steps, X +2, 3 of 3","teleporter uses message eleven");
    browse(VK_OEM_4,true);
    for(unsigned i=4;i<=7;++i) obj(i,0,0,0,false);
    browse(VK_OEM_3);
    keys.at('P')(false);drain();speechCalls.clear();
    navigationCaptureAllowed=false;pumpLmBrowserName();drain();
    navigationCaptureAllowed=true;pumpLmBrowserName();drain();
    oneSpeech(L"A: 1 step, Z +1","a refused name packet is retried on the next tick");
    keys.at('P')(false);drain();speechCalls.clear();
    put(ptr(0xa49740),4u);call(K::LmFloorWrite,[]{});
    speechCalls.clear();pumpLmBrowserName();drain();
    check(speechCalls.empty(),"the new floor retires an outstanding label");
    browse(VK_OEM_6,true);check(spoken==L"category: Exit, 0","same category cycle as field browser");
    browse(VK_OEM_6);oneSpeech(L"No Exits","an empty category answers Next");
    browse(VK_OEM_4,true);
    for(unsigned i=1;i<128;++i) obj(i,0x2024,int(i%64),int(i/64),true);
    for(unsigned pass=0;pass<2;++pass) {
        const auto start=std::chrono::steady_clock::now();
        browse(VK_OEM_3);
        check(speechCalls.size()==2 && speechCalls[0].text==L"127 All","busy floor yields all populated slots");
        std::printf("LM 127 objects %s key through first named row %.3f ms (synchronous fixture owners)\n",
            pass?"warm":"cold",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
    }
    // Each key advances selection even when the next native name pump hasn't run.
    for(unsigned i=0;i<3;++i) {keys.at(VK_OEM_6)(false);drain();}
    speechCalls.clear();pumpLmBrowserName();drain();
    check(speechCalls.size()==1 && spoken.find(L"4 of 127")!=spoken.npos,"rapid navigation speaks the latest selected row");
    keys.at('P')(false);drain();speechCalls.clear();
    put(target(K::LmDungeon),uintptr_t{0});observeLmDungeon();
    put(target(K::LmDungeon),root);observeLmDungeon();
    pumpLmBrowserName();drain();
    check(speechCalls.empty(),"leaving and reentering before name capture retires the old label");
}
void messages() {
    const auto label=ptr(0x970500);
    put(label,uint8_t{0x31});put(label+1,uint8_t{0x32});
    const auto popup=sites.find(ffx2HookId(0x1de7b0));
    check(popup!=sites.end(),"optional message hook available");
    auto display=[&](uintptr_t argument,uintptr_t shown) {
        put(ptr(0xa49740),argument);
        Event event{};event.epoch=epoch;spoken.clear();packet.clear();logged.clear();
        popup->second.before(event);
        put(ptr(0x16c9ce8),shown);
        popup->second.after(event);
        put(label,uint8_t{0x33});
        drain();
        put(label,uint8_t{0x31});
    };
    display(label,label);check(spoken==L"AB","committed popup owns the encoded line");
    display(label,label);check(spoken==L"AB","a repeated action speaks its popup again");
    display(label,label+1);check(spoken.empty(),"replaced message pointer rejected");
    put(ptr(0x16c9ca6),uint8_t{6});
    display(label,label);check(spoken==L"AB","the previous dismissal phase does not hide a new popup");
    put(ptr(0x16c9ca6),uint8_t{1});
    put(ptr(0xa49740),6u);call(K::LmFloorWrite,[]{});
    display(label,label);check(spoken==L"AB","the same pointer on another floor is a new popup");
    navigationCaptureAllowed=false;display(label+1,label+1);
    navigationCaptureAllowed=true;display(label+1,label+1);
    check(spoken==L"B","queue refusal does not consume a new popup");
    const auto longLine=label+0x100;
    writeText(longLine,std::string(128,'A').c_str(),0);
    display(longLine,longLine);
    check(spoken.empty() && logged.find("popup")!=logged.npos && logged.find("128")!=logged.npos,
        "overlong popup logs the capture bound on preparation without partial speech");
    put(ptr(0x9c5570),uint8_t{0});display(label,label);
    check(spoken.empty(),"shared code cannot leak dungeon messages to main game");
    put(ptr(0x9c5570),uint8_t{1});
}
void vitals(uintptr_t root) {
    const auto node=ptr(0x970000),player=node+0x100;
    put(ptr(0x16caa48),node);put(node,player);put(node+8,0x1001u);
    put(player+4,17u);put(player+8,2u);put(player+0x10,5);put(player+0x14,50);put(player+0x18,60);
    call(K::LmBattle,[&]{put(player+0x14,19);});check(spoken==L"HP 19/60","post-attack HP from first player node");
    call(K::LmBattle,[]{});check(spoken.empty(),"unchanged HP silent");
    call(K::LmBattle,[&]{put(player+0x14,50);});check(spoken==L"HP 50/60","healing updates current HP");
    call(K::LmBattle,[&]{put(player+0x14,19);put(player+4,18u);});check(spoken.empty(),"replaced UID has no comparable HP");
    call(K::LmLevel,[&]{put(player+0x10,6);});check(spoken==L"Level 6","post-level change");
    call(K::LmLevel,[&]{put(player+0x10,7);put(player+0x18,61);});check(spoken==L"Level 7. HP 19/61","max HP and level change together");
    const auto stats=sites.at(ffx2HookId(ffx2Rva(K::LmBattle)));
    Event outer{},inner{};outer.epoch=inner.epoch=epoch;
    speechCalls.clear();packet.clear();stats.before(outer);stats.before(inner);put(player+0x14,11);
    stats.after(inner);drain();stats.after(outer);drain();
    check(speechCalls.size()==1 && spoken==L"HP 11/61","nested hooks speak one final HP change");
    speechCalls.clear();stats.before(outer);put(player+0x10,8);stats.before(inner);put(player+0x14,17);
    stats.after(inner);drain();stats.after(outer);drain();
    check(speechCalls.size()==2 && speechCalls.front().text==L"HP 17/61" && spoken==L"Level 8",
        "a nested HP announcement cannot swallow an outer level change");
    const auto dress=node+0x200,floorDress=node+0x300;
    put(player,dress);put(dress,floorDress);put(dress+4,0xcu);put(dress+8,0x5001u);put(dress+0x28,16);put(dress+0x2c,16);
    put(floorDress+4,0xdu);put(floorDress+8,0x5002u);put(floorDress+0x28,20);put(floorDress+0x2c,20);
    call(K::LmBattle,[&]{put(dress+0x28,13);});check(spoken==L"HP 13/16","worn dress HP is the player HUD HP");
    call(K::LmBattle,[&]{put(dress+0x28,10);});check(spoken==L"HP 10/16","later dress damage");
    call(K::LmBattle,[]{});check(spoken.empty(),"unchanged dress HP silent");
    call(K::LmBattle,[&]{put(player,floorDress);});check(spoken==L"Dress lost. HP 17/61","losing the dress says so and returns the HUD to the head");
    call(K::LmBattle,[]{});check(spoken.empty(),"an unworn dress never owns the HUD");
    call(K::LmHpWrite,[&]{put(player+0x14,18);},player);check(spoken.empty(),"HP regeneration through the writer stays silent");
    call(K::LmHpWrite,[&]{put(player+0x14,15);},player);check(spoken==L"HP 15/61","an HP loss after the battle call speaks");
    call(K::LmHpWrite,[&]{put(node+0x14,3);},node);check(spoken.empty(),"monster HP writes are skipped");
    put(player,dress);put(dress+0x28,10);
    call(K::LmHpWrite,[&]{put(dress+0x28,8);},dress);check(spoken==L"HP 8/16","dress damage through the writer");
    call(K::LmHpWrite,[&]{put(dress+0x28,0);},dress);check(spoken==L"Dress lost. HP 15/61","a dress at 0 HP is lost before it leaves the list");
    put(player,floorDress);call(K::LmBattle,[]{});check(spoken.empty(),"the later removal of a lost dress stays silent");
    // Battle hits from the result block; the head node 0x1001 is a monster.
    const auto result=node+0x800,block=result+0xf0;
    put(node+4,40u);put(node+0x14,9);put(ptr(0x16cc838),result);put(result+0xec,1u);put(block+0xc0,uint8_t{1});
    put(block,4u);put(block+4,40u);
    call(K::LmBattle,[&]{put(node+0x14,5);});check(spoken==L"B 4 damage","a hit on a monster speaks its damage");
    put(block,9u);call(K::LmBattle,[&]{put(node+0x14,0);});
    check(spoken==L"B 9 damage","the killing blow reports damage and leaves defeat wording to the EXP award");
    const auto nodes=target(K::LmNodeHead);
    put(nodes,player);call(K::LmBattle,[]{});
    check(spoken==L"9 damage","a missing monster node still reports damage");
    put(nodes,node);
    const auto award=[&](uintptr_t receiver,uintptr_t monster,int exp) {
        packet.clear();spoken.clear();Event e{};e.epoch=epoch;e.args[0]=receiver;e.args[1]=monster;
        e.result=static_cast<uintptr_t>(exp);sites.at(ffx2HookId(ffx2Rva(K::LmExp))).after(e);drain();
    };
    award(player,node,4);check(spoken==L"B defeated. 4 EXP","the EXP award names the defeated enemy");
    const auto partner=node+0x200;put(partner+8,1u);
    award(partner,node,4);check(spoken.empty(),"another party member's award for the same enemy stays silent");
    award(player,node,4);check(spoken==L"B defeated. 4 EXP","a respawn reusing the UID is a new defeat");
    award(node,player,4);check(spoken.empty(),"only a monster defeated by the party is spoken");
    put(node+4,41u);award(player,node,0);check(spoken==L"B defeated","an enemy worth no EXP is still defeated");
    put(node+4,42u);put(node+8,0x1002u);
    award(player,node,4);check(spoken==L"Enemy defeated. 4 EXP","a missing monster name still reports defeat and EXP");
    put(node+4,40u);put(node+8,0x1001u);
    const auto tick=[&](uint16_t pad,int16_t facing,unsigned caller=0x1c3e12) {
        put(ptr(0xd93a90),pad);put(root+0x7770+0x28,facing);
        packet.clear();spoken.clear();Event e{};e.epoch=epoch;e.caller=ptr(caller);e.result=2;
        sites.at(ffx2HookId(ffx2Rva(K::LmTerrainCheck))).after(e);drain();
    };
    const auto cell=[&](int x,int z,uint8_t raw) {put(root+0xe0+x*64+z,raw);};
    put(root+0x7790,int16_t{5});put(root+0x7794,int16_t{6});
    cell(4,6,0x20);cell(5,5,0x20);cell(6,6,0x23);cell(5,7,0x20);
    tick(0,0);check(spoken.empty(),"a wall ahead with no press stays silent");
    tick(0x8000,0);check(spoken.empty(),"a press waits for the turn");
    tick(0,6);check(spoken==L"Wall","a tap into a wall cues once the turn finishes");
    tick(0x8000,6);tick(0x8000,6);check(spoken.empty(),"a held press cues once");
    tick(0,6);tick(0x8000,6);check(spoken==L"Wall","a new press repeats the cue");
    tick(0,6);tick(0x8000,6,0x1c419f);tick(0x8000,6,0x1c419f);check(spoken.empty(),"other terrain checks are ignored");
    tick(0,2);tick(0x2000,2);check(spoken.empty(),"an open square stays silent");
    tick(0,4);tick(0x1000,4);check(spoken==L"Wall","up faces Z plus");
    tick(0,0);tick(0x4000,0);check(spoken==L"Wall","down faces Z minus");
    cell(5,5,0x2a);tick(0,0);tick(0x4000,0);put(root+0x7794,int16_t{5});tick(0x4000,0);
    check(spoken.empty(),"a press that moved the player is not a wall bump");
    put(root+0x7790,int16_t{0});tick(0,6);tick(0x8000,6);check(spoken==L"Wall","the grid edge is a wall");
    tick(0,0);tick(0x8000,0);
    for(unsigned i=0;i<30;++i) tick(0,0);
    tick(0,6);check(spoken.empty(),"an unfinished turn expires after 30 frames");
    put(block,0x20000u);call(K::LmBattle,[]{});check(spoken==L"Miss","a missed attack");
    put(block,3u|(1u<<22));put(block+4,18u);call(K::LmBattle,[&]{put(player+0x14,14);});
    check(spoken==L"Critical, 3 damage taken. HP 14/61","a critical hit on the player is damage taken with the HUD HP");
    const auto command=node+0x600,slot40=root+0x7770+40*0x40+0x20;
    put(command+8,40u);put(slot40,int16_t{2});put(slot40+4,int16_t{5});put(slot40+6,uint16_t{0x1001});
    put(block,3u);call(K::LmBattle,[&]{put(player+0x14,11);},command);
    check(spoken==L"B, 2 steps, X +2. 3 damage taken. HP 11/61","a hit on the player names the attacker and its offset");
    put(slot40+6,uint16_t{0x1002});put(block,1u);call(K::LmBattle,[&]{put(player+0x14,10);},command);
    check(spoken==L"1 damage taken. HP 10/61","a map slot holding another object gives no attacker");
    put(slot40+6,uint16_t{0x1001});
    put(block,0x20000u);call(K::LmBattle,[]{});check(spoken==L"Enemy missed","an enemy miss");
    put(block,(1u<<19)|5u);put(block+4,40u);call(K::LmBattle,[]{});check(spoken.empty(),"MP and Gil kinds stay silent");
    put(block,4u);call(K::LmLevel,[]{});check(spoken.empty(),"level calls never reread the battle result");
    put(ptr(0x16cc838),uintptr_t{0});
    put(player,uintptr_t{0});
    call(K::LmBattle,[&]{put(player+0x14,10);put(ptr(0x9f2638),uintptr_t{0});});
    check(spoken.empty(),"leaving a dungeon during battle retires the HP update");
    put(ptr(0x9f2638),root);
    put(node,node);call(K::LmBattle,[&]{put(player+0x14,0);});check(spoken.empty(),"cyclic list fails closed");
    put(node,uintptr_t{0xfffffff0});call(K::LmBattle,[]{});check(spoken.empty(),"wrapped next pointer is rejected");
    const auto beforeLeaving=lmFloorVisit();
    put(ptr(0x9f2638),uintptr_t{0});check(!lmBrowserAvailable(),"outside dungeon keys pass through");
    check(lmFloorVisit()==beforeLeaving,"availability does not retire the dungeon visit");
    observeLmDungeon();
    check(lmFloorVisit()==beforeLeaving+1,"the native input update retires the visit on exit");
    observeLmDungeon();
    check(lmFloorVisit()==beforeLeaving+1,"another update outside the dungeon leaves the visit retired");
    check(!guards.at('P')() && !guards.at(VK_OEM_3)(),"dungeon keys pass through outside a dungeon");
    put(ptr(0x9c5570),uint8_t{0});
}
#include "ffx2_lm_grid_checks.inc"
#include "ffx2_lm_menu_checks.inc"
void run() {
    gridModel();routeLegs();frontierRows();packedResults();
    install();
    logCaptureHandler=[](const LogCapture& p) noexcept {
        check(!owner,"dungeon diagnostics belong to preparation");
        char text[512];p.formatter(p,text,sizeof text);logged=text;
    };
    const auto root=ptr(0x910000);
    floors(root);commands();descriptions();messages();browser(root);vitals(root);
    lmMenus::dungeonMenus();
    logCaptureHandler=nullptr;
    put(target(K::LastMissionFlag),uint8_t{1});
    put(target(K::LmDungeon),uintptr_t{0});
    sceneData();
    check(!x2nav::fieldWorld(),"a stale main-story field cannot stand in for Last Mission");
    const auto chunk=ptr(Chunk);
    put(chunk,31412u);put(chunk+0x34,uint16_t{77});
    std::memcpy(reinterpret_cast<void*>(chunk+0x200),"lmev0300",sizeof("lmev0300"));
    x2nav::Pose pose;
    check(x2nav::fieldWorld() && x2nav::fieldPose(pose),"the verified island uses the existing field navigation");
    put(target(K::LmDungeon),root);
    check(!x2nav::fieldWorld() && !x2nav::fieldPose(pose),"dungeon entry withdraws the island field owner");
    put(target(K::LastMissionFlag),uint8_t{0});
}
}
