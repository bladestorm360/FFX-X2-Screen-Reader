#pragma once
// FFX-2 main-story menu panels (constructor 0x1e5470): the Garment Grid
// list, the Dresspheres menu, the node panel and the choosers. Pure parsers
// over copied bytes, so a hook and an offline fixture share them.
// Addresses and evidence: profile.hpp (ffx2OnlyAddresses).
#if FFX2_SUPPORT
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace ffx::ffx2menu {
// Panel prefix: +4 covered, +5 activated, +6 phase (5 closing, 6 removed),
// signed word cursor +8, kind word +0xe, type word +0x18, count word +0x1e.
constexpr std::size_t PanelBytes=0x20;
// The list id bytes 0x9f4fc4 (getter 0x1ea7a0) and the class remap of the
// dressphere text helper 0x21de90: one word per dressphere and class.
constexpr std::size_t PanelIdBytes=0x68,DresspheresPerClass=0x22,DressphereRemapBytes=DresspheresPerClass*3*2;
constexpr unsigned GridNodeCount=32,GridCount=64;

inline unsigned panelWord(const std::uint8_t* panel,std::size_t at) {return panel[at]|(unsigned{panel[at+1]}<<8);}
inline std::int16_t panelShort(const std::uint8_t* panel,std::size_t at) {
    std::int16_t value=0;std::memcpy(&value,panel+at,sizeof value);return value;
}
// 0x1f0870 sets +5 on the first active frame; +4 is nonzero while another
// panel covers this one.
inline bool activePanel(unsigned covered,unsigned activated,unsigned phase) {return !covered && activated && phase<5;}

struct PanelRow {unsigned row=0,id=0,actionText=0;};
// Kind 0 lists (0x1ea7b0) end with three action rows whose labels are menu
// text 0x1088..0x108a (0x1f30fa); kind 1 lists (0x1ea810) have none.
inline bool panelRow(const std::uint8_t* panel,std::size_t size,const std::uint8_t* ids,unsigned idCount,PanelRow& out) {
    if(size<PanelBytes) return false;
    const int cursor=panelShort(panel,8),count=panelShort(panel,0x1e);
    if(cursor<0 || cursor>=count) return false;
    out={};out.row=static_cast<unsigned>(cursor);
    if(panelWord(panel,0xe)==0 && cursor>=count-3) {out.actionText=0x108bu+cursor-count;return true;}
    if(out.row>=idCount || out.row>=PanelIdBytes) return false;
    out.id=ids[out.row];
    return true;
}

// 0x20c250 folds characters 3..8 onto the three player classes.
inline unsigned playerClass(unsigned character) {return character>=3 && character<=8?(character-3)/2:character;}
// The dressphere text id 0x1e5920 resolves for a list id: special
// dresspheres 0x0c..0x1f belong to one character (table 0x5e5998); the
// others use the menu character. 0x21de90 remaps the id for that class.
inline bool dressphereTextId(unsigned id,unsigned current,const std::uint8_t* remap,std::size_t size,
                             unsigned& textId,bool equipment) {
    constexpr std::uint8_t Owner[]={0,3,0,0,0,0,1,1,1,2,2,2,1,2,1,2,3,0,1,2};
    const unsigned slot=(id|0x5000u)-0x500cu;
    unsigned character=slot<(equipment?20u:16u)?Owner[slot]:3u;
    if(character==3) character=current;
    const auto cls=playerClass(character&0xff);
    id&=0xfff;
    if(cls<=2) {
        const std::size_t at=(std::size_t{id}*3+cls)*2;
        if(at+2>size) return false;
        id=panelWord(remap,at)&0xfff;
    }
    if(id>=DresspheresPerClass) return false;
    textId=0x5000u|id;
    return true;
}

struct GridSelection {unsigned grid=0,node=0,dressphere=0;bool populated=false;};
// Node panel (built by 0x1e53b0): type +0x18 is 2 and count +0x1e is 32; the
// cursor +8 selects a node of grid +0xe. The Dresspheres child display
// (type 3, count 1, 0x1e5610) is refused. A node byte of 0 is empty.
inline bool parseGridSelection(const std::uint8_t* panel,std::size_t size,const std::uint8_t* gridNodes,GridSelection& out) {
    if(size<PanelBytes || panelWord(panel,0x18)!=2 || panelWord(panel,0x1e)!=GridNodeCount) return false;
    const auto node=panelWord(panel,8);
    if(node>=GridNodeCount) return false;
    out.grid=panelWord(panel,0xe);out.node=node;out.dressphere=gridNodes[node];out.populated=out.dressphere!=0;
    return out.grid<GridCount;
}
}
#endif
