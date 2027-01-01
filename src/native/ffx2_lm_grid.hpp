#pragma once
#if FFX2_SUPPORT
#include "nav_browser.hpp"
#include "nav_categories.hpp"
#include <array>
#include <cstdint>
#include <cstdlib>

namespace ffx::lm {
inline constexpr unsigned MapWidth=64,SlotCount=128;
struct MapObject {
    int16_t x,y,z;
    uint16_t id;
    int16_t angle;
    uint8_t mapOn;
};
static_assert(offsetof(MapObject,id)==6 && offsetof(MapObject,angle)==8);

// These enums are normalized observations, never the game's raw tile or
// direction bytes. A zero-initialized grid has no reveal or facing evidence.
enum class Tile : uint8_t {Unknown,Wall,Floor};
enum class Facing : uint8_t {Unknown,PlusX,MinusX,PlusZ,MinusZ,PlusXPlusZ,PlusXMinusZ,MinusXPlusZ,MinusXMinusZ};
// The position writer stores a signed word at slot +0x28. The attack
// calculation indexes the X and Z deltas with it (0x56e94b..0x56ea5a).
inline Facing rotation(int16_t raw) {
    constexpr Facing directions[]={Facing::MinusZ,Facing::PlusXMinusZ,Facing::PlusX,Facing::PlusXPlusZ,
        Facing::PlusZ,Facing::MinusXPlusZ,Facing::MinusX,Facing::MinusXMinusZ};
    return raw>=0 && unsigned(raw)<std::size(directions)?directions[raw]:Facing::Unknown;
}
struct Grid {
    MapObject slots[SlotCount];
    // Player discovery uses bit X in row Z (0x5de600, 0x59e2c0).
    // The byte grid at dungeon +0x50e0 is transient targeting range.
    uint64_t explored[MapWidth];
    // Raw terrain bytes at dungeon +0xe0, X * 64 + Z. Normalized on the worker.
    uint8_t rawTerrain[MapWidth*MapWidth];
    Facing facing=Facing::Unknown;
};

inline bool onGrid(int x,int z) {return x>=0 && unsigned(x)<MapWidth && z>=0 && unsigned(z)<MapWidth;}
inline bool onGrid(const MapObject& obj) {return onGrid(obj.x,obj.z);}
inline bool discovered(const Grid& grid,int x,int z) {
    return onGrid(x,z) && (grid.explored[z]&(uint64_t{1}<<x));
}
inline Point point(const MapObject& obj) {return {double(obj.x),0,double(obj.z)};}
inline bool hasPlayer(const Grid& grid) {return grid.slots[0].id<=2 && onGrid(grid.slots[0]);}
// These two map IDs are interpreted by the object-underfoot callbacks
// (0x5785ee, 0x58784f). Table 8 itself would give a floor name.
inline uint16_t labelId(uint16_t id) {
    if(id==0x8001) return 0x900a;
    if(id==0x8002) return 0x900b;
    return id;
}
// P3.1 step 4 must prove that discovery and map-on exclude concealed traps.
inline constexpr bool TrapRevealVerified=false;
inline unsigned category(const MapObject& object) {
    // 0x5e13e0..0x5e15df suppresses map-off slots before drawing a
    // generic trap icon or an exit. No evidence for a visible trap subtype.
    if(object.mapOn!=1 || object.y>=int(MapWidth)) return 0;
    // 0x5e15df draws, and 0x5b03f9 acts on, every visible type 8 as an exit.
    switch(object.id>>12) {
    case 8:return 1;
    case 1:return 5;
    case 2:case 5:case 6:return 6;
    case 7:return TrapRevealVerified?6:0;
    default:return 0;
    }
}

// Worker only. The shared browser handles distance ordering, ties, selection
// continuity, category cycling and the delayed name of the selected object.
inline std::vector<Entity> destinations(const Grid& grid,unsigned& withheld) {
    std::vector<Entity> rows;
    withheld=0;
    if(!hasPlayer(grid)) return rows;
    const auto player=point(grid.slots[0]);
    for(unsigned i=1;i<SlotCount;++i) {
        const auto& object=grid.slots[i];
        if(!discovered(grid,object.x,object.z)) continue;
        const auto kind=category(object);
        if(!kind) {
            const auto type=object.id>>12;
            if(object.mapOn==1 && (type==7 || type==10)) ++withheld;
            continue;
        }
        Entity e;e.worker=i;e.id=object.id;e.category=nav::catalogCategoryName(kind);
        e.position=point(object);e.distance=distanceXZ(player,e.position);
        rows.push_back(std::move(e));
    }
    return rows;
}

struct Offset {int x,z;const wchar_t* label;};
inline constexpr Offset Neighbors[]={
    {1,-1,L"X +1, Z -1"}, {1,0,L"X +1"}, {1,1,L"X +1, Z +1"},
    {0,1,L"Z +1"}, {-1,1,L"X -1, Z +1"}, {-1,0,L"X -1"},
    {-1,-1,L"X -1, Z -1"}, {0,-1,L"Z -1"}
};
// Terrain at dungeon +0xe0, one byte per cell at X * 64 + Z: 0x20 is solid,
// 0x23 a room cell (flood reveal 0x5ddf10), 0x2a a corridor cell (carve
// writer 0x5d3c3d). No game code tests another value.
inline Tile terrain(uint8_t raw) {
    if(raw==0x20) return Tile::Wall;
    return raw==0x23 || raw==0x2a?Tile::Floor:Tile::Unknown;
}
inline Tile tileAt(const Grid& grid,int x,int z) {
    return onGrid(x,z)?terrain(grid.rawTerrain[unsigned(x)*MapWidth+unsigned(z)]):Tile::Unknown;
}
// Frontier: a discovered floor tile beside an undiscovered floor tile.
// Touching frontier tiles form one row at the member nearest the player.
// The browser lists these under All only and speaks them without a label read.
inline constexpr uint16_t FrontierId=0xffff;
inline constexpr wchar_t FrontierName[]=L"Unexplored";
inline bool frontier(const Grid& grid,int x,int z) {
    if(!discovered(grid,x,z) || tileAt(grid,x,z)!=Tile::Floor) return false;
    for(const auto& n:Neighbors)
        if(!discovered(grid,x+n.x,z+n.z) && tileAt(grid,x+n.x,z+n.z)==Tile::Floor) return true;
    return false;
}
inline std::vector<Entity> frontiers(const Grid& grid) {
    std::vector<Entity> rows;
    if(!hasPlayer(grid)) return rows;
    const auto player=point(grid.slots[0]);
    std::array<uint8_t,MapWidth*MapWidth> state{};
    for(unsigned i=0;i<state.size();++i) state[i]=frontier(grid,int(i/MapWidth),int(i%MapWidth));
    std::vector<unsigned> stack;
    for(unsigned start=0;start<state.size();++start) {
        if(state[start]!=1) continue;
        unsigned best=start;double bestDistance=1e300;
        state[start]=2;stack.assign(1,start);
        while(!stack.empty()) {
            const auto at=stack.back();stack.pop_back();
            const int x=int(at/MapWidth),z=int(at%MapWidth);
            const auto d=distanceXZ(player,{double(x),0,double(z)});
            if(d<bestDistance) {bestDistance=d;best=at;}
            for(const auto& n:Neighbors) {
                if(!onGrid(x+n.x,z+n.z)) continue;
                const auto next=unsigned(x+n.x)*MapWidth+unsigned(z+n.z);
                if(state[next]==1) {state[next]=2;stack.push_back(next);}
            }
        }
        // The group's first tile keys the row, above every object slot, so the
        // shared browser keeps its place while the nearest member changes.
        Entity e;e.worker=int(SlotCount+start);e.id=FrontierId;e.category=FrontierName;
        e.position={double(best/MapWidth),0,double(best%MapWidth)};e.distance=bestDistance;
        rows.push_back(std::move(e));
    }
    return rows;
}
inline std::vector<Entity> browserRows(const Grid& grid,unsigned& withheld) {
    auto rows=destinations(grid,withheld);
    for(auto& e:frontiers(grid)) rows.push_back(std::move(e));
    return rows;
}
inline std::wstring tileText(const Grid& grid,unsigned index) {
    if(index>=std::size(Neighbors)) return {};
    const auto x=grid.slots[0].x+Neighbors[index].x,z=grid.slots[0].z+Neighbors[index].z;
    if(!onGrid(x,z)) return L"boundary";
    // A wall beside the player is on screen even before discovery.
    const auto tile=tileAt(grid,x,z);
    if(tile==Tile::Wall) return L"wall";
    if(!discovered(grid,x,z)) return L"unknown";
    std::wstring text;
    if(tile==Tile::Floor) text=L"floor";
    for(unsigned i=1;i<SlotCount;++i) {
        const auto& object=grid.slots[i];
        if(object.x!=x || object.z!=z) continue;
        const auto kind=category(object);
        if(!kind) continue;
        if(!text.empty()) text+=L", ";
        text+=object.id==0x8001?L"elevator":object.id==0x8002?L"teleporter":kind==1?L"exit":
            kind==5?L"enemy":(object.id>>12)==7?L"trap":L"object";
    }
    return text.empty()?L"explored":text;
}
// Moves (diagonals count as one) and signed axis offsets, as "X +2, Z -1".
inline std::wstring offset(const MapObject& from,const MapObject& to) {
    const int dx=to.x-from.x,dz=to.z-from.z;
    const int steps=std::max(std::abs(dx),std::abs(dz));
    if(!steps) return L"here";
    auto axis=[](const wchar_t* name,int d) {
        return std::wstring(name)+(d>0?L" +":L" -")+std::to_wstring(std::abs(d));
    };
    auto text=std::to_wstring(steps)+(steps==1?L" step, ":L" steps, ");
    if(dx) text+=axis(L"X",dx);
    if(dx && dz) text+=L", ";
    if(dz) text+=axis(L"Z",dz);
    return text;
}
// Shortest walk over discovered floor in straight moves, merged into legs in
// signed axis legs. Undiscovered terrain stays unrevealed.
inline std::wstring route(const Grid& grid,int toX,int toZ) {
    if(!hasPlayer(grid) || !discovered(grid,toX,toZ) || tileAt(grid,toX,toZ)==Tile::Wall) return {};
    const int fromX=grid.slots[0].x,fromZ=grid.slots[0].z;
    if(fromX==toX && fromZ==toZ) return L"here";
    constexpr int dx[]={1,-1,0,0},dz[]={0,0,1,-1};
    constexpr const wchar_t* names[]={L"X +",L"X -",L"Z +",L"Z -"};
    std::array<uint8_t,MapWidth*MapWidth> from{}; // 0 unvisited, else direction index + 1.
    const auto index=[](int x,int z){return unsigned(x)*MapWidth+unsigned(z);};
    std::vector<unsigned> queue{index(fromX,fromZ)};
    from[queue[0]]=5;
    for(size_t head=0;head<queue.size() && !from[index(toX,toZ)];++head) {
        const int x=int(queue[head]/MapWidth),z=int(queue[head]%MapWidth);
        for(unsigned d=0;d<4;++d) {
            const int nx=x+dx[d],nz=z+dz[d];
            if(!discovered(grid,nx,nz) || from[index(nx,nz)]) continue;
            if(tileAt(grid,nx,nz)!=Tile::Floor && (nx!=toX || nz!=toZ)) continue; // The goal may be a raw object tile.
            from[index(nx,nz)]=uint8_t(d+1);queue.push_back(index(nx,nz));
        }
    }
    if(!from[index(toX,toZ)]) return {};
    std::vector<unsigned> moves;
    for(int x=toX,z=toZ;x!=fromX || z!=fromZ;) {
        const unsigned d=from[index(x,z)]-1u;
        moves.push_back(d);x-=dx[d];z-=dz[d];
    }
    std::wstring text;
    for(size_t i=moves.size();i>0;) {
        const auto d=moves[i-1];unsigned run=0;
        while(i>0 && moves[i-1]==d) {++run;--i;}
        if(!text.empty()) text+=L", ";
        text+=names[d]+std::to_wstring(run);
    }
    return text;
}
inline std::wstring position(const Grid& grid,bool adjacent) {
    if(!hasPlayer(grid)) return {};
    const auto& player=grid.slots[0];
    auto line=L"X "+std::to_wstring(player.x)+L", Z "+std::to_wstring(player.z);
    // Signed steps, not bare "X+": a screen reader with punctuation off still
    // says "minus" before a negative number but drops a lone trailing sign.
    constexpr const wchar_t* directions[]={L"",L"X +1",L"X -1",L"Z +1",L"Z -1",
        L"X +1, Z +1",L"X +1, Z -1",L"X -1, Z +1",L"X -1, Z -1"};
    const auto facing=static_cast<unsigned>(grid.facing);
    if(facing && facing<std::size(directions)) {line+=L", facing ";line+=directions[facing];}
    if(adjacent) for(unsigned i=0;i<std::size(Neighbors);++i) {
        line+=L". ";
        if(grid.facing==rotation(static_cast<int16_t>((i+1)%8))) line+=L"Ahead, ";
        line+=Neighbors[i].label;line+=L": ";line+=tileText(grid,i);
    }
    return line;
}
}

#endif
