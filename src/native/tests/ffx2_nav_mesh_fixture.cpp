#include "../ffx2_nav_mesh.hpp"
#include "../profile.hpp"
#include "../runtime.hpp"
#include <array>
#include <cassert>
#include <cstring>
#include <cstdio>
#include <map>
#include <vector>

namespace {
constexpr uintptr_t Image = 0x100000;
constexpr uintptr_t Root = 0x700000, FloorData = 0x710000;
constexpr uintptr_t Triangles = 0x720000, Vertices = 0x730000;
constexpr uintptr_t Actor = 0x740000;
std::map<uintptr_t,std::vector<std::uint8_t>> memory;
bool owner = true;
unsigned copies = 0,checks = 0;
void checked(bool ok) {++checks;assert(ok);(void)ok;}
template<class T> void put(uintptr_t at,const T& value) {
    for(auto& entry:memory) if(at>=entry.first && at-entry.first<=entry.second.size() &&
        sizeof value<=entry.second.size()-(at-entry.first)) {
        std::memcpy(entry.second.data()+at-entry.first,&value,sizeof value);return;
    }
    auto& bytes=memory[at];bytes.resize(sizeof value);std::memcpy(bytes.data(),&value,sizeof value);
}
void region(uintptr_t at,const void* source,std::size_t bytes) {
    auto& target=memory[at];target.resize(bytes);std::memcpy(target.data(),source,bytes);
}
void setup() {
    memory.clear();copies=0;
    std::array<std::uint32_t,64> groups{};
    region(Image+ffx::ffx2Rva(ffx::Ffx2Only::CollisionGroups),groups.data(),sizeof groups);
    const auto rootSlot=Image+ffx::ffx2Rva(ffx::Ffx2Only::FloorRoot);
    const auto triSlot=Image+ffx::ffx2Rva(ffx::Ffx2Only::FloorTriangles);
    const auto countSlot=Image+ffx::ffx2Rva(ffx::Ffx2Only::FloorCount);
    const auto vertSlot=Image+ffx::ffx2Rva(ffx::Ffx2Only::FloorVertices);
    const auto scaleSlot=Image+ffx::ffx2Rva(ffx::Ffx2Only::FloorScale);
    put(rootSlot,Root);put(triSlot,Triangles);put(countSlot,std::int32_t{1});
    put(vertSlot,Vertices);put(scaleSlot,10.0f);
    put(Image+ffx::ffx2Rva(ffx::Ffx2Only::ControlledActor),Actor);
    put(Actor+0x1a4,std::uint32_t{0x15});
    put(Root+0xa,std::int16_t{3});put(Root+0x18,Vertices);put(Root+0x1c,FloorData);
    put(FloorData+8,std::int16_t{1});put(FloorData+0xc,Triangles);
    ffx::RawNavigationTriangle triangle{};triangle.vertices[0]=0;triangle.vertices[1]=1;triangle.vertices[2]=2;
    triangle.neighbours[0]=triangle.neighbours[1]=triangle.neighbours[2]=-1;triangle.collision=49;
    std::array<ffx::RawNavigationVertex,3> vertices{};vertices[1].coordinates[0]=100;vertices[2].coordinates[2]=100;
    region(Triangles,&triangle,sizeof triangle);region(Vertices,vertices.data(),sizeof vertices);
}
}

namespace ffx {
uintptr_t address(unsigned rva) {return Image+rva;}
bool nativeGameThread() {return owner;}
bool copy(uintptr_t source,void* destination,size_t bytes) {
    assert(owner && "native memory copy on the owner only");++copies;
    for(const auto& entry:memory) if(source>=entry.first && source-entry.first<=entry.second.size() &&
        bytes<=entry.second.size()-(source-entry.first)) {
        std::memcpy(destination,entry.second.data()+source-entry.first,bytes);return true;
    }
    return false;
}
}

int main() {
    using namespace ffx;
    nativeProfile=NativeProfile::Ffx2;
    setup();
    static x2nav::Floor floor;
    checked(x2nav::captureFloor(floor,Actor));
    checked(floor.triangleCount==1 && floor.vertexCount==3 && floor.collision.actorIsControlled);
    checked(floor.collision.actorFlags==0x15 && floor.collision.remaps[0]==0);
    owner=false;
    const auto mesh=x2nav::decodeFloor(floor,0,{1,2,3});
    checked(mesh.triangles.size()==1 && mesh.triangles[0].valid);
    checked(mesh.triangles[0].points[1].x==10 && mesh.triangles[0].points[2].z==10);
    floor.triangleCount=2;
    floor.triangles[0].neighbours[0]=1;
    floor.triangles[1]=floor.triangles[0];
    floor.triangles[1].vertices[0]=0;floor.triangles[1].vertices[1]=1;floor.triangles[1].vertices[2]=2;
    floor.triangles[1].neighbours[0]=floor.triangles[1].neighbours[1]=floor.triangles[1].neighbours[2]=-1;
    checked(x2nav::decodeFloor(floor,0,{1,2,3}).triangles.size()==2);
    owner=true;

    setup();
    checked(!x2nav::captureFloor(floor,Actor+0x100));
    owner=false;
    const auto beforeWorkerCapture=copies;
    checked(!x2nav::captureFloor(floor,Actor));
    checked(copies==beforeWorkerCapture);
    owner=true;

    setup();
    put(Image+ffx2Rva(Ffx2Only::FloorCount),std::int32_t{2});
    checked(!x2nav::captureFloor(floor,Actor));

    setup();
    checked(x2nav::captureFloor(floor,Actor));
    floor.triangles[0].vertices[2]=3;
    owner=false;
    checked(x2nav::decodeFloor(floor,0,{1,2,3}).triangles.empty());
    floor.triangles[0].vertices[2]=2;floor.triangles[0].neighbours[0]=1;
    checked(x2nav::decodeFloor(floor,0,{1,2,3}).triangles.empty());
    owner=true;
    std::printf("FFX-2 field mesh: %u checks passed\n",checks);
    return 0;
}
