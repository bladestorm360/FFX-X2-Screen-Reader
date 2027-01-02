// Installed ATEL header, prologues, English charset and pages, with synthetic
// native addresses and sprite state. No game bytes in the source tree.
constexpr uintptr_t MapChunk=0x51000000,MapWorker=0x52000000,MapStack=0x53000000,Layers=0x54000000;
// Public fixtures construct only the script identity fields used by the native reader.
void syntheticMapData() {
    memory[address(0x335340)]={0x55,0x8b,0xec,0xff,0x75,0x10,0xff,0x75,0x08,0xe8,0x92,0x35,0xff,0xff,0,0};
    memory[address(0x3350a0)]={0x55,0x8b,0xec,0xff,0x75,0x10,0xff,0x75,0x08,0xe8,0x32,0x38,0xff,0xff,0,0};
    memory[address(0x313a30)]={0x55,0x8b,0xec,0x53,0x56,0xff,0x75,0x10,0x8b,0x75,0x08,0x56,0xe8,0x9f,0x4e,0x01};
    memory[address(0x32a970)]={0x55,0x8b,0xec,0xa1,0,0,0,0,0xf6,0,0x80,0x75,0x0d,0,0,0};
    auto& chunk=memory[MapChunk];chunk.resize(0xd84);
    auto field=[&](unsigned offset,auto value) {std::memcpy(chunk.data()+offset,&value,sizeof value);};
    field(0,185430u);field(0xc,0x7d4u);field(0x30,0xd84u);field(0x34,uint16_t{34});
    std::memcpy(chunk.data()+0x7d4,"missionsel",sizeof("missionsel"));
    for(const auto local:{0u,22u,23u,26u,27u,28u,29u,30u,31u}) {
        const auto offset=0x100u+0x34u*local;
        field(0x38+4*local,offset);field(offset,static_cast<uint16_t>(local?4:1));
    }
}
bool mapData(const char* path) {
    if(!path) {syntheticMapData();return true;}
    std::ifstream input(path,std::ios::binary);
    auto load=[&](uintptr_t where,unsigned size) {
        auto& bytes=memory[where];bytes.resize(size);
        input.read(reinterpret_cast<char*>(bytes.data()),size);
    };
    for(auto rva:{0x335340u,0x3350a0u,0x313a30u,0x32a970u}) load(address(rva),16);
    load(MapChunk,0xd84);
    std::array<uint8_t,EnglishCharsetBytes> glyphs{};
    input.read(reinterpret_cast<char*>(glyphs.data()),sizeof glyphs);
    ffx2text::Charset font;
    if(!input || !ffx2text::parseCharset(glyphs.data(),glyphs.size(),font)) return false;
    const char* expected[]={"--Besaid Island Sphere Hunt-- Sphere waves coming from Besaid! Gather information in Besaid Village, and find that treasure sphere!",
        "Choose another location.","Analyzing hotspot information...","Displaying available mission data.",
        "Choose the Youth League or New Yevon.","","Select a destination.","Return to the bridge.","Return to the bridge?"};
    unsigned index=0;
    for(auto prompt:expected) {
        uint8_t text[256]{};
        if(!input.read(reinterpret_cast<char*>(text),sizeof text)) return false;
        const auto p=ffx2text::decodeFieldPage(text,sizeof text,font);
        check(p.valid && p.prompt==prompt,"Mission Select field prompt and details");
        if(index==5) check(p.selector && p.choices[0]=="Youth League HQ" && p.choices[1]=="New Yevon HQ","faction choices");
        if(index==8) check(p.selector && p.choices[0]=="Yes" && p.choices[1]=="No","return to bridge choices");
        ++index;
    }
    return input.peek()==std::char_traits<char>::eof();
}

