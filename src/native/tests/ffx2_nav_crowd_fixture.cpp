#include "../navigation.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>

namespace {
using namespace ffx;

Mesh grid(int side) {
    Mesh mesh;
    mesh.player={4,0,4};mesh.playerTriangle=0;
    mesh.triangles.resize(static_cast<size_t>(2)*side*side);
    const auto index=[side](int x,int z) {
        return x<0 || x>=side || z<0 || z>=side?-1:2*(z*side+x);
    };
    const auto triangle=[](Point a,Point b,Point c,int first,int second,int third) {
        Triangle t;t.valid=true;t.points[0]=a;t.points[1]=b;t.points[2]=c;
        t.center={(a.x+b.x+c.x)/3,0,(a.z+b.z+c.z)/3};
        t.neighbours[0]=first;t.neighbours[1]=second;t.neighbours[2]=third;
        return t;
    };
    for(int z=0;z<side;++z) for(int x=0;x<side;++x) {
        const auto i=index(x,z);
        const double left=x*10.0,top=z*10.0,right=left+10,bottom=top+10;
        const auto north=index(x,z-1),west=index(x-1,z);
        mesh.triangles[i]=triangle({left,0,top},{right,0,top},{left,0,bottom},i+1,
            north<0?-1:north+1,west<0?-1:west+1);
        mesh.triangles[i+1]=triangle({right,0,bottom},{left,0,bottom},{right,0,top},i,
            index(x,z+1),index(x+1,z));
    }
    return mesh;
}

bool samePath(const std::vector<Point>& a,const std::vector<Point>& b) {
    return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),[](Point p,Point q) {
        return p.x==q.x && p.y==q.y && p.z==q.z;
    });
}
}

void runCrowdRouteFixture(void (*check)(bool,const char*)) {
    using namespace ffx;
    using Clock=std::chrono::steady_clock;
    for(const int side:{8,79}) {
        auto mesh=grid(side);
        const auto route=[&](const InteractionZone& zone,bool useBounds) {
            mesh.ffx2Field=useBounds;
            return interactionRoute(mesh,mesh.player,zone);
        };
        InteractionZone circle;circle.valid=true;circle.shape=1;
        circle.center={43,0,14};circle.range=6;
        auto contact=circle;contact.contactRadius=5;
        auto line=circle;line.shape=2;line.range=0;line.crossing=true;line.end={43,0,27};
        auto box=circle;box.shape=3;box.width=4;box.depth=2;box.angle=.7;
        for(const auto& zone:{circle,contact,line,box}) {
            const auto baseline=route(zone,false);
            check(!baseline.empty() && samePath(baseline,route(zone,true)),
                "X-2 endpoint bounds preserve circle, contact, line and rotated rectangle waypoints");
        }
        for(const auto& zone:{circle,contact}) {
            double times[2][5]{};
            for(unsigned i=0;i<5;++i) for(unsigned pass=0;pass<2;++pass) {
                const unsigned bounded=(i+pass)%2;
                const auto start=Clock::now();
                const auto result=route(zone,bounded!=0);
                times[bounded][i]=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
                check(!result.empty(),"timed field search still supplies a usable route");
            }
            std::sort(std::begin(times[0]),std::end(times[0]));
            std::sort(std::begin(times[1]),std::end(times[1]));
            std::printf("Field route parity: %zu triangles, %s, median original %.3f ms, bounds %.3f ms\n",
                mesh.triangles.size(),zone.contactRadius>0?"contact":"Talk",times[0][2],times[1][2]);
        }
    }
}
