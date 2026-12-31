void chapterFiveRectangles() {
    chapterRectangles([](const auto& box) {
        box("ikai0900",127239,172,81,3,0x10,4,L"Farplane Abyss",L"Exit");
        box("ikai0900",127239,172,64,3,0x28,5,L"Flame geyser 1",L"Event");
        box("ikai0900",127239,172,82,3,0x28,5,L"Stepping stones 1",L"Event");
        box("ikai1000",80881,29,27,6,0x20,2,L"Heart of the Farplane",L"Exit");
        box("wegn0000",220184,325,201,3,0x10,4,L"Melody fragment 1",L"Event");
        box("wegn0000",220184,325,202,3,1,2,L"Keyboard 1",L"Event");
        box("wegn0000",220184,325,209,3,1,2,L"Keyboard 2",L"Event");
        box("wegn0000",220184,325,217,3,1,2,L"Keyboard 3",L"Event");
        box("wegn0000",220184,325,176,3,0x20,6,L"Melody pedestal 1",L"Event");
        box("wegn0000",220184,325,199,3,0x20,6,L"Melody pedestal 7",L"Event");
        box("ptkl1900",133134,111,75,3,0x10,4,L"Residential area",L"Exit");
        box("mihn0400",244147,103,97,6,0x20,2,L"Fiend Colony",L"Exit");
        box("mihn0900",102348,198,96,3,1,2,L"Colony wall 1",L"Event");
        box("mihn0900",102348,198,127,3,1,2,L"Colony wall 32",L"Event");
        box("kino1200",50996,30,25,3,0x28,5,L"Den of Woe seal",L"Event");
        box("djyt0100",92551,56,43,3,1,2,L"Machina control",L"Event");
        box("guad0000",146121,71,53,3,0x10,4,L"Chateau entrance",L"Event");
        box("kami1100",333935,131,49,3,1,2,L"Code compendium",L"Event");
        box("kami1100",333935,131,50,3,1,2,L"Code wall 1",L"Event");
        box("kami1100",333935,131,65,3,1,2,L"Code wall 16",L"Event");
        box("bika0300",177835,80,64,3,0x10,4,L"Cactuar Hollow",L"Exit");
        box("bvyt0500",52100,65,57,6,0x20,2,L"Via Infinito",L"Exit");
        box("stbv0900",63111,38,33,6,0x20,2,L"Great Cloister lift",L"Exit");
        box("stbv1200",15588,42,18,3,0x20,6,L"Cloister mechanism 4",L"Event");
        box("stbv1400",17318,39,24,6,0x20,2,L"New Yevon headquarters",L"Exit");
        box("nagi0800",186881,102,72,3,0x28,5,L"Ruin Depths entrance",L"Event");
        box("nagi0900",191346,138,50,6,0x20,2,L"Depths gate 11",L"Event");
        box("mtgz0600",9652,33,14,3,0x10,4,L"Cave teleporter 1",L"Event");
    });
}

void chapterFiveNames() {
    chapterNames([](const auto& named) {
        named("hiku2904",84377,61,8,1,"n063",L"Shinra",L"NPC");
        named("ikai0900",127239,172,14,1,"f002",L"Treasure Chest",L"Treasure Chest");
        named("ikai1000",80881,29,11,1,"n303",L"Leblanc",L"NPC");
        named("wegn0000",220184,325,17,1,"m267",L"Survey the area",L"Event");
        named("wegn0000",220184,325,279,5,"",L"Vegnagun approach",L"Exit");
        named("bsil0000",123402,55,5,1,"n117",L"Datto",L"NPC");
        named("luca0600",34840,30,8,1,"n028",L"Outskirts pedestrian 6",L"NPC");
        named("luca0600",34840,30,8,1,"n036",L"Outskirts pedestrian 6",L"NPC");
        named("mihn0900",102348,198,17,1,"f002",L"Colony chest 1",L"Event");
        named("kino0100",81968,87,61,5,"",L"Tournament withdrawal",L"Event");
        named("djyt0800",38138,41,6,1,"n189",L"Experiment challenge",L"NPC");
        named("ptkl1900",133134,111,7,1,"n109",L"Pukara",L"NPC");
        named("guad0000",146121,71,27,1,"n109",L"Pukutak",L"NPC");
        named("mcfr0300",48619,41,4,1,"n161",L"Tromell",L"NPC");
        named("kami1100",333935,131,15,1,"f002",L"Treasure Chest",L"Treasure Chest");
        named("kami1100",333935,131,16,1,"f002",L"Cave chest",L"Event");
        named("bika0600",83583,70,65,5,"",L"Passage of Sand",L"Event");
        named("stbv1100",11181,33,17,2,"",L"Cloister descent 2",L"Exit");
        named("zkrn0100",73339,77,75,5,"",L"Tour group",L"Event");
        named("wegn0000",220184,325,219,2,"",L"Vegnagun",L"Exit");
        named("wegn0100",137397,88,68,2,"",L"Heart of the Farplane",L"Exit");
    });
}
