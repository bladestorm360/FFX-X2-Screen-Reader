namespace {
void arenaCaptureFixtures() {
    const int oldAuto=setting(Setting::AutoDetail),oldPage=read<int>(address(0xd2a088));
    const auto oldFocus=read<uintptr_t>(address(0xd2a084));
    constexpr unsigned entries=0x2450000,buffer=0x2456000,result=0x2457100;
    constexpr unsigned focus=entries,title=entries+0x138,footer=title+0x138;
    constexpr unsigned badge=footer+0x138,neighbor=badge+0x138;
    set<uintptr_t>(0xd2a084,address(focus));set<uint16_t>(0xd2ca90+0xba,307);scene=11;
    auto font=[&](unsigned entry,int id,int x,int y,const char* text,unsigned parent=0x36f960) {
        set<uint8_t>(entry,0);set<int16_t>(entry+6,static_cast<int16_t>(y));set<int16_t>(entry+0x16,static_cast<int16_t>(id));
        if(text) encoded(buffer,text);
        Event e;e.rva=read<int>(address(0x8416b0))==8?0x4e52b0:0x4e52e0;
        e.parentRva=parent;e.edi=address(entry);e.epoch=generation();e.args[2]=address(buffer);e.args[3]=x;e.args[4]=y;
        for(const auto& listener:listeners[e.rva]) if(listener.leave) listener.leave(e);
    };
    auto draw=[&](const std::function<void()>& parts) {
        event(0x36f960,0,parts);
        ZeroMemory(reinterpret_cast<void*>(address(buffer)),4096);
        drainCopiedTextForTest();
    };
    // The badge draw takes (output, integer, x, y, style). Its SPS2 program
    // can submit a number without producing any digit glyphs for the font.
    auto number=[&](unsigned entry,int id,int x,int y,int value,unsigned parent=0x36f960) {
        set<uint8_t>(entry,0);set<int16_t>(entry+0x16,static_cast<int16_t>(id));
        Event e;e.rva=read<int>(address(0x8416b0))==8?0x4f3300:0x4f3280;
        e.parentRva=parent;e.edi=address(entry);e.epoch=generation();
        e.args[1]=value;e.args[2]=x;e.args[3]=y;
        for(const auto& listener:listeners[e.rva]) if(listener.leave) listener.leave(e);
    };
    for(int kind:{8,11}) {
        set<int>(0x8416b0,kind);set<int>(0xd2a088,0);setSetting(Setting::AutoDetail,0);
        set<int>(result,1);event(0x375df0,0);
        draw([&]{font(title,12,374,9,"Monster Arena");});
        expect(L"Monster Arena","title-only opening frame is spoken");
        check(said.back().second,"opening title interrupts earlier speech");
        auto area=[&]{font(focus,8,101,89,"Besaid");font(footer,40,155,355,"Confirm or exit");};
        draw(area);expect(L"Besaid","title-only frame retains pending focus");
        check(!said.back().second,"first row in a later frame queues after the title");
        auto n=said.size();draw(area);check(said.size()==n,"idle Arena draw stays silent");
        check(readSelectionDetail(),"area footer can be reviewed");drainCopiedTextForTest();expect(L"Confirm or exit","manual footer survives buffer reuse");
        setSetting(Setting::AutoDetail,1);event(0x376220,address(result));draw(area);
        expect(L"Confirm or exit","Autodetail reads current footer");
        setSetting(Setting::AutoDetail,0);

        CopiedControls bindings;prepareCopiedControlSnapshot(bindings);
        const auto names=copiedControlContext(bindings);
        auto footerText=[&](int page) {
            std::wstring text=L"Select: "+names.glyphs[0x41]+L" "+names.glyphs[0x44];
            return text+(page==18?L" Next: "+names.glyphs[0x42]:L" Back: "+names.glyphs[0x48])+L" Exit: "+names.glyphs[0x32];
        };
        auto controls=[&](int page) {
            unsigned pos=buffer;
            auto label=[&](const char* s) {encoded(pos,s);pos+=static_cast<unsigned>(std::strlen(s));};
            auto button=[&](uint8_t b) {set<uint8_t>(pos++,0x0b);set<uint8_t>(pos++,b);};
            label("Select: ");button(0x41);button(0x44);
            label(page==18?" Next: ":"  Back: ");button(page==18?0x42:0x48);
            label(page==18?"  Exit: ":"   Exit: ");button(0x32);set<uint8_t>(pos++,3);set<uint8_t>(pos,0);
        };
        // GNM/GCM use y355 for the footer; GXM uses y383. Page 18 has
        // seven rendered names and badges, page 19 has two, in asset order.
        auto row=[&](int page,int nameId,int count) {
            set<int>(0xd2a088,page);set<int16_t>(focus+0x16,static_cast<int16_t>(nameId));
            constexpr int firstPage[]={1555,1566,1551,1557,1558,1563,1564,1552,1567,1569,1570,1560,1561,1554};
            constexpr int lastPage[]={1576,1572,1573,1575};
            const auto ids=page==18?firstPage:lastPage;
            const int size=page==18?14:4,base=page==18?1551:1572;
            const bool consoleLayout=kind==8; // Exercise GNM/GCM and GXM geometry.
            draw([&]{
                font(title,12,412,20,"Monster Arena");
                font(neighbor,9,60,40,"Here is what you have caught");
                font(footer,page==18?11:10,-100,355,"Hidden footer");
                font(neighbor,40,155,355,"Wrong page controls");
                for(int i=0;i<size;++i) {
                    const int id=ids[i],index=(id-base)/3;
                    const int y=consoleLayout?93+index*38:71+index*42;
                    if((id-base)%3==0) font(id==nameId?focus:neighbor,id,consoleLayout?118:108,y,"Unknown");
                    else number(id==nameId+1?badge:neighbor,id,consoleLayout?238:258,y+(consoleLayout?1:3),id==nameId+1?count:0);
                }
                number(neighbor,nameId+1,238,94,8,0x36f580);
                number(neighbor,nameId+1,-100,94,7);
                controls(page);font(footer,page==18?11:10,consoleLayout?185:145,consoleLayout?355:383,nullptr);
            });
        };
        n=said.size();row(18,1551,0);
        check(said.size()==n+2 && said[n].first==L"Unknown, 0" && said.back().first==footerText(18),
            "script transition to captured list speaks first row, zero and visible page-one footer");
        n=said.size();keys['I'](false);drainCopiedTextForTest();
        check(said.size()==n+1 && said.back().first==footerText(18),"I repeats the page-one controls on open");
        for(int id=1554;id<=1569;id+=3) {
            n=said.size();event(0x376220,address(result));row(18,id,0);
            check(said.size()==n+1 && said.back().first==L"Unknown, 0","seven empty rows retain separate focus and zero counts");
        }
        event(0x376220,address(result));row(18,1569,10);
        expect(L"Unknown, 10","last row speaks only its submitted two-digit badge");
        n=said.size();event(0x376220,address(result),[&]{set<int>(0xd2a088,19);});row(19,1572,1);
        check(said.size()==n+2 && said[n].first==L"Unknown, 1" && said.back().first==footerText(19),
            "right speaks the second page's first badge and Back footer with Autodetail off");
        event(0x376220,address(result));row(19,1575,0);
        expect(L"Unknown, 0","last row on page two");
        keys['I'](false);drainCopiedTextForTest();
        expect(footerText(19).c_str(),"manual footer follows page and row");
        event(0x376220,address(result));
        draw([&]{
            font(focus,1575,108,113,"Unknown");
            const uint8_t controls[]={0x0b,0x41,0x0b,0x44,0};
            std::memcpy(reinterpret_cast<void*>(address(buffer)),controls,sizeof(controls));
            font(footer,10,145,383,nullptr);
        });
        expect(L"Unknown","a name drawn without a numeric submission has no inferred count");
        check(readSelectionDetail(),"rendered native button glyphs remain reviewable");drainCopiedTextForTest();
        check(said.back().first==names.glyphs[0x41]+L" "+names.glyphs[0x44],
              "adjacent Up and Down button glyphs have an audible word boundary");
        setSetting(Setting::AutoDetail,1);n=said.size();row(18,1569,2);
        check(said.size()==n+2 && said[n].first==L"Unknown, 2" && said.back().first==footerText(18),
            "returning to page one announces its footer exactly once");
        event(0x376220,address(result));
        event(0x36f960,0,[&]{font(focus,1569,108,323,"Old focus");});
        n=said.size();resetSelectionDetail();drainCopiedTextForTest();check(said.size()==n,"retirement rejects queued focus");
        set<int>(result,2);event(0x376220,address(result));draw(area);check(said.size()==n,"closed list stays silent");
    }
    set<uint16_t>(0xd2ca90+0xba,35);event(0x375df0,0);auto n=said.size();
    draw([&]{font(focus,8,71,61,"Unrelated");});check(said.size()==n,"ordinary Help has its own producer");
    set<int>(0xd2a088,oldPage);set<uintptr_t>(0xd2a084,oldFocus);
    setSetting(Setting::AutoDetail,oldAuto);resetSelectionDetail();set<uint16_t>(0xd2ca90+0xba,0);set<int>(0x8416b0,0);scene=0;
    std::puts("PASS: Arena focused badge, both captured pages, drawn footers, title-only opening, manual review and close.");
}
}
