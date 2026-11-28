// Synthetic copied observations only: no game process or wall-clock waits.
void djoseCarryFixtures() {
    autoWalk=true;
    for(bool northbound:{true,false}) {
        fixtureFloor={};fixtureFloor.openPlane=true;player={0,-18,northbound?70.0:166.0};
        Entity crossing;crossing.name=L"Destination via pedestal";crossing.viaForWorker=northbound?61:54;
        crossing.position={0,-18,northbound?74.6:162.9};
        fixtureTarget=crossing;pump();
        nativeOwner=!northbound;routeNavAudio({player,crossing.position},crossing);
        nativeOwner=false;drainSpeechDomainsForTest();said.clear();
        NavLeg leg;
        // The game can change both connectivity and the target while carrying.
        // Those observations must not retire the route or announce an arrival.
        sceneFacts.control=false;sceneFacts.controlled=false;sceneFacts.player.z=120;
        auto unavailable=fixtureFloor;unavailable.events.ready=false;
        navCollisionRevision.fetch_add(1);sceneFacts.collisionSerial=navCollisionSerial();
        updateOwnedNavAudio(sceneFacts,unavailable,{},sceneHeader,L"");
        check(navRouteKnown() && navLeg(leg) && leg.pendingObservation && said.empty(),
            "native bridge carry suspends disconnected-route evaluation and movement");
        for(unsigned frame=0;frame<4;++frame) {
            ++sceneFacts.observationSerial;
            updateOwnedNavAudio(sceneFacts,unavailable,{},sceneHeader,L"");
        }
        check(navRouteKnown() && said.empty(),"carried poses never spend missing-target retries or speak route loss");
        // Restored control on the far bank consumes the takeoff waypoint.
        // The next explicit path request will choose the real switch/recess.
        Entity destination;destination.worker=crossing.viaForWorker;destination.name=L"Destination";
        destination.position={0,-18,northbound?180.0:24.0};
        sceneFacts.player={0,-18,northbound?162.9:74.6};sceneFacts.control=sceneFacts.controlled=true;
        ++sceneFacts.observationSerial;
        updateOwnedNavAudio(sceneFacts,unavailable,{destination},sceneHeader,L"");
        check(!navRouteKnown() && !navLeg(leg) && said.empty(),
            "landing retires the consumed takeoff instead of routing back across the gap");
    }
    // An ordinary route paused by native control loss still validates on return.
    fixtureFloor={};fixtureFloor.openPlane=true;player={};
    Entity goal;goal.worker=3;goal.name=L"Ordinary goal";goal.position={0,0,50};
    fixtureRouteNavAudio({player,goal.position},goal);said.clear();
    sceneFacts.control=false;sceneFacts.controlled=false;
    auto unavailable=fixtureFloor;unavailable.events.ready=false;
    updateOwnedNavAudio(sceneFacts,unavailable,{goal},sceneHeader,L"");
    check(navRouteKnown() && said.empty(),"a present target cannot fail connectivity while control is disabled");
    sceneFacts.control=true;sceneFacts.controlled=false;
    updateOwnedNavAudio(sceneFacts,unavailable,{goal},sceneHeader,L"");
    check(navRouteKnown() && said.empty(),"restoring the controller bit alone does not restore the actor");
    sceneFacts.controlled=true;
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{goal},sceneHeader,L"");
    NavLeg resumed;
    check(navLeg(resumed) && !resumed.pendingObservation && !navRouteObservationPending && said.empty(),
        "a connected ordinary route becomes usable on restored control");
    sceneFacts.control=false;
    updateOwnedNavAudio(sceneFacts,unavailable,{goal},sceneHeader,L"");
    sceneFacts.control=true;
    updateOwnedNavAudio(sceneFacts,unavailable,{goal},sceneHeader,L"");
    check(!navRouteKnown() && said.size()==1 && said.back()==L"Route lost: no connected route",
        "a real disconnection still speaks once after control returns");
    clearNavRoute();fixtureFloor={};autoWalk=false;
}

void gapSwitchCoastFixture() {
    fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;player={0,0,160};
    Entity target;target.worker=61;target.name=L"Gap switch";target.position={0,0,180};
    auto& zone=target.zone;zone.valid=zone.talk=zone.preciseTalk=true;
    zone.shape=3;zone.center=target.position;zone.width=zone.depth=5;zone.range=4;zone.height=5;
    const auto route=interactionRoute(fixtureFloor,player,zone);
    check(!route.empty() && route.back().z>175,"switch approach ends inside the control, beyond the expanded fringe");
    fixtureRouteNavAudio(route,target);said.clear();
    player=route.back();pump();NavLeg leg;
    check(navLeg(leg) && !leg.arrived && leg.pendingObservation && said.empty(),
        "entering the gap switch releases movement before reporting arrival");
    player.x=6;pump();
    check(navLeg(leg) && !leg.arrived && !leg.pendingObservation && inInteractionZone(zone,leg.final),
        "coasting beside the switch replans to a usable endpoint without false arrival");
    player=leg.final;pump();
    updateOwnedNavAudio(sceneFacts,fixtureFloor,{target},sceneHeader,L"");
    check(navLeg(leg) && !leg.arrived,"duplicate switch pose cannot finish the facing handoff");
    pump();
    check(navLeg(leg) && leg.arrived && inInteractionZone(zone,player) && said.size()==1,
        "a fresh stationary switch pose announces one actionable arrival");
    clearNavRoute();autoWalk=false;fixtureFloor={};
}