void mapWorker(unsigned local) {
    put(MapWorker,MapChunk+read<uint32_t>(MapChunk+0x38+4*local));
    put(MapWorker+4,MapChunk);put(MapWorker+0x2e,static_cast<uint16_t>(local));
}
void mapEvent(unsigned rva,unsigned local,unsigned value) {
    mapWorker(local);
    const bool page=rva==0x313a30;
    put(MapStack,page?2u:1u);put(MapStack+4,page?1u:value);put(MapStack+8,value);
    put(MapStack+0x54,uint16_t{0x0101});
    Event e;e.epoch=epoch;e.args[0]=MapWorker;e.args[2]=MapStack;
    const auto& listener=installed.at(address(rva));
    if(listener.first) listener.first(e);
    if(listener.second) listener.second(e);
    check(read<unsigned>(MapStack)==(page?2u:1u),"Mission Select leaves VM operands intact");
}
constexpr uintptr_t layer(unsigned id){return Layers+id*0xc0;}
void variant(unsigned id,unsigned value){put(layer(id)+0x96,static_cast<uint16_t>(value));}
void mapRow(unsigned row,bool hotspot=false) {
    variant(10,row);put(layer(26)+0x10,114u+17*row);put(layer(30+row),hotspot?0u:1u);
    mapEvent(0x335340,30,10);
}
void hear(const std::wstring& line,bool interrupt=false) {
    spoken.clear();drain();
    check(spoken==line && (line.empty() || interrupted==interrupt),"exact map speech and interruption");
    if(spoken!=line) std::fwprintf(stderr,L"expected [%ls], got [%ls]\n",line.c_str(),spoken.c_str());
}
void travelChecks() {
    const auto& request=installed.at(address(0x32a970));
    const auto save=at(Ffx2Only::FieldSave);
    put(at(Ffx2Only::FieldController)+0x1c,MapWorker);
    auto travel=[&](unsigned caller,unsigned room,unsigned entrance,bool accepted=true) {
        put(save,uint16_t{176});mapWorker(0);
        Event e;e.caller=address(caller);e.args[0]=room;e.args[1]=entrance;e.epoch=++epoch;
        request.first(e);
        put(MapWorker+4,uintptr_t{}); // The controller disappears during native processing.
        if(accepted) {
            put(save+2,uint16_t{176});put(save,static_cast<uint16_t>(room));put(save+0xc,static_cast<uint8_t>(entrance));
        }
        request.second(e);
    };
    travel(0x3143d1,126,4,false);hear(L"");
    travel(0x3143d2,126,4);hear(L"");
    travel(0x314075,126,4);hear(L"");
    travel(0x3143d1,0x777,4);hear(L"");
    travel(0x314075,182,2);hear(L"Returning to the bridge.");
    travel(0x3143d1,126,4);hear(L"Traveling to Besaid Island.");
    travel(0x3143d1,74,2);hear(L"Traveling to Kilika Island.");
    travel(0x3143d1,275,0);hear(L"Traveling to Luca.");
    travel(0x3143d1,35,4);hear(L"Traveling to Mi'ihen Highroad.");
    travel(0x3143d1,44,0);hear(L"Traveling to Mushroom Rock Road.");
    travel(0x3143d1,48,7);hear(L"Traveling to Djose Temple.");
    travel(0x3143d1,58,1);hear(L"Traveling to Moonflow.");
    travel(0x3143d1,81,8);hear(L"Traveling to Guadosalam.");
    travel(0x3143d1,96,4);hear(L"Traveling to Thunder Plains.");
    travel(0x3143d1,141,0);hear(L"Traveling to Macalania Woods.");
    travel(0x3143d1,234,3);hear(L"Traveling to Bikanel Desert.");
    travel(0x3143d1,181,0);hear(L"Traveling to Bevelle.");
    travel(0x3143d1,105,0);hear(L"Traveling to Calm Lands.");
    travel(0x3143d1,179,4);hear(L"Traveling to Mt. Gagazet.");
    travel(0x3143d1,145,3);hear(L"Traveling to Zanarkand Ruins.");
}

