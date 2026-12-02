void fieldNumberFixture() {
    // Home's arithmetic lock opens TK slot 2 with four displayed digits.
    constexpr unsigned slot=2;
    alignas(4) uint8_t window[0x100]{}, cursor[0x20]{};
    const auto w=reinterpret_cast<uintptr_t>(window), c=reinterpret_cast<uintptr_t>(cursor);
    write<uintptr_t>(address(0x14676b0)+slot*4,w);write<uintptr_t>(address(0x1468a50)+slot*4,c);
    write<uint16_t>(w+0x1c,2);write<uint16_t>(w+0x2c,2);write<uint8_t>(c+5,4);
    write<uintptr_t>(w+0x94,caption(L"Password:"));
    Event draw;draw.rva=0x4b5f60;draw.args[0]=slot;draw.epoch=generation();
    auto render=[&] {enter(draw);leave(draw);};
    Event open;open.rva=0x4b8980;open.args[0]=slot;enter(open);leave(open);
    check(!said.empty() && said.back()==L"Password:", "field number keeps the native password prompt");
    auto count=said.size();
    enter(draw);write<uint8_t>(c+1,1);leave(draw);
    check(said.size()==count+1 && said.back()==L"0, digit 1 of 4. 0 0 0 0", "initial field number keeps leading zeroes");
    render();check(said.size()==count+1,"stationary number has no repeat");
    write<uint8_t>(c+2,1);render();
    check(said.back()==L"0, digit 2 of 4. 0 0 0 0","moving between equal digits reports focus");
    write<int>(c+0xc,700);render();
    check(said.back()==L"7, digit 2 of 4. 0 7 0 0","vertical edit reports the newly displayed value");
    write<int>(c+0xc,10000);render();
    check(said.back()==L"9, digit 2 of 4. 9 9 9 9","number uses the renderer's width limit");
    // A queued edit must retire when the window closes before worker consumption.
    count=said.size();write<int>(c+0xc,800);
    listeners[draw.rva].enter(draw);listeners[draw.rva].leave(draw);
    Event close;close.rva=0x4b8510;close.args[0]=slot;
    listeners[close.rva].leave(close);drainSpeechDomainsForTest();
    check(said.size()==count,"closed password drops its pending digits");
    write<uint8_t>(c+1,2);render();check(said.size()==count,"submitted number is silent");
    write<uintptr_t>(address(0x14676b0)+slot*4,0);write<uintptr_t>(address(0x1468a50)+slot*4,0);
    // Yojimbo's field offer uses TK slot 3 and the seven-digit marker 0x56.
    constexpr unsigned offer=3;
    write<uintptr_t>(address(0x14676b0)+offer*4,w);write<uintptr_t>(address(0x1468a50)+offer*4,c);
    write<uintptr_t>(w+0x94,caption(L"How much will you pay?"));
    write<uint8_t>(c+1,0);write<uint8_t>(c+2,2);write<uint8_t>(c+5,7);write<int>(c+0xc,250000);
    open.args[0]=draw.args[0]=offer;enter(open);leave(open);
    enter(draw);write<uint8_t>(c+1,1);leave(draw);
    check(said.back()==L"5, digit 3 of 7. 0 2 5 0 0 0 0","seven-digit field offer uses the same displayed cursor and amount");
    close.args[0]=offer;leave(close);
    write<uintptr_t>(address(0x14676b0)+offer*4,0);write<uintptr_t>(address(0x1468a50)+offer*4,0);
    resetMessages();
    std::puts("PASS: field password prompt, leading zeroes, digit focus, edits and close retirement.");
}