// Live 2026-11-28: a guide walk to W52 from the charged door recess spoke
// arrival, then stopped out of reach. W53 has the same 5 by 5 box 11.65
// units west and an equal talk score, so W52 is usable only east of W53's
// reach. A coast west from an arrival pose leaves that band.
void chargingWallCoastFixture() {
    fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;player={23.879,0,46.04};
    Entity target;target.worker=52;target.name=L"Charging wall recess 1";target.position={70.613,0,38.615};
    auto& zone=target.zone;zone.valid=zone.talk=zone.preciseTalk=true;zone.viewAngle=4;
    zone.shape=3;zone.center=target.position;zone.width=zone.depth=5;zone.range=10;zone.height=7;
    InteractionShape second=zone;second.preciseTalk=false;second.worker=53;second.center={58.965,0,38.615};
    zone.competing.push_back(second);
    const auto route=interactionRoute(fixtureFloor,player,zone);
    check(!route.empty() && distanceXZ(route.back(),zone.center)<5 && inInteractionZone(zone,route.back()),
        "charging wall recess 1 ends inside its box, clear of the second recess");
    fixtureRouteNavAudio(route,target);said.clear();
    player=route.back();pump();NavLeg leg;
    check(navLeg(leg) && !leg.arrived && leg.pendingObservation && said.empty(),
        "entering charging wall recess 1 releases movement before reporting arrival");
    player.x-=2;pump();
    check(!inInteractionZone(zone,player) && navLeg(leg) && !leg.arrived && !leg.pendingObservation && inInteractionZone(zone,leg.final),
        "coasting toward the second recess replans without false arrival");
    player=leg.final;pump();pump();
    check(navLeg(leg) && leg.arrived && inInteractionZone(zone,player) && said.size()==1,
        "a stationary pose in charging wall recess 1 announces one arrival");
    clearNavRoute();autoWalk=false;fixtureFloor={};
}

// Live 2026-11-28: the Left circuit recess (W55) failed like W52. Each Djose
// wall recess that shares an equal-score talk reach with another box ends
// inside its own box and waits for a stationary pose; a coast along the last
// leg replans instead of reporting a false arrival.
void recessCoastFixture(int worker,const wchar_t* name,Point center,double half,double angle,
    int other,Point otherCenter,double otherHalf,double otherAngle,Point start) {
    fixtureFloor={};fixtureFloor.openPlane=true;autoWalk=true;player=start;
    Entity target;target.worker=worker;target.name=name;target.position=center;
    auto& zone=target.zone;zone.valid=zone.talk=zone.preciseTalk=true;zone.viewAngle=4;zone.shape=3;
    zone.center=center;zone.width=zone.depth=half;zone.angle=angle;zone.range=10;zone.height=7;
    InteractionShape second=zone;second.preciseTalk=false;second.worker=other;second.center=otherCenter;
    second.width=second.depth=otherHalf;second.angle=otherAngle;zone.competing.push_back(second);
    const auto route=interactionRoute(fixtureFloor,player,zone);
    check(route.size()>=2 && distanceXZ(route.back(),zone.center)<half && inInteractionZone(zone,route.back()),
        "a shared-reach Djose recess route ends inside its own box");
    fixtureRouteNavAudio(route,target);said.clear();
    const auto& last=route[route.size()-2];const double length=distanceXZ(last,route.back());
    const Point coast{(route.back().x-last.x)/length*2,0,(route.back().z-last.z)/length*2};
    player=route.back();pump();NavLeg leg;
    check(navLeg(leg) && !leg.arrived && leg.pendingObservation && said.empty(),
        "entering a shared-reach Djose recess releases movement before reporting arrival");
    player.x+=coast.x;player.z+=coast.z;pump();
    check(navLeg(leg) && !leg.arrived && said.empty() && inInteractionZone(zone,leg.final),
        "coasting past a shared-reach Djose recess endpoint keeps a usable correction without arrival");
    player=leg.final;pump();pump();
    check(navLeg(leg) && leg.arrived && inInteractionZone(zone,player) && said.size()==1,
        "a stationary pose in a shared-reach Djose recess announces one arrival");
    clearNavRoute();autoWalk=false;fixtureFloor={};
}
void djoseRecessCoastFixtures() {
    // ATEL djyt0600 type-3 talk boxes: centre, half size, rotation.
    recessCoastFixture(55,L"Left circuit recess",{-23.879,0,46.04},7,.8,63,{0,0,50},7,0,{23.879,0,46.04});
    recessCoastFixture(55,L"Left circuit recess",{-23.879,0,46.04},7,.8,63,{0,0,50},7,0,{10,0,10});
    recessCoastFixture(50,L"Door sphere recess 1",{7,0,-185},8,0,51,{-7,0,-185},8,0,{38.617,0,-218.256});
    recessCoastFixture(51,L"Door sphere recess 2",{-7,0,-185},8,0,50,{7,0,-185},8,0,{-38.617,0,-218.256});
}
