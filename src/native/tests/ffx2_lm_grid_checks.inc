void gridModel() {
    lm::Grid grid{};
    const auto add=[&](unsigned slot,int16_t x,int16_t z,uint16_t id) {
        grid.slots[slot]={x,0,z,id,0,1};
        grid.explored[z]|=uint64_t{1}<<x;
    };
    add(0,0,2,0);
    add(1,3,6,0x1001);
    add(2,0,1,0x7001);
    add(3,0,4,0x8001);
    add(4,1,2,0x1002);
    grid.slots[5]={63,0,63,0x1003,0,1};
    grid.slots[6]={-1,0,2,0x1003,0,1};
    grid.slots[7]={64,0,2,0x7001,0,1};
    grid.slots[2].mapOn=0;
    grid.slots[3].mapOn=0;
    unsigned withheld=0;
    auto rows=lm::destinations(grid,withheld);
    check(rows.size()==2 && !withheld,"exploration alone reveals neither stairs nor a trap");
    grid.explored[63]=uint64_t{1}<<63;
    check(lm::destinations(grid,withheld).size()==3,"last bit of the last discovery row is usable");
    grid.explored[63]=0;
    auto review=lm::position(grid,true);
    check(review.find(L"trap")==review.npos && review.find(L"elevator")==review.npos &&
        review.find(L"boundary")!=review.npos && review.find(L"enemy")!=review.npos,
        "adjacent review distinguishes map limits and hidden features");
    grid.slots[2].mapOn=1;
    grid.slots[3].mapOn=1;
    grid.rawTerrain[1*lm::MapWidth+1]=0x20;
    grid.facing=lm::Facing::PlusX;
    grid.explored[1]|=2;
    review=lm::position(grid,true);
    check(review.find(L"facing X +1")!=review.npos && review.find(L"trap")==review.npos &&
        review.find(L"wall")!=review.npos && review.find(L"elevator")==review.npos,
        "a discovered map-on trap stays silent in adjacent review");
    check(lm::destinations(grid,withheld).size()==3 && withheld==1,
        "a discovered map-on trap is withheld from the browser");
    {
        auto island=grid;
        island.slots[8]={0,0,3,0x8005,0,1};
        island.explored[3]|=1;
        check(lm::category(island.slots[8])==1 && lm::destinations(island,withheld).size()==4 && withheld==1,
            "any visible type 8 object, such as the tower entrance, is an exit");
    }
    check(lm::terrain(0x20)==lm::Tile::Wall && lm::terrain(0x23)==lm::Tile::Floor &&
        lm::terrain(0x2a)==lm::Tile::Floor && lm::terrain(0x41)==lm::Tile::Unknown,"terrain bytes map to wall and floor");
    grid.explored[1]&=~uint64_t{2};
    check(lm::tileText(grid,0)==L"wall","an undiscovered wall beside the player is still a wall");
    grid.explored[1]|=2;
    grid.slots[2].id=0x2001;
    nav::DeferredBrowser browser;
    const auto choose=[&](nav::BrowseAction action) {
        return browser.select(action,lm::destinations(grid,withheld),[](const std::wstring&){});
    };
    check(choose(nav::BrowseAction::List) && browser.count==4 && browser.row.id==0x2001 &&
        browser.row.distance==1 && !withheld,"nearest item ahead of a tied enemy by slot");
    check(choose(nav::BrowseAction::Next) && browser.row.id==0x1002,"nearest enemy follows tied item");
    check(choose(nav::BrowseAction::Next) && browser.row.id==0x8001 && browser.row.distance==2,
        "elevator counts as an exit");
    check(choose(nav::BrowseAction::Next) && browser.row.distance==5,"farther enemy uses shared grid scale");
    check(choose(nav::BrowseAction::CategoryNext) && browser.count==1 && browser.row.id==0x8001,
        "exit filter finds the stairs");
    grid.explored[4]=0;
    check(!choose(nav::BrowseAction::List),"hidden stairs vanish on refresh");
    grid.slots[0].id=0x1001;
    check(lm::position(grid,true).empty() && lm::destinations(grid,withheld).empty(),"missing player rejects the grid");
}
void routeLegs() {
    lm::Grid grid{};
    grid.slots[0]={2,0,2,0,0,1};
    const auto floor=[&](int x,int z,uint8_t raw=0x23) {
        grid.rawTerrain[unsigned(x)*lm::MapWidth+unsigned(z)]=raw;grid.explored[z]|=uint64_t{1}<<x;
    };
    for(int x=1;x<=4;++x) floor(x,2);
    floor(1,3);floor(1,4);floor(2,4);floor(3,4,0x20);
    check(lm::route(grid,2,2)==L"here","route to own square");
    check(lm::route(grid,4,2)==L"X +2","straight route is one leg");
    check(lm::route(grid,2,4)==L"X -1, Z +2, X +1","route turns around walls");
    check(lm::route(grid,3,4).empty(),"no route through a wall tile beside the goal");
    floor(3,4,0x40);
    check(lm::route(grid,3,4)==L"X -1, Z +2, X +2","goal tile may be any discovered terrain");
    grid.explored[4]&=~(uint64_t{1}<<3);
    check(lm::route(grid,3,4).empty(),"undiscovered goal has no route");
}
void frontierRows() {
    lm::Grid grid{};
    grid.slots[0]={2,0,2,0,0,1};
    const auto floor=[&](int x,int z,bool seen) {
        grid.rawTerrain[unsigned(x)*lm::MapWidth+unsigned(z)]=0x23;
        if(seen) grid.explored[z]|=uint64_t{1}<<x;
    };
    for(int x=1;x<=4;++x) floor(x,2,true);
    floor(5,2,false);
    floor(1,3,true);
    unsigned withheld=0;
    auto rows=lm::frontiers(grid);
    check(rows.size()==1 && rows[0].position.x==4 && rows[0].position.z==2 && rows[0].category==L"Unexplored",
        "one frontier at the corridor end beside hidden floor");
    floor(1,4,false);
    floor(0,5,false);
    rows=lm::frontiers(grid);
    check(rows.size()==2,"separate frontier edges are separate rows");
    floor(2,3,true);
    floor(2,4,false);
    rows=lm::frontiers(grid);
    check(rows.size()==2 && lm::browserRows(grid,withheld).size()==2,"touching frontier tiles group into one row");
    grid.rawTerrain[5*lm::MapWidth+2]=0x20;
    grid.rawTerrain[1*lm::MapWidth+4]=0x20;grid.rawTerrain[2*lm::MapWidth+4]=0x20;
    check(lm::frontiers(grid).empty(),"hidden walls are not frontier");
    nav::DeferredBrowser browser;
    floor(5,2,false);
    check(browser.select(nav::BrowseAction::List,lm::browserRows(grid,withheld),[](const std::wstring&){}) &&
        browser.row.id==lm::FrontierId && browser.count==1,"frontier rows browse under All");
    check(browser.select(nav::BrowseAction::CategoryNext,lm::browserRows(grid,withheld),[](const std::wstring&){})==false,
        "frontier rows stay out of the Exit filter");
}
void packedResults() {
    const auto hit=lm::unpackHit(0x400000|(5<<19)|(2<<17)|0x1fff9,23);
    check(hit.value==-7 && hit.miss==2 && hit.kind==5 && hit.critical && hit.object==23,
        "battle print preserves signed magnitude, two-bit miss and target identity");
    check(lm::unpackHit(0x10000,0).value==-65536 && lm::unpackHit(0xffff,0).value==65535,
        "signed 17-bit limits do not consume miss flags");
}
