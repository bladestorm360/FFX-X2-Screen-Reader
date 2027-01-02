#pragma once
#include "ffx2_nav_scene.hpp"
#include "ffx2_nav_mesh.hpp"
#include "runtime.hpp"
#include <cmath>
#include <initializer_list>

namespace ffx::x2nav::ruins {
// IDs identify approaches, including those without an enabled script line.
// Only the worker uses the names. The archive replay checks the floor and script identities.
enum Leg : unsigned char {
    None,
#define STOP(id,...) id,
#include "ffx2_gagazet_steps.inc"
#undef STOP
};
enum Action { Walk, Hold, Release, Line, ExitLine };
struct Stop {
    Action action;
    const wchar_t* name;
    unsigned local;
    Point rim{};
    double dx=0,dz=0;
};
constexpr Stop stops[]={
    {Walk,L"",0},
#define STOP(id,...) {__VA_ARGS__},
#include "ffx2_gagazet_steps.inc"
#undef STOP
};

// A Ruins approach ends on the current terrace. Group 15 and the steep
// faces are physical connectors that require the action button or a drop.
inline void restrictToWalkingFloor(Mesh& mesh) {
    for(auto& face:mesh.triangles) {
        if(!face.valid) continue;
        const auto& a=face.points[0];const auto& b=face.points[1];const auto& c=face.points[2];
        const auto area=(b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x);
        const auto steep=[](Point p,Point q){return distanceXZ(p,q)<.1*std::abs(p.y-q.y);};
        if(face.collisionGroup==15 || std::abs(area)<.01 || steep(a,b) || steep(a,c) || steep(b,c)) face.valid=false;
    }
}

inline unsigned switchLocal(const Target& t) {
    if(t.kind!=RuinsGuide) return 0;
    return t.entry==Switch1?17:t.entry==Switch2?18:0;
}

// BaseReturn is a detour below 9, never a numbered step between 8 and 9.
// The next instruction may be previewed at a rim. Its route must still
// come from the floor under the actor, even after the arrival chime.
inline unsigned nextBase(unsigned leg) {
    return leg==Base8?static_cast<unsigned>(Base9):leg+1;
}
inline std::wstring crossed(const Target& previous,const Target& current,const Target& guide) {
    // Doorway and interior are native lines, not the synthetic ledge worker.
    // A held climb can already land beyond the group-15 entrance span.
    if(previous.kind==RuinsGuide && previous.entry==RaceClimb && guide.kind==RuinsGuide &&
       previous.actor==guide.actor && previous.chunk==guide.chunk && current.chunk==guide.chunk &&
       ((guide.entry==DoorScene && current.kind==5 && current.local==65) ||
        (guide.entry==Interior && current.kind==2 && current.local==49)))
        return L"Entrance jump crossed. ";
    std::wstring text;
    if(previous.kind!=RuinsGuide || current.kind!=RuinsGuide || previous.entry<Base6 || previous.entry>=Base13 ||
       current.entry>Base13 || current.entry==BaseReturn || previous.actor!=current.actor ||
       previous.chunk!=current.chunk) return text;
    for(auto step=nextBase(previous.entry);step<current.entry;step=nextBase(step)) {
        text+=stops[step].name;
        text+=L" crossed. ";
    }
    return text;
}

// Connected walkable faces between vertical walls and group-15 spans.
// Do not advance mid-move. Only a face on the next terrace selects its leg.
struct Range {unsigned first,last=0;};
template<size_t N> constexpr auto terraces() {
    std::array<Leg,N> result{};
    const auto put=[&](Leg leg,std::initializer_list<Range> ranges) {
        for(auto r:ranges)
            for(unsigned i=r.first;i<=(r.last?r.last:r.first);++i) result[i]=leg;
    };
    if constexpr(N==1492) {
        put(FirstJump,{{553,613},{1263},{1337},{1340},{1343,1345},{1348},{1356,1359}});
        put(FirstClimb,{{538,552}});
        put(GapJump,{{467,478}});
        put(ChestReturn,{{479,483}});
        put(OtherSide,{{443,466},{484,508},{515,537},{1246,1258},{1270,1277},{1401},{1406,1412}});
        put(Base1,{{265,278}});
        put(Base2,{{137,145}});
        put(Base3,{{89,90},{97,98},{151,157}});
        put(Base4,{{146,150},{162}});
        put(Base5,{{91,96},{99,102},{115,117}});
        put(LowerLedge,{{199,200}});
        put(Recovery1,{{108,112},{197,198}});
        put(Recovery2,{{107},{195,196}});
        put(Recovery3,{{104,106},{135,136},{193,194},{1216,1220},{1311}});
        put(Base6,{{103},{204,206},{1221,1228}});
        put(Base7,{{1312,1313}});
        put(Base8,{{118,123},{129,134},{184,191},{1213,1215}});
        put(BaseReturn,{{113},{169,183},{192},{201,203},{211,213}});
        put(Base9,{{114},{124,128},{281},{1314},{1333,1334},{1467},{1473,1475},{1477}});
        put(Base10,{{71,72},{1209,1212},{1468,1471}});
        put(Base11,{{61,63},{68,70},{1363},{1368,1370},{1472},{1476}});
        put(Base12,{{64,65},{76,86},{1208},{1365,1366},{1379,1380}});
        put(Base13,{{73,75}});
        put(East,{{282,301},{304,310},{1187,1196},{1200,1207},{1478,1479}});
        put(RaceDrop,{{324,401},{403,418},{422,424},{426,427},{430,436},{439,440},{1125,1186},{1335,1336},{1381},{1384,1385},{1387},{1389,1391},{1396,1397},{1413,1445},{1480,1481}});
        put(RaceClimb,{{36,46},{1197}});
        put(EntranceJump,{{47,48},{51,52},{57,58},{311,316},{1198,1199}});
        put(Interior,{{317,321},{1450,1458},{1460,1461},{1463,1466}});
        put(Bend,{{0,22},{24,35},{49,50},{53,56},{614,809},{812,818},{1108,1124},{1266,1269}});
        put(Ascent1,{{819,837}});
        put(Ascent2,{{1259,1260}});
        put(Ascent3,{{944},{1319,1320}});
        put(SecondCommand,{{838,913},{917,920},{923,941},{1315,1316},{1321,1324}});
        put(Finish,{{945,951},{953,973},{1068,1107}});
        put(Summit1,{{996,998}});
        put(Summit2,{{990,995},{1003}});
        put(Summit3,{{1006,1011}});
        put(Summit4,{{974,975},{988,989}});
        put(Summit5,{{1012,1016}});
        put(Summit6,{{1017,1021}});
        put(Summit7,{{986,987},{1026,1027}});
        put(Summit,{{976,985},{1032,1067},{1264,1265},{1278,1306}});
    } else {
        put(Hall,{{0,95},{120,131},{2164,2175},{2188,2283}});
        put(Left,{{96,107},{144,255},{280,287},{354,365},{400,411}});
        put(Switch1,{{256,267},{308,329},{2011,2012}});
        put(Switch2,{{330,341},{378,399},{2005,2006}});
        put(PitClimb,{{436,445},{509,518}});
        put(Pillar1,{{460,470},{531,540},{2916,2919}});
        put(Pillar2,{{2089,2092},{2929,2936}});
        put(Pillar3,{{2095,2098},{2921,2928}});
        put(HallClimb,{{2099,2106}});
        put(FarDoor,{{541,552},{997,1296},{2380,2571}});
        put(SecondHall,{{561,653},{2176,2187},{2284,2379},{2945,2947}});
        put(GallerySide,{{2968},{2990,3004},{3015,3030}});
        put(SecondHall2,{{2969,2973},{3005,3012}});
        put(SecondHall3,{{1893,1900}});
        put(GalleryDrop,{{654,760}});
        put(GalleryClimb,{{785,796},{809,852},{897,904}});
        put(GalleryClimb2,{{1901,1908}});
        put(GalleryClimb3,{{853,864},{925,936}});
        put(Outside,{{913,924},{949,996},{2764,2859}});
    }
    return result;
}
constexpr auto ruinsFaces=terraces<1492>();
constexpr auto hallFaces=terraces<3031>();

struct Progress {uint8_t story,race,result;};
inline Leg upper(int face,Progress p) {
    const auto leg=ruinsFaces[face];
    if(leg==OtherSide) {
        if(!(p.story&2)) return OtherSide;
        if(p.story&4) return Elevator;
        if((face>=484 && face<=492) || (face>=1247 && face<=1254) || face==1256) return Stairs;
        if(face==1255 || face==1257 || face==1258) return LowerStairs;
        return ElevatorRoom;
    }
    if(leg<East) {
        if(leg<Base1) return (p.story&2)?None:leg;
        return (p.story&8)?leg:None;
    }
    if(!(p.story&8)) return None;
    if(leg==East) return (p.story&32)?RaceJump:East;
    if(!(p.story&32)) return None;
    if(leg==Interior) return (p.story&128)?Interior:DoorScene;
    if(leg==Bend) return (p.race&2)?FirstCommand:Bend;
    if(leg==Finish) return (p.result&3)?FinalJump:Finish;
    if(leg>=Summit1 && !(p.result&3)) return None;
    if(leg==Summit4 && (p.result&5)==1) return Landing;
    if(leg==Summit && (p.result&2)) return SummitScene;
    return leg;
}
inline Leg interior(int face,Progress p) {
    if(!(p.story&32)) return None;
    const auto leg=hallFaces[face];
    if(leg==Left) return !(p.race&32)?Left:!(p.race&64)?Right:Pit;
    if(leg==Switch1 && (p.race&32)) return LeftReturn;
    if(leg==Switch2 && (p.race&64)) return RightReturn;
    return leg;
}

// Field ATEL variable descriptors 11/12 (interior 3, summit path 4) use bank zero.
// The native owner reads only fixed-size identity and state, then indexes
// the precomputed face table. No mesh search, pathfinding or string building.
inline bool capture(const Pose& pose,uintptr_t worker,Target& row) {
    if((pose.room!=179 && pose.room!=210 && pose.room!=207) || pose.floor<0 || !worker || worker>UINTPTR_MAX-0xa0 ||
       read<uint16_t>(worker+0x2e,0xffff)!=0 || read<uintptr_t>(worker+0x9c)!=pose.actor) return false;
    const auto chunk=read<uintptr_t>(worker+4),header=read<uintptr_t>(worker);
    if(!chunk || chunk>UINTPTR_MAX-0x800000 || header<chunk || header-chunk>0x7fffcc ||
       read<unsigned>(chunk+0x38,~0u)!=header-chunk || read<uint16_t>(header)!=1) return false;
    const auto off=read<unsigned>(chunk+0xc);
    if(!off || off>0x800000-sizeof row.script || !copy(chunk+off,row.script,sizeof row.script)) return false;
    row.scriptLength=read<unsigned>(chunk);row.scriptWorkers=read<uint16_t>(chunk+0x34);
    const bool hall=pose.room==210,path=pose.room==207;
    if(!(path?scriptIs(row,"mtgz1700",11433,21):
         hall?scriptIs(row,"mtgz1400",11916,50):scriptIs(row,"mtgz1200",96297,107))) return false;
    const auto vars=read<uintptr_t>(fieldAddress(Ffx2Only::FieldController)+0x2c);
    Progress flags{};
    if(!vars || vars>UINTPTR_MAX-0xa02 || read<uint16_t>(vars+0xa00,0xffff)>1500 ||
       !copy(vars+0x99,&flags,sizeof flags)) return false;
    FloorFacts facts;
    if(!captureFloorFacts(facts,pose.actor) || facts.triangleCount!=(path?204:hall?hallFaces.size():ruinsFaces.size()) ||
       facts.vertexCount!=(path?157u:hall?1828u:1264u) || static_cast<unsigned>(pose.floor)>=facts.triangleCount ||
       std::abs(facts.scale-(path?43.984036f:hall?35.572144f:39.060284f))>.0001f) return false;
    const auto leg=path?Peak:hall?interior(pose.floor,flags):upper(pose.floor,flags);
    if(!leg) return false;
    row.chunk=chunk;row.header=header;row.record=worker;row.actor=pose.actor;
    row.kind=RuinsGuide;row.entry=leg;row.model=leg;row.position=stops[leg].rim;
    return true;
}
}
