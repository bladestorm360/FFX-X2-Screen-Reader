void chapterThreeRectangles() {
    chapterRectangles([](const auto& box) {
        box("bsyt0000",29349,33,25,3,0x10,4,L"Cloister of Trials",L"Exit");
        box("bsyt0100",691996,75,54,6,0x20,2,L"Cloister encounter",L"Event");
        box("klyt0900",12225,33,26,3,0x10,4,L"Lift down",L"Event");
        box("klyt0000",104618,125,85,3,0x10,4,L"Tree jump",L"Event");
        box("klyt0300",66051,63,60,3,0x10,4,L"Monks' chamber 1",L"Exit");
        box("klyt1500",29800,39,28,3,0x10,4,L"Blue flame 2",L"Event");
        box("djyt0300",67978,54,43,6,0x20,2,L"Antechamber",L"Exit");
        box("djyt0600",27448,60,42,3,0x28,5,L"Lift down",L"Event");
        box("djyt0600",27448,60,41,3,0x28,5,L"Lift up",L"Event");
        box("djyt0600",27448,60,43,3,1,2,L"Altar 1",L"Event");
        box("djyt0600",27448,60,44,3,1,2,L"Altar 2",L"Event");
        box("djyt0600",27448,60,45,3,1,2,L"Altar 3",L"Event");
        box("djyt0600",27448,60,46,3,1,2,L"Altar 4",L"Event");
        box("mihn0000",160770,77,63,6,0x20,2,L"Machina encounter 1",L"Event");
        box("bika0300",177835,80,41,3,0x10,4,L"Marnela",L"Event");
        box("bika0300",177835,80,59,3,0x10,4,L"Cactuar mother 9",L"Event");
        box("nagi0400",30340,31,27,3,0x10,4,L"Cavern rescue",L"Event");
        box("mtgz0001",60364,31,25,3,0x10,4,L"Mountain teleporter",L"Exit");
        box("mtgz0601",7444,32,14,3,0x10,4,L"Cave teleporter 2",L"Event");
        box("djyt0600",27448,60,47,3,1,2,L"Altar 5",L"Event");
    });
}

void chapterThreeNames() {
    chapterNames([](const auto& named) {
        named("hiku2902",66959,57,8,1,"f067",L"CommSphere",L"Event");
        named("bsyt0000",29349,33,11,1,"n095",L"Beclem",L"NPC");
        named("bsyt0100",691996,75,4,1,"c102",L"Wakka",L"NPC");
        named("bsyt0100",691996,75,37,1,"f002",L"Treasure Chest",L"Treasure Chest");
        named("bsyt0100",691996,75,53,5,"",L"Wakka rescue",L"Event");
        named("ptkl2100",192010,126,102,5,"",L"Gate diversion",L"Event");
        named("klyt1500",29800,39,10,1,"f095",L"Sphere",L"Event");
        named("mtgz1001",17951,21,19,5,"",L"Summit confrontation",L"Event");
        named("djyt0600",27448,60,8,1,"n190",L"Altar instructions",L"NPC");
        named("klyt0000",104618,125,113,5,"",L"Pilgrimage Road via treetops",L"Exit");
        named("djyt0900",17708,19,14,2,"",L"Antechamber",L"Exit");
        named("luca0100_u",90891,80,20,1,"n046",L"Sphere Break rules",L"NPC");
        named("luca0100_u",90891,80,66,2,"",L"Luca outskirts",L"Exit");
        named("mihn0500",65060,51,7,1,"m082",L"Machina 2",L"Event");
        named("mihn0500",65060,51,7,1,"m078",L"Machina 2",L"Event");
        named("kino1200",50996,30,14,1,"n154",L"Maroda",L"NPC");
        named("genk0100",139197,62,25,1,"n195",L"Spectator 3",L"NPC");
        named("guad0800",104964,87,8,1,"n157",L"Maechen",L"NPC");
        named("kami0300",212949,65,32,1,"m107",L"Cactuar",L"Event");
        named("maca0000",53971,44,38,5,"",L"Agency defense",L"Event");
        named("stbv0200",82220,57,24,1,"n155",L"Pacce",L"NPC");
        named("mtgz1301",80962,99,63,1,"f002",L"Treasure Chest",L"Treasure Chest");
        named("zkrn0100",73339,77,24,1,"n063",L"Shinra",L"NPC");
        named("nagi0500",54608,63,15,1,"n030",L"Tourist 15",L"NPC");
    });
}
