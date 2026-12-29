// FFX-2 main-story Garment Grids and Dresspheres menu reader. Speaks the
// focused dressphere or action row of the Garment Grids dressphere list, the
// Dresspheres menu, the Garment Grid chooser and the Abilities dressphere
// chooser, and the focused grid node: the grid name when it changes, the
// dressphere or "Empty", and "Cannot place a dressphere." on a locked node.
// The native owner copies panel bytes and encoded text into an owned
// snapshot; the preparation worker decodes and builds the line.
// Addresses and evidence: profile.hpp (ffx2OnlyAddresses).
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "ffx2_list_window.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_panel.hpp"
#include "ffx2_table_text.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <array>
#include <string>

namespace ffx {
namespace {
constexpr unsigned MenuTextSpace=1;
constexpr std::size_t NameCapacity=96,HelpCapacity=256;

enum class Kind : std::uint32_t {Text,Node};
struct GridSnapshot {
    bool automatic=false;
    std::uint32_t kind=0,empty=0,cannotPlace=0;
    std::uint32_t nameBytes=0,helpBytes=0,gridBytes=0,charsetBytes=0;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,NameCapacity> name{},grid{};
    std::array<std::uint8_t,HelpCapacity> help{};
};

// Panel addresses, set once by installFfx2Grid before any hook runs.
// PanelUpdate runs for every registered panel each frame, so each handler
// compares its panel before reading game memory.
struct Panels {uintptr_t gridList=0,dressphereMenu=0,node=0,gridChooser=0;};
Panels panels;
// One chooser visit: the update path runs every frame.
ffx2menu::ListVisit chooserVisit; // Native owner only.

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}
uintptr_t table(Ffx2Only name) {return read<std::uint32_t>(ffx2Address(name),0);}

// The dressphere text id 0x1e5920 shows for a list id and the menu character.
bool dressphereText(unsigned id,unsigned& textId,bool equipment) {
    std::uint8_t remap[ffx2menu::DressphereRemapBytes]{};
    const auto character=read<std::uint32_t>(ffx2Address(Ffx2Only::MenuCharacter),~0u);
    return copy(ffx2Address(Ffx2Only::DressphereTextRemap),remap,sizeof remap) &&
        ffx2menu::dressphereTextId(id,character,remap,sizeof remap,textId,equipment);
}

// Placement refusal 0x1f3539: a nonzero signed word at block +4 + 32 * node.
// GridResources holds one layout resource per grid (0x1ecc70); +0x24 is the
// relative offset of the block pointer; the block starts with the node count.
bool gridNodeType(unsigned grid,unsigned node,std::int16_t& type) {
    if(grid>=ffx2menu::GridCount || node>=ffx2menu::GridNodeCount) return false;
    const auto resource=read<std::uint32_t>(ffx2Address(Ffx2Only::GridResources)+4*grid,0);
    if(!resource) return false;
    const auto offset=read<std::uint32_t>(resource+0x24,0);
    if(!offset || offset>UINTPTR_MAX-resource) return false;
    const uintptr_t block=read<std::uint32_t>(resource+offset,0);
    const auto count=read<std::uint32_t>(block,0);
    if(!block || count<1 || count>ffx2menu::GridNodeCount || node>=count) return false;
    return copy(block+4+32*node,&type,sizeof type);
}

// Preparation worker only.
void prepareGrid(const speechq::Header& header,const std::wstring& owned) {
    GridSnapshot s;
    if(!speechq::ownedSnapshot(header,owned,s) || s.nameBytes>s.name.size() || s.helpBytes>s.help.size() ||
       s.gridBytes>s.grid.size() || s.charsetBytes>s.charset.size()) return;
    ffx2text::Charset charset;
    const bool encoded=s.nameBytes || s.helpBytes || s.gridBytes;
    if(encoded && !parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    const auto text=[&](const std::uint8_t* bytes,std::uint32_t size) {
        return size?ffx2text::menuLine(ffx2text::decode(bytes,size,charset)):std::wstring{};
    };
    if(s.kind==static_cast<std::uint32_t>(Kind::Text)) {
        ffx2menu::emitFocus({text(s.name.data(),s.nameBytes),text(s.help.data(),s.helpBytes)},s.automatic,header,"ffx2-grid");
        return;
    }
    std::wstring line=text(s.grid.data(),s.gridBytes);
    const auto node=s.empty?std::wstring{L"Empty"}:text(s.name.data(),s.nameBytes);
    if(node.empty()) return;
    for(const auto& part:{node,std::wstring{s.cannotPlace?L"Cannot place a dressphere.":L""}})
        if(!part.empty()) line+=(line.empty()?L"":L". ")+part;
    ffx2menu::emitFocus({line,{}},true,header,"ffx2-grid");
}

bool submit(GridSnapshot& s,unsigned epoch) {
    if(s.nameBytes || s.helpBytes || s.gridBytes) {
        s.charsetBytes=captureFfx2Charset(s.charset);
        if(!s.charsetBytes) return false;
    }
    return ffx2menu::captureFocus(speechq::Ffx2GridDomain,s,epoch);
}
// Name (at least one glyph and the terminator) and, when wanted, help.
bool captureText(GridSnapshot& s,uintptr_t source,unsigned id,bool help) {
    s.nameBytes=captureFfx2TableText(source,id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
    if(s.nameBytes<2) return false;
    if(help) s.helpBytes=captureFfx2TableText(source,id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
    return true;
}

// The selection callback of a list panel runs because the cursor moved or the
// panel activated (input 0x1ee590 and update 0x1f0870 call panel +0x3c), so
// each call speaks. Kind 0 action rows show their menu text as the help line
// (0x1f30fa): their name is spoken once, without help.
void listAfter(uintptr_t expected,Event& e) {
    const auto panel=e.args[0];
    if(!panel || panel!=expected || !ffx2MainStory()) return;
    std::uint8_t bytes[ffx2menu::PanelBytes]{},ids[ffx2menu::PanelIdBytes]{};
    const auto count=read<std::uint32_t>(ffx2Address(Ffx2Only::PanelIdCount),~0u);
    ffx2menu::PanelRow row;
    if(count>sizeof ids || !copy(panel,bytes,sizeof bytes) || !copy(ffx2Address(Ffx2Only::PanelIds),ids,sizeof ids) ||
       !ffx2menu::panelRow(bytes,sizeof bytes,ids,count,row)) return;
    GridSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Text);
    unsigned textId=0;
    if(row.actionText) {
        if(!captureText(s,ffx2MenuTextTable(MenuTextSpace),row.actionText,false)) return;
    } else if(!dressphereText(row.id,textId,false) || !captureText(s,table(Ffx2Only::KernelDressphereText),textId,true)) return;
    submit(s,e.epoch);
}
void gridListAfter(Event& e) {listAfter(panels.gridList,e);}
void dressphereMenuAfter(Event& e) {listAfter(panels.dressphereMenu,e);}

// Node panel bytes and the 32 node bytes of its grid (getter 0x1eb9e0).
bool readNode(uintptr_t panel,ffx2menu::GridSelection& node,bool& active) {
    std::uint8_t bytes[ffx2menu::PanelBytes]{},nodes[ffx2menu::GridNodeCount]{};
    if(!copy(panel,bytes,sizeof bytes)) return false;
    active=ffx2menu::activePanel(bytes[4],bytes[5],bytes[6]);
    const unsigned grid=ffx2menu::panelWord(bytes,0xe);
    const uintptr_t nodeTable=read<std::uint32_t>(ffx2Address(Ffx2Only::GridNodes),0);
    return nodeTable && grid<ffx2menu::GridCount && copy(nodeTable+grid*ffx2menu::GridNodeCount,nodes,sizeof nodes) &&
        ffx2menu::parseGridSelection(bytes,sizeof bytes,nodes,node);
}
intptr_t nodeKey(const ffx2menu::GridSelection& n) {return static_cast<intptr_t>((n.grid<<16)|(n.node<<8)|n.dressphere);}

// The update sets +5 on the first active frame and runs the node input, so a
// call that activates the panel or changes the node or its dressphere speaks.
void nodeBefore(Event& e) {
    ffx2menu::GridSelection node;bool active=false;
    const bool ok=ffx2MainStory() && readNode(e.args[0],node,active);
    e.before[0]=1;e.before[1]=ok && active;e.before[2]=ok?nodeKey(node):-1;
}
void nodeAfter(Event& e) {
    ffx2menu::GridSelection node;bool active=false;
    if(!e.before[0] || !ffx2MainStory() || !readNode(e.args[0],node,active) || !active) return;
    const auto key=nodeKey(node);
    if(e.before[1] && e.before[2]==key) return;
    GridSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Node);s.empty=!node.populated;
    // The grid name leads only when the grid changes or the panel activates.
    if(!e.before[1] || (static_cast<unsigned>(e.before[2])>>16)!=node.grid)
        s.gridBytes=captureFfx2TableText(table(Ffx2Only::KernelGridText),node.grid,ffx2menu::TextNameField,
            s.grid.data(),static_cast<unsigned>(s.grid.size()));
    unsigned textId=0;
    if(node.populated && (!dressphereText(node.dressphere,textId,false) ||
       !captureText(s,table(Ffx2Only::KernelDressphereText),textId,false))) return;
    std::int16_t type=0;
    s.cannotPlace=gridNodeType(node.grid,node.node,type) && type!=0;
    submit(s,e.epoch);
}

// The Garment Grid chooser (0x1f2b50) and the Abilities dressphere chooser
// (0x75a8a0, on the Garment Grids list panel) are named by their +0x3c
// selection callback. Their row is read from the update, every frame.
enum class Chooser : std::uint32_t {GarmentGrids=1,AbilityDresspheres};
struct ChooserRow {Chooser pane{};unsigned row=0,id=0,character=0;};
bool readChooser(uintptr_t panel,ChooserRow& out) {
    const auto callback=read<std::uint32_t>(panel+0x3c,0);
    if(panel==panels.gridChooser && callback==ffx2Address(Ffx2Only::GarmentGridChooserCallback)) out.pane=Chooser::GarmentGrids;
    else if(panel==panels.gridList && callback==ffx2Address(Ffx2Only::AbilityDressphereChooserCallback)) out.pane=Chooser::AbilityDresspheres;
    else return false;
    std::uint8_t bytes[ffx2menu::PanelBytes]{};
    if(!ffx2MainStory() || !copy(panel,bytes,sizeof bytes) || !ffx2menu::activePanel(bytes[4],bytes[5],bytes[6])) return false;
    const int cursor=ffx2menu::panelShort(bytes,8),count=ffx2menu::panelShort(bytes,0x1e);
    if(cursor<0 || cursor>=count) return false;
    out.row=static_cast<unsigned>(cursor);
    if(out.pane==Chooser::GarmentGrids) {
        // Population 0x1eb2e0 stores at most 64 grid ids.
        if(count>static_cast<int>(ffx2menu::GridCount)) return false;
        out.id=read<std::uint8_t>(ffx2Address(Ffx2Only::GarmentGridChooserIds)+out.row,0xff);
        return out.id<ffx2menu::GridCount;
    }
    out.character=read<std::uint32_t>(ffx2Address(Ffx2Only::MenuCharacter),~0u);
    if(out.character>0x16 || count>static_cast<int>(ffx2menu::PanelIdBytes) ||
       out.row>=read<std::uint32_t>(ffx2Address(Ffx2Only::PanelIdCount),0)) return false;
    out.id=read<std::uint8_t>(ffx2Address(Ffx2Only::PanelIds)+out.row,0xff);
    return out.id<ffx2menu::DresspheresPerClass;
}
void chooserAfter(Event& e) {
    const auto panel=e.args[0];
    ChooserRow row;
    if(!readChooser(panel,row)) {if(chooserVisit.window==panel) chooserVisit={};return;}
    const auto state=(std::uint64_t{row.character}<<32)|static_cast<std::uint32_t>(row.pane);
    if(chooserVisit.same(panel,e.epoch,e.arrival,row.row,row.id,state)) return;
    GridSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Text);
    if(row.pane==Chooser::GarmentGrids) {
        if(!captureText(s,table(Ffx2Only::KernelGridText),row.id,true)) return;
    } else {
        // The help refresh 0x1e59b0 shows dressphere help for the three
        // player characters only.
        unsigned textId=0;
        if(!dressphereText(row.id,textId,true) ||
           !captureText(s,table(Ffx2Only::KernelDressphereText),textId,row.character<3)) return;
    }
    if(submit(s,e.epoch)) chooserVisit={panel,e.epoch,row.row,row.id,state};
}

void updateBefore(Event& e) {
    if(e.args[0] && e.args[0]==panels.node) nodeBefore(e);
}
void updateAfter(Event& e) {
    const auto panel=e.args[0];
    if(!panel) return;
    if(panel==panels.node) nodeAfter(e);
    else if(panel==panels.gridChooser || panel==panels.gridList) chooserAfter(e);
}

// push ebp; mov ebp,esp; mov ecx,[ebp+8]; push esi.
constexpr std::uint8_t GridListPrologue[]={0x55,0x8b,0xec,0x8b,0x4d,0x08,0x56};
// push ebp; mov ebp,esp; push esi; mov esi,[ebp+8].
constexpr std::uint8_t DressphereMenuPrologue[]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08};
// push ebp; mov ebp,esp; sub esp,8; push ebx; mov ebx,[ebp+8]; push esi.
constexpr std::uint8_t PanelUpdatePrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x8b,0x5d,0x08,0x56};
const ffx2menu::InputHook Hooks[]={
    {Ffx2Only::GridListSelect,GridListPrologue,sizeof GridListPrologue,nullptr,gridListAfter},
    {Ffx2Only::DressphereMenuSelect,DressphereMenuPrologue,sizeof DressphereMenuPrologue,nullptr,dressphereMenuAfter},
    {Ffx2Only::PanelUpdate,PanelUpdatePrologue,sizeof PanelUpdatePrologue,updateBefore,updateAfter},
};
}

bool installFfx2Grid() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    panels={ffx2Address(Ffx2Only::GridListPanel),ffx2Address(Ffx2Only::DressphereMenuPanel),
        ffx2Address(Ffx2Only::GridNodePanel),ffx2Address(Ffx2Only::GarmentGridChooserPanel)};
    chooserVisit={};
    return ffx2menu::installInputHooks(Hooks,speechq::Ffx2GridDomain,prepareGrid,
        "FFX-2 garment grid hooks refused: prologue mismatch at rva=%x");
}
}
#endif
