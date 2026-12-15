void statuePassageFixture() {
    using namespace ffx;
    prepare("kino0000");setScene();
    check(nav::captureNavigationScene(sceneCapture,1,false),"Mushroom Rock observation captured");
    // Native type-3 rectangles share the lift's X/Z but have different heights.
    // Three disconnected triangles model the field, the ledge and the ridge.
    const Point stops[]={{-119.636,-4.177,39.940},{-119.636,-59.865,39.940},{-100.446,-60.177,131.725}};
    for(unsigned i=0;i<sceneCapture.count;++i) sceneCapture.workers[i].valid=i>=44 && i<=46;
    for(unsigned i=0;i<3;++i) {
        auto& w=sceneCapture.workers[i+44];w.actor=-1;w.position=stops[i];w.geometry={};
        put(w.geometry.data(),float(w.position.x));put(w.geometry.data()+4,float(w.position.y));put(w.geometry.data()+8,float(w.position.z));
        const float size=i==0?15.f:i==1?20.f:10.f;
        put(w.geometry.data()+0x30,size);put(w.geometry.data()+0x38,size);put(w.geometry.data()+0x1c,20.f);
        put(w.geometry.data()+0x40,25.f);put(w.geometry.data()+0x3c,3.f);put(w.geometry.data()+0x48,1.f);
        w.interactions={};const unsigned channel=i==2?0:3;
        w.interactions.channels=1u<<channel;w.interactions.entries[channel]=i==2?2:5;
    }
    Mesh mesh;
    for(double y:{stops[0].y,stops[1].y,-197.277}) {
        Triangle t;t.valid=true;std::fill(std::begin(t.neighbours),std::end(t.neighbours),-1);
        t.points[0]={-200,y,0};t.points[1]={100,y,0};t.points[2]={-200,y,300};
        t.center={-100,y,100};mesh.triangles.push_back(t);
    }
    nativeOwner=false;
    const auto scan=[&](Point player) {
        sceneCapture.player=player;std::vector<Entity> rows;
        const auto unnamed=[](int){return std::wstring{};};
        check(nav::scanNavigationScene(sceneCapture,rows,unnamed,unnamed),"Mushroom Rock catalog scanned");
        nav::stageFieldPassages(sceneCapture,mesh,rows);
        for(auto& e:rows) e.unreachable=destinationUnreachable(mesh,player,e);
        return rows;
    };
    const Point approach{-170,-4.177,12};
    const auto namedStatue=[](const Entity& e) { return e.category==L"Object" && e.name.find(L"Statue")==0; };
    const auto expectStatue=[&](Point player,int worker,bool hidden) {
        const auto rows=scan(player);
        check(std::count_if(rows.begin(),rows.end(),namedStatue)==1,"one Statue in Objects");
        const auto& e=*std::find_if(rows.begin(),rows.end(),namedStatue);
        check(e.worker==worker && nav::hiddenAsUnreachable(e,true)==hidden &&
            !nav::hiddenAsUnreachable(e,false),"Statue uses the expected worker and default visibility");
        check(navigationRouteOwned(mesh,player,e,rows).empty()==hidden,"filtered result agrees with the walking route");
        return rows;
    };
    auto rows=expectStatue(approach,44,false);
    const auto& boarding=*std::find_if(rows.begin(),rows.end(),namedStatue);
    check(boarding.zone.worker==44 && boarding.usefulEntries.contains(5) && boarding.name==L"Statue" &&
          boarding.viaForWorker==46 && boarding.onwardInstruction,
        "Statue approach retains the lift's ride callback and instructions");
    rows=expectStatue({-115.555,-60.266,66.611},46,false);
    check(std::any_of(rows.begin(),rows.end(),[](const Entity& e){return e.worker==45 && !e.unreachable && e.name.find(L"Lift down")==0;}),
        "the return lift is reachable from the ledge");
    expectStatue({-170,-197.277,12},46,true);
    sceneCapture.workers[44].interactions.channels=1u<<5;
    sceneCapture.workers[44].interactions.entries[5]=6;
    expectStatue(approach,46,true); // Prompt without a ride callback.
    sceneCapture.workers[44].interactions.channels=1u<<3;
    sceneCapture.workers[46].interactions.channels=0;
    rows=scan(approach);
    check(std::none_of(rows.begin(),rows.end(),namedStatue),"an absent Statue cannot be revealed by the lift");
    nativeOwner=true;
    std::puts("PASS: Mushroom Rock stages the Statue at its enabled lift and restores its talk target on the ledge.");
}
