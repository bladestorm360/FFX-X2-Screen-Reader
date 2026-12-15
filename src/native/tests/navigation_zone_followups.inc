void largeFieldWalkFixture() {
    // Two triangles per square. A wall splits the halves until the far end.
    constexpr int columns=96,rows=64;
    Mesh mesh;
    for(int z=0;z<rows;++z) for(int x=0;x<columns;++x) {
        const double left=x*24.,top=z*24.;
        const Point a{left,0,top},b{left+24,0,top},c{left+24,0,top+24},d{left,0,top+24};
        auto upper=triangle(a,b,c),lower=triangle(a,c,d);
        const int i=2*(z*columns+x);
        upper.neighbours[0]=z?i-2*columns+1:-1;
        upper.neighbours[1]=x+1<columns?i+3:-1;
        upper.neighbours[2]=i+1;
        lower.neighbours[0]=i;
        lower.neighbours[1]=z+1<rows?i+2*columns:-1;
        lower.neighbours[2]=x?i-2:-1;
        upper.collision=lower.collision=x==columns/2 && z+1<rows?1:0;
        mesh.triangles.push_back(upper);mesh.triangles.push_back(lower);
    }
    const Point start{2,0,2};
    InteractionZone zone;zone.valid=zone.talk=true;zone.shape=1;zone.range=19;zone.height=-1;zone.center={2300,0,2};
    const auto route=interactionRoute(mesh,start,zone);
    check(route.size()>2 && inInteractionZone(zone,route.back()),"far field walk ends in the talk zone beyond the wall");
    for(size_t i=1;i<route.size();++i) {
        // Sample each leg every unit: the 24-unit wall column has no walkable floor near its middle.
        const Point a=route[i-1],b=route[i];const int steps=std::max(1,static_cast<int>(distanceXZ(a,b)));
        for(int k=0;k<=steps;++k) {
            const double f=static_cast<double>(k)/steps;
            check(nearWalkable(mesh,{a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f,a.z+(b.z-a.z)*f},.01),"far field detour keeps continuous walkable floor");
        }
    }
    const int opening=2*((rows-1)*columns+columns/2);
    mesh.triangles[opening].collision=mesh.triangles[opening+1].collision=1;
    check(interactionRoute(mesh,start,zone).empty(),"closing the last portal disconnects the far field destination");
}
void largeFloorZoneFixture() {
    // Room 137 has 9,249 floor triangles. Endpoint tests skip distant floors,
    // so the route must still reach the talk zone on the near floor.
    Mesh mesh;
    mesh.triangles.push_back(triangle({0,0,0},{20,0,0},{0,0,20}));
    for(unsigned i=1;i<9249;++i) {
        const double x=100.0+i;
        mesh.triangles.push_back(triangle({x,0,0},{x+1,0,0},{x,0,1}));
    }
    InteractionZone zone;zone.valid=zone.talk=true;zone.shape=1;zone.center={8,0,5};
    zone.height=4;zone.range=2;zone.viewAngle=3.14;
    InteractionShape other=zone;other.center.x+=3;zone.competing.push_back(other);
    const auto route=interactionRoute(mesh,{1,0,1},zone);
    check(!route.empty() && inInteractionZone(zone,route.back()),"large-floor Primer route reaches its talk zone");
}
void zoneFixtures() {
    largeFieldWalkFixture();
    largeFloorZoneFixture();
    Mesh counter;
    counter.triangles={triangle({0,0,0},{8,0,0},{0,0,10}),triangle({8,0,0},{8,0,10},{0,0,10}),
        triangle({10,0,0},{20,0,0},{10,0,10}),triangle({20,0,0},{20,0,10},{10,0,10})};
    counter.triangles[0].neighbours[0]=1; counter.triangles[1].neighbours[0]=0;
    counter.triangles[2].neighbours[0]=3; counter.triangles[3].neighbours[0]=2;
    const unsigned vertices[][3]={{0,1,2},{1,3,2},{4,5,6},{5,7,6}};
    for(unsigned i=0;i<4;++i) for(unsigned j=0;j<3;++j) counter.triangles[i].vertices[j]=vertices[i][j];
    const Point player{1,0,5}; InteractionZone zone;
    zone.valid=true; zone.shape=1; zone.center={12,0,5}; zone.range=5; zone.height=2;
    check(routePoints(counter,player,zone.center).empty(),"counter blocks a route to the actor center");
    auto route=interactionRoute(counter,player,zone);
    check(!route.empty() && route.back().x<=8 && inInteractionZone(zone,route.back()),"reachable front-of-counter interaction zone replaces inaccessible actor center");
    Entity target; target.position=zone.center; target.zone=zone;
    check(!destinationUnreachable(counter,player,target),"unreachable filter keeps a shop with a reachable counter zone");
    target.zone={}; check(destinationUnreachable(counter,player,target),"filter excludes a disconnected destination");
    check(!destinationUnreachable(Mesh{},player,target),"unknown floor cannot silently hide a destination");
    zone.range=2; check(interactionRoute(counter,player,zone).empty(),"no route is invented when a zone misses every connected floor");
    zone.range=5; zone.center.y=100; check(interactionRoute(counter,player,zone).empty(),"talk height excludes a separate floor");
    zone.center.y=0; zone.height=-1;
    check(!inInteractionZone(zone,{12,6,5}),"negative circular height uses native three-dimensional range");
    zone.height=0; check(!inInteractionZone(zone,{12,0,5}),"zero circular talk height is not an accessible zone");
    zone.shape=3; zone.width=2; zone.depth=4; zone.angle=1.5707963267948966; zone.range=0; zone.height=2;
    route=interactionRoute(counter,player,zone);
    check(!route.empty() && route.back().x<=8 && inInteractionZone(zone,route.back()),"rotated native rectangle reaches its accessible edge");
    zone.center={6,0,0}; zone.end={6,0,10}; zone.shape=2; zone.height=2; zone.crossing=true;
    route=interactionRoute(counter,player,zone);
    check(!route.empty() && route.back().x>6 && route.back().x<=8,"line exit destination crosses the native trigger rather than stopping on it");
    zone.shape=3; zone.center={6,0,5}; zone.width=1; zone.depth=2; zone.angle=0;
    route=interactionRoute(counter,player,zone);
    check(!route.empty() && route.back().x>5,"rectangle crossing target is inside the native boundary");
    Mesh room; room.triangles={triangle({0,0,0},{100,0,0},{0,0,100}),triangle({100,0,0},{100,0,100},{0,0,100})};
    room.triangles[0].neighbours[0]=1; room.triangles[1].neighbours[0]=0;
    const unsigned ids[][3]={{0,1,2},{1,3,2}};
    for(unsigned i=0;i<2;++i) for(unsigned j=0;j<3;++j) room.triangles[i].vertices[j]=ids[i][j];
    InteractionZone pedestal; pedestal.valid=true; pedestal.shape=1; pedestal.center={50,0,40};
    pedestal.range=20; pedestal.height=5; pedestal.talk=true; pedestal.worker=7;
    InteractionShape recess; recess.valid=true; recess.shape=3; recess.center={53,0,40};
    recess.width=20; recess.depth=5; recess.range=10; recess.height=5; recess.talk=true; recess.worker=44;
    pedestal.competing={recess};
    check(!inInteractionZone(pedestal,{31,0,40}),"inside pedestal range is insufficient while the rectangular recess wins");
    auto push=interactionRoute(room,{20,0,40},pedestal);
    check(!push.empty() && inInteractionZone(pedestal,push.back()) && distanceXZ(push.back(),pedestal.center)<10,
        "pedestal route enters the native selection region instead of stopping at its larger talk radius");
    InteractionZone slot; static_cast<InteractionShape&>(slot)=recess;
    slot.competing={static_cast<const InteractionShape&>(pedestal)};
    auto insert=interactionRoute(room,{20,0,40},slot);
    check(!insert.empty() && inInteractionZone(slot,insert.back()) && !inInteractionZone(pedestal,insert.back()),
        "pedestal and recess have distinct actionable route endpoints");
    check(!inInteractionZone(pedestal,{50,0,30}),"equally scored overlapping controls cannot claim arrival");
    // A guide sphere step names one pedestal face, so the route ends on it.
    InteractionZone face; face.valid=true; face.shape=1; face.center={50,0,40}; face.range=6; face.height=5; face.talk=true; face.worker=7;
    face.approach={1,0,0};
    check(!inInteractionZone(face,{45,0,40}),"socket face zone refuses the opposite face");
    check(!inInteractionZone(face,{50,0,45}),"socket face zone refuses a side face");
    const auto east=interactionRoute(room,{20,0,40},face);
    check(!east.empty() && inInteractionZone(face,east.back()) && east.back().x>53,"socket face route ends on the named face");
    // Live Djose: range 10, the socket answered at 9.3 but not at 9.7.
    face.range=10;
    check(!inInteractionZone(face,{59.7,0,40}) && inInteractionZone(face,{58.9,0,40}),"socket face arrival keeps a 1-unit reach margin");
    const auto margin=interactionRoute(room,{20,0,40},face);
    check(!margin.empty() && inInteractionZone(face,margin.back()),"socket face route ends inside the reach margin");
    for(const double side:{-1.0,1.0}) {
        auto socket=face;socket.preciseTalk=true;socket.range=9.6;socket.obstacleRadius=6;
        socket.obstacle=face.center;socket.center.z+=2;socket.approach={side,0,0};
        const auto point=[&](double along,double across) {return Point{50+along*side,0,40+across};};
        check(!inInteractionZone(socket,point(2,0)) && !inInteractionZone(socket,point(9.6,0)) &&
            !inInteractionZone(socket,point(8,2)) && !inInteractionZone(socket,point(-8,0)),
            "socket side is measured from the pedestal actor, independent of the talk centre");
        check(inInteractionZone(socket,point(8,1.19)) && !inInteractionZone(socket,point(8,1.21)),
            "either usable face includes the W42 centred band and excludes the corner");
        // Live Djose 2026-11-28: Enter answered at 0.7 steps, not at 0.8.
        check(inInteractionZone(socket,point(8.25,0)) && !inInteractionZone(socket,point(8.35,0)),
            "socket face arrival stays inside the measured native reach");
        for(Point start:{point(30,0),point(-30,0),point(0,30),point(0,-30)}) {
            const auto socketRoute=interactionRoute(room,start,socket);
            check(!socketRoute.empty() && inInteractionZone(socket,socketRoute.back()) && std::abs(socketRoute.back().z-40)<=.65 &&
                distanceXZ(socketRoute.back(),socket.obstacle)<=8.05+1e-6,
                "all four approach sides route to the chosen physical socket face");
        }
    }
    face.range=6;
    auto door=face; door.range=10; door.approach={}; door.preciseTalk=true;
    const Point fringe{door.center.x,0,door.center.z-9.7};
    check(!inInteractionZone(door,fringe),"door recess does not claim arrival at the outer talk fringe");
    const auto doorPath=interactionRoute(room,fringe,door);
    check(doorPath.size()>=2 && distanceXZ(doorPath.back(),door.center)<=9 && inInteractionZone(door,doorPath.back()),
        "door recess routes inward from the fringe without imposing a pedestal face");
    // Archived Djose W54 is a rotated 7 by 7 talk box. W53 uses 5 by 5.
    for(double width:{7.0,5.0}) {
        auto wall=door; wall.shape=3; wall.width=wall.depth=width; wall.range=4;
        wall.angle=width==7?-.6:0;
        for(unsigned side=0;side<8;++side) {
            const auto angle=side*3.141592653589793/4-wall.angle;
            auto at=[&](double r){return Point{wall.center.x+r*std::cos(angle),0,wall.center.z+r*std::sin(angle)};};
            const double extent=width*(side%2?std::sqrt(2.0):1.0);
            check(!inInteractionZone(wall,at(extent+1)), "expanded talk fringe must not finish a recess walk");
            check(!inInteractionZone(wall,at(width+.01)), "diagonal corners must not finish farther out than a face");
            check(inInteractionZone(wall,at(width-.3)), "reachable interior on every approach side");
            auto path=interactionRoute(room,at(20),wall);
            check(!path.empty() && distanceXZ(path.back(),wall.center)<width, "route ends inside the recess core");
        }
        wall.preciseTalk=false;
        check(inInteractionZone(wall,{wall.center.x+width+1,0,wall.center.z}), "ordinary rectangle keeps expanded native reach");
    }
    {
        // Archived Djose W61 gap switch: a 3 by 5 box whose inscribed circle
        // is the switch body. North bank floor (here, the ring around a hole)
        // still reaches an inset rectangle point on the dais.
        auto gap=door; gap.shape=3; gap.width=3; gap.depth=5; gap.range=4; gap.angle=0;
        check(inInteractionZone(gap,{gap.center.x+2.4,0,gap.center.z+4.4}) && !inInteractionZone(gap,{gap.center.x+2.6,0,gap.center.z}) &&
            !inInteractionZone(gap,{gap.center.x,0,gap.center.z+4.6}),"long switch box keeps its own rectangle inset");
        Mesh ring;
        const double edges[]={0,gap.center.x-2.9,gap.center.x+2.9,100},rows[]={0,gap.center.z-2.9,gap.center.z+2.9,100};
        for(unsigned zi=0;zi<3;++zi) for(unsigned xi=0;xi<3;++xi) {
            if(xi==1 && zi==1) continue;
            const Point a{edges[xi],0,rows[zi]},b{edges[xi+1],0,rows[zi]},c{edges[xi],0,rows[zi+1]},d{edges[xi+1],0,rows[zi+1]};
            const unsigned id=zi*4+xi;
            ring.triangles.push_back(triangle(a,b,c));ring.triangles.push_back(triangle(b,d,c));
            const unsigned ringIds[2][3]={{id,id+1,id+4},{id+1,id+5,id+4}};
            for(unsigned k=0;k<2;++k) for(unsigned j=0;j<3;++j) ring.triangles[ring.triangles.size()-2+k].vertices[j]=ringIds[k][j];
        }
        for(auto& t:ring.triangles) {for(unsigned e=0;e<3;++e) t.neighbours[e]=-1;}
        for(size_t i=0;i<ring.triangles.size();++i) for(unsigned e=0;e<3;++e) for(size_t j=0;j<ring.triangles.size();++j) {
            if(i==j) continue;const auto& o=ring.triangles[j];auto& t=ring.triangles[i];
            for(unsigned k=0;k<3;++k) {
                const auto& p0=t.points[e];const auto& p1=t.points[(e+1)%3];const auto& q0=o.points[(k+1)%3];const auto& q1=o.points[k];
                if(distanceXZ(p0,q0)<1e-9 && distanceXZ(p1,q1)<1e-9) t.neighbours[e]=static_cast<int>(j);
            }
        }
        for(Point start:{Point{gap.center.x,0,gap.center.z+20},Point{gap.center.x+15,0,gap.center.z},Point{gap.center.x-15,0,gap.center.z-15}}) {
            const auto gapRoute=interactionRoute(ring,start,gap);
            check(!gapRoute.empty() && inInteractionZone(gap,gapRoute.back()),"long switch box routes from every bank to its inset rectangle");
        }
    }
    pedestal.competing[0].viewAngle=.05;
    check(inInteractionZone(pedestal,{50,0,30}),"native facing cone excludes a competing control outside the facing direction");
    pedestal.competing[0].center=pedestal.center; pedestal.competing[0].range=100;
    pedestal.competing[0].width=100; pedestal.competing[0].depth=100;
    pedestal.competing[0].viewAngle=3.141592653589793; pedestal.shape=3; pedestal.range=100;
    check(interactionRoute(room,{20,0,40},pedestal).empty(),"indistinguishable native controls cannot produce a false arrival");
    InteractionZone contact; contact.valid=true; contact.shape=1; contact.center={50,0,40};
    // Step 9 pushes east. A player on the east must go around the body to
    // the west stand. Running on from the first turn must miss the body.
    InteractionZone stand; stand.valid=true; stand.shape=3; stand.width=stand.depth=.4;
    stand.height=9.5; stand.center={43.3,0,40}; stand.obstacle={50,0,40}; stand.obstacleRadius=6;
    const auto fromEast=interactionRoute(room,{80,0,40},stand);
    check(fromEast.size()>2 && inInteractionZone(stand,fromEast.back()),"east start routes to the Djose west push stand");
    const auto start=fromEast.front(),turn=fromEast[1]; const auto firstLeg=distanceXZ(start,turn);
    const Point coast{turn.x+6*(turn.x-start.x)/firstLeg,turn.y,turn.z+6*(turn.z-start.z)/firstLeg};
    check(distanceXZ(coast,stand.obstacle)>stand.obstacleRadius,"first turn from the east must not aim through the pedestal");
    const auto fromWest=interactionRoute(room,{20,0,40},stand);
    check(fromWest.size()==2 && inInteractionZone(stand,fromWest.back()),"west start keeps the direct walk to the same push stand");
    contact.contactRadius=7; contact.approach={0,0,1};
    contact.competing={recess};
    auto approach=interactionRoute(room,{20,0,40},contact);
    check(!approach.empty() && std::abs(approach.back().x-50)<.65 && approach.back().z>47,
        "Besaid push route approaches the rear collision boundary rather than its talk circle");
    check(!inInteractionZone(contact,{50,0,59}) && !inInteractionZone(contact,{50,0,33}),
        "talk range and the opposite pedestal face cannot report push arrival");
    check(inInteractionZone(contact,{50,0,47.25}) && !inInteractionZone(contact,{53,0,47}),
        "push arrival requires close aligned contact and ignores sphere-recess talk competition");
    auto opposite=interactionRoute(room,{50,0,20},contact);
    check(opposite.size()>2 && inInteractionZone(contact,opposite.back()),
        "approaching Besaid from the opposite face detours around the physical pedestal");
    bool clear=true;
    for(size_t i=1;i<opposite.size();++i) {
        const auto a=opposite[i-1],b=opposite[i];
        const double x=b.x-a.x,z=b.z-a.z,length=x*x+z*z;
        const double t=length>0?std::clamp(((50-a.x)*x+(40-a.z)*z)/length,0.0,1.0):0;
        if(distanceXZ({a.x+t*x,0,a.z+t*z},contact.center)<7) clear=false;
    }
    check(clear,"every push detour leg stays outside the actor collision cylinder");
    contact.contactMinY=-2; contact.contactMaxY=4;
    check(inInteractionZone(contact,{50,3,47.25}) && !inInteractionZone(contact,{50,5,47.25}),
        "native vertical bounds permit slope contact while excluding a separate height");
    contact.contactMinY=-1e30; contact.contactMaxY=1e30;
    contact.approach={};
    approach=interactionRoute(room,{20,0,40},contact);
    check(!approach.empty() && approach.back().x<43 && std::abs(approach.back().z-40)<.65,
        "Kilika chooses a reachable cardinal push face without aiming at the recess");
    contact.contactRadius=10; contact.approach={0,0,1};
    approach=interactionRoute(room,{20,0,40},contact);
    check(!approach.empty() && approach.back().z>50,
        "updated actor collision size changes the push approach endpoint");
    Mesh water; water.openPlane=true; water.fixedHeight=true; water.planeY=-50;
    auto swim=routePoints(water,{1,-50,1},{90,-50,90});
    check(swim.size()==2 && swim.back().y==-50,"native free swimming routes stay on the current height plane");
    contact.center.y=-50; contact.approach={0,0,1}; contact.contactRadius=7;
    const auto openDetour=interactionRoute(water,{50,-50,20},contact);
    check(openDetour.size()>2 && inInteractionZone(contact,openDetour.back()),
        "open-plane contact routes also avoid crossing the target actor");
    zone.valid=true; zone.shape=1; zone.center={50,-50,40}; zone.range=5; zone.height=2; zone.crossing=false;
    check(!interactionRoute(water,{1,-50,1},zone).empty(),"free swimming reaches native interaction zones without a walking mesh");
    zone.center.y=0; check(interactionRoute(water,{1,-50,1},zone).empty(),"free swimming cannot route to ship-deck interactions at another height");
    zone.valid=false; check(interactionRoute(counter,player,zone).empty(),"unresolved geometry never manufactures an interaction destination");
    // Live Djose 2026-11-25: the reset tile has no usable entry region, so the
    // guide aims at a small circle on the tile itself.
    Entity tile; tile.worker=67; tile.position={4,0,5};
    const auto tileZone=guideTileZone(tile);
    check(tileZone.valid && tileZone.crossing && !tileZone.talk && inInteractionZone(tileZone,{4.3,0,5}) && !inInteractionZone(tileZone,{5.5,0,5}),
        "guide reset tile zone is a small walk-in circle on the tile");
    const auto onTile=interactionRoute(counter,player,tileZone);
    check(!onTile.empty() && inInteractionZone(tileZone,onTile.back()),"guide reset tile route ends on the tile");
    tile.position.x=std::numeric_limits<double>::quiet_NaN();
    check(!guideTileZone(tile).valid,"guide reset tile zone needs a known tile position");
}