void mapChecks() {
    if(!installed.count(address(0x335340))) {check(false,"Mission Select observes the committed sprite variant");return;}
    ++epoch;
    constexpr uintptr_t root=0x55000000,graphic=root+0x100,table=root+0x200;
    put(address(0x135427c),root);put(root,graphic);put(graphic+8,table);put(table+4,52u);put(table+8,Layers);
    for(unsigned i=0;i<52;++i) put(layer(i),0u);
    for(unsigned row=0;row<15;++row) variant(11+row,row);
    setSetting(Setting::MenuIndex,0);
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    mapEvent(0x335340,22,4);
    const auto captured=Clock::now();
    hear(L"Mission Select Menu.");
    const auto prepared=Clock::now();
    {
        // Chapter and completion come from the save, as the save header does.
        std::vector<unsigned char> image(0x21ec+0x4000);
        const std::uint16_t story=3400;const int points=525;
        std::memcpy(image.data()+0xbec,&story,2);std::memcpy(image.data()+0x138,&points,4);
        for(unsigned bit=0;bit<300;++bit) image[0x21ec+bit/8]|=static_cast<unsigned char>(1u<<bit%8);
        const auto save=at(Ffx2Only::FieldSave);const auto old=memory[save];
        memory[save]=image;
        mapEvent(0x335340,22,4);hear(L"Mission Select Menu. Chapter 3. Completed 45 %.");
        // Worker 29 shows LOCATION (layer 50, variant = row) after the title.
        variant(50,13);mapEvent(0x335340,29,50);hear(L"Location: Mt. Gagazet.");
        mapEvent(0x335340,22,50);hear(L"");
        variant(50,15);mapEvent(0x335340,29,50);hear(L"");
        put(layer(50),1u);mapEvent(0x335340,29,50);hear(L"");
        // Story 1200 is still chapter 1; no cleared bits clamps at 100 %.
        const std::uint16_t early=1200;std::memcpy(memory[save].data()+0xbec,&early,2);
        std::fill(memory[save].begin()+0x21ec,memory[save].end(),static_cast<unsigned char>(0));
        mapEvent(0x335340,22,4);hear(L"Mission Select Menu. Chapter 1. Completed 100 %.");
        memory[save]=old;
    }
    put(layer(43)+0x10,335u);put(layer(43)+0xc,-64);
    mapEvent(0x3350a0,27,43);hear(L"");
    put(layer(43)+0xc,0);mapEvent(0x3350a0,27,43);hear(L"Mt. Gagazet, Hotspot");
    mapEvent(0x3350a0,27,43);hear(L"");
    mapEvent(0x3350a0,22,43);hear(L"");
    mapEvent(0x335340,31,10);hear(L"");
    // The fixed row and Go! belong to different ATEL workers. Both must
    // survive a busy preparation queue, whichever worker draws first.
    for(bool rowFirst:{true,false}) {
        ++epoch;
        if(rowFirst) mapRow(13,true);
        const auto fixedRow=packet;
        mapEvent(0x313a30,23,163);
        variant(29,4);mapEvent(0x335340,23,29);
        const auto go=packet;
        if(!rowFirst) mapRow(13,true);
        if(rowFirst) packet=fixedRow;
        hear(L"Mt. Gagazet, Hotspot");
        packet=go;hear(L"Go!");
    }
    ++epoch;
    mapRow(0,true);hear(L"Besaid Island, Hotspot");
    mapRow(0,true);hear(L"");
    const wchar_t* labels[]={L"Besaid Island",L"Kilika Island",L"Luca",L"Mi'ihen Highroad",L"Mushroom Rock Road",
        L"Djose Temple",L"Moonflow",L"Guadosalam",L"Thunder Plains",L"Macalania Woods",L"Bikanel Desert",
        L"Bevelle",L"Calm Lands",L"Mt. Gagazet",L"Zanarkand Ruins"};
    const auto busy=Clock::now();
    for(unsigned row=0;row<15;++row) {
        put(layer(30+row)+0x10,114u+17*row);put(layer(30+row)+0xc,0);
        put(layer(30+row),0u);
        mapEvent(0x3350a0,27,30+row);hear(std::wstring(labels[row])+L", Hotspot");
        mapRow(row);hear(labels[row],true);
        mapRow(row,true);hear(std::wstring(labels[row])+L", Hotspot",true);
    }
    const auto allRows=Clock::now();
    for(unsigned i=0;i<5;++i) {
        variant(45,i);mapEvent(0x335340,26,45);
        hear(L"Difficulty, "+std::to_wstring(i+1)+L" of 5");
    }
    setSetting(Setting::MenuIndex,1);
    mapRow(0,true);hear(L"Besaid Island, 1 of 15, Hotspot",true);
    mapRow(14);hear(L"Zanarkand Ruins, 15 of 15",true);
    mapEvent(0x313a30,30,265);hear(L"");
    const auto warm=Clock::now();
    mapEvent(0x313a30,30,177);hear(L"Zanarkand Ruins, 15 of 15");
    const auto restored=Clock::now();
    const wchar_t* choices[]={L"Go!, 1 of 2",L"Cancel, 2 of 2",L"Mission, 1 of 2",L"Cancel, 2 of 2",
        L"Go!, 1 of 1",L"Mission 1, 1 of 3",L"Mission 2, 2 of 3",L"Cancel, 3 of 3"};
    for(unsigned option=0;option<8;++option) {
        const bool first=option==0 || option==2 || option==4 || option==5;
        if(first) {mapEvent(0x313a30,23,163);hear(L"");}
        variant(29,option);mapEvent(0x335340,option==4?23:28,29);hear(choices[option],!first);
    }
    mapRow(14);hear(L"Zanarkand Ruins, 15 of 15");
    setSetting(Setting::MenuIndex,0);
    const auto rapid=Clock::now();
    mapRow(1);const auto old=packet;
    for(unsigned i=2;i<=30;++i) mapRow(i%15);
    const auto lastMove=Clock::now();
    mapRow(1);
    const auto queued=Clock::now();
    const auto current=packet;packet=old;hear(L"");packet=current;hear(L"Kilika Island",true);
    const auto ready=Clock::now();
    const auto elapsed=[](auto duration){return std::chrono::duration<double,std::milli>(duration).count();};
    std::printf("Mission Select fixture ms: opening capture %.3f, prepared %.3f, warm return %.3f, "
        "15 reveals and both row states %.3f, 31 moves %.3f, final move %.3f, final snapshot age %.3f\n",
        elapsed(captured-start),elapsed(prepared-start),elapsed(restored-warm),elapsed(allRows-busy),
        elapsed(ready-rapid),elapsed(ready-lastMove),elapsed(ready-queued));
    mapRow(2);++epoch;hear(L"");
    variant(13,1);mapRow(2);hear(L"");variant(13,2);
    put(layer(26),1u);mapRow(2);hear(L"");put(layer(26),0u);
    put(table+4,51u);mapRow(2);hear(L"");put(table+4,52u);
    put(at(Ffx2Only::LastMissionFlag),uint8_t{1});mapRow(2);hear(L"");put(at(Ffx2Only::LastMissionFlag),uint8_t{0});
    memory[MapChunk][0x7d4]^=1;mapRow(2);hear(L"");memory[MapChunk][0x7d4]^=1;
    variant(29,8);mapEvent(0x335340,28,29);hear(L"");
    variant(29,4);mapEvent(0x335340,28,29);hear(L"");
    variant(29,0);mapEvent(0x335340,28,29);hear(L"Go!");
    variant(29,1);mapEvent(0x335340,28,29);hear(L"Cancel",true);
    mapRow(0);put(layer(10),1u);mapRow(1);hear(L"");put(layer(10),0u);
    mapRow(2);variant(13,1);hear(L"Luca"); // The worker only reads its scalar copy.
    travelChecks();
}
