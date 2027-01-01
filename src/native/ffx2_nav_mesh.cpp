#if FFX2_SUPPORT
#include "ffx2_nav_mesh.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <cmath>
#include <vector>

namespace ffx::x2nav {
namespace {
uintptr_t profileAddress(Ffx2Only name) {
    return address(0)+ffx2Rva(name);
}

bool readableSpan(uintptr_t source,std::size_t bytes) {
    return source>=0x10000 && source<=UINTPTR_MAX-bytes;
}

bool validIndices(const Floor& floor) {
    for(unsigned i=0;i<floor.triangleCount;++i) {
        const auto& triangle=floor.triangles[i];
        for(const auto vertex:triangle.vertices)
            if(vertex<0 || static_cast<unsigned>(vertex)>=floor.vertexCount) return false;
        for(const auto next:triangle.neighbours) {
            if(next < -1 || next>=static_cast<int>(floor.triangleCount) || next==static_cast<int>(i)) return false;
        }
    }
    return true;
}
}

bool captureFloorFacts(FloorFacts& floor,uintptr_t actor) {
    floor={};
    if(!nativeGameThread() || nativeProfile!=NativeProfile::Ffx2 || !actor ||
        actor!=read<uintptr_t>(profileAddress(Ffx2Only::ControlledActor),0)) return false;

    const auto root=read<uintptr_t>(profileAddress(Ffx2Only::FloorRoot),0);
    const auto triangles=read<uintptr_t>(profileAddress(Ffx2Only::FloorTriangles),0);
    const auto count=read<std::int32_t>(profileAddress(Ffx2Only::FloorCount),-1);
    const auto vertices=read<uintptr_t>(profileAddress(Ffx2Only::FloorVertices),0);
    const auto scale=read<float>(profileAddress(Ffx2Only::FloorScale),0);
    if(!readableSpan(root,0x20) || count<=0 || count>static_cast<int>(MaxFloorRows) || !vertices ||
        !triangles || !std::isfinite(scale) || scale<=0) return false;

    const auto floorData=read<uintptr_t>(root+0x1c,0);
    const auto derivedTriangles=read<uintptr_t>(floorData+0xc,0);
    const auto derivedCount=read<std::int16_t>(floorData+8,-1);
    const auto derivedVertices=read<uintptr_t>(root+0x18,0);
    const auto signedVertices=read<std::int16_t>(root+0xa,-1);
    if(!floorData || derivedTriangles!=triangles || derivedCount!=count ||
        derivedVertices!=vertices || signedVertices<=0 || signedVertices>static_cast<int>(MaxFloorRows)) return false;

    const auto triangleBytes=static_cast<std::size_t>(count)*sizeof(RawNavigationTriangle);
    const auto vertexBytes=static_cast<std::size_t>(signedVertices)*sizeof(RawNavigationVertex);
    if(!readableSpan(triangles,triangleBytes) || !readableSpan(vertices,vertexBytes)) return false;

    nav::CollisionSnapshot collision;
    if(!readableSpan(actor,0x1a8) || !copy(actor+0x1a4,&collision.actorFlags,sizeof collision.actorFlags)) return false;
    collision.actorIsControlled=true;
    const auto groups=profileAddress(Ffx2Only::CollisionGroups)+48u*sizeof(std::uint32_t);
    if(!copy(groups,collision.remaps.data(),sizeof collision.remaps)) return false;

    floor.triangleCount=static_cast<unsigned>(count);
    floor.vertexCount=static_cast<unsigned>(signedVertices);
    floor.scale=scale;floor.collision=collision;floor.actor=actor;floor.root=root;
    floor.floorData=floorData;floor.triangleSource=triangles;floor.vertexSource=vertices;
    return true;
}

bool captureFloor(Floor& floor,uintptr_t actor) {
    floor.ready=false;static_cast<FloorFacts&>(floor)={};
    FloorFacts facts;
    if(!captureFloorFacts(facts,actor)) return false;
    const auto triangles=facts.triangleCount*sizeof(RawNavigationTriangle);
    const auto vertices=facts.vertexCount*sizeof(RawNavigationVertex);
    if(!copyReadyRegion(facts.triangleSource,floor.triangles.data(),triangles,triangles) ||
       !copyReadyRegion(facts.vertexSource,floor.vertices.data(),vertices,vertices)) return false;
    static_cast<FloorFacts&>(floor)=facts;
    floor.ready=true;
    return true;
}

Mesh decodeFloor(const Floor& floor,int playerTriangle,Point player) {
    if(nativeGameThread() || !floor.ready || !floor.triangleCount || !floor.vertexCount ||
        floor.triangleCount>floor.triangles.size() || floor.vertexCount>floor.vertices.size() ||
        !std::isfinite(floor.scale) || floor.scale<=0 || !validIndices(floor)) return {};
    const std::vector<RawNavigationTriangle> triangles(floor.triangles.begin(),floor.triangles.begin()+floor.triangleCount);
    const std::vector<RawNavigationVertex> vertices(floor.vertices.begin(),floor.vertices.begin()+floor.vertexCount);
    auto mesh=decodeOwnedNavigationMesh(triangles,vertices,floor.scale,floor.collision,false,playerTriangle,player);
    mesh.ffx2Field=true;
    return mesh;
}
}
#endif
