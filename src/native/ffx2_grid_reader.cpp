// FFX-2 main-story Garment Grids and Dresspheres menu reader. Speaks the
// focused dressphere or action row of the Garment Grids dressphere list, the
// Dresspheres menu, the Garment Grid chooser and the Abilities dressphere
// chooser, and the focused grid node: the grid name when it changes, the
// dressphere or "Empty", and "Cannot place a dressphere." on a locked node.
// Equip names its slot ("Garment Grid: ...") and its pickers speak like the
// choosers; Equip and the Abilities chooser add the status panel's stats and
// abilities to the detail. The Yes/No questions speak their prompt with the first choice.
// The native owner copies panel bytes and encoded text into an owned
// snapshot; the preparation worker decodes and builds the line.
// Addresses and evidence: profile.hpp (ffx2OnlyAddresses).
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "ffx2_list_window.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_panel.hpp"
#include "ffx2_status.hpp"
#include "ffx2_table_text.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <array>
#include <atomic>
#include <iterator>
#include <string>

namespace ffx {
namespace {
constexpr unsigned MenuTextSpace=1;
constexpr std::size_t NameCapacity=96,HelpCapacity=256;

enum class Kind : std::uint32_t {Text,Node,Question,NodeControls};
constexpr unsigned QuestionUsers=3,UserNameCapacity=40;
struct GridSnapshot {
    bool automatic=false;
    std::uint32_t kind=0,empty=0,cannotPlace=0,slot=0,controlTicket=0;
    std::uint32_t nameBytes=0,helpBytes=0,gridBytes=0,charsetBytes=0;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,NameCapacity> name{},grid{};
    std::array<std::uint8_t,HelpCapacity> help{};
    ffx2text::FieldIconNames icons{};
    // Prompt: text in help, choice in name (none for a notice), party names
    // in users.
    std::array<std::uint32_t,QuestionUsers> userBytes{};
    std::array<std::array<std::uint8_t,UserNameCapacity>,QuestionUsers> users{};
    // Equip and the Abilities chooser: the status panel beside the list.
    ffx2menu::StatusPanel status{};
};

// Panel addresses, set once by installFfx2Grid before any hook runs.
// PanelUpdate runs for every registered panel each frame, so each handler
// compares its panel before reading game memory. Event::before slots 0 through
// 2 belong to the grid node listener. Last Mission saves its entry row in slot 3.
struct Panels {uintptr_t gridList=0,dressphereMenu=0,node=0;};
Panels panels;
// One chooser visit: the update path runs every frame.
ffx2menu::ListVisit chooserVisit; // Native owner only.
// Question visits: visible, epoch and spoken cursor. Native owner only.
// Garment Grid prompts: two Yes/No questions, then notices with only OK.
enum class Prompt : unsigned {Rearrange,Layout,Modified,ChooseDress,ChooseGrid};
struct PromptSite {Ffx2Only panel,draw,confirm;};
constexpr PromptSite PromptSites[]={
    {Ffx2Only::GridQuestionPanel,Ffx2Only::GridQuestionDraw,Ffx2Only::GridQuestionConfirm},
    {Ffx2Only::GridLayoutQuestionPanel,Ffx2Only::GridLayoutQuestionDraw,Ffx2Only::GridLayoutQuestionConfirm},
    {Ffx2Only::GridModifiedPanel,Ffx2Only::GridModifiedDraw,Ffx2Only::GridModifiedConfirm},
    {Ffx2Only::ChooseDressPanel,Ffx2Only::ChooseDressDraw,Ffx2Only::ChooseDressConfirm},
    {Ffx2Only::ChooseGridPanel,Ffx2Only::ChooseGridDraw,Ffx2Only::ChooseGridConfirm},
};
constexpr unsigned PromptCount=static_cast<unsigned>(std::size(PromptSites));
struct QuestionVisit {bool visible=false;unsigned epoch=0;int cursor=-1;};
QuestionVisit questions[PromptCount];

struct ControlVisit {unsigned epoch=0,record=0;bool queued=false;};
ControlVisit controls; // Native owner only.
std::atomic<unsigned> controlRevision{0};

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}
uintptr_t table(Ffx2Only name) {return read<std::uint32_t>(ffx2Address(name),0);}

// The dressphere text id 0x1e5920 shows for a list id and the menu character.
bool dressphereText(unsigned id,unsigned& textId,bool equipment) {
    std::uint8_t remap[ffx2menu::DressphereRemapBytes]{};
    const auto character=read<std::uint32_t>(ffx2Address(Ffx2Only::MenuCharacter),~0u);
    return copy(ffx2Address(Ffx2Only::DressphereTextRemap),remap,sizeof remap) &&
        ffx2menu::dressphereTextId(id,character,remap,sizeof remap,textId,equipment);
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
    if(s.kind==static_cast<std::uint32_t>(Kind::Question)) {
        auto line=text(s.name.data(),s.nameBytes);
        if(s.helpBytes) {
            ffx2text::Values values;
            for(unsigned i=0;i<QuestionUsers;++i)
                if(s.userBytes[i]<=UserNameCapacity) values[i]=ffx2text::decode(s.users[i].data(),s.userBytes[i],charset);
            const auto prompt=ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset,&values));
            if(prompt.empty()) return;
            line=line.empty()?prompt:prompt+L" "+line;
        }
        if(line.empty()) return;
        ffx2menu::emitFocus({line,{}},true,header,"ffx2-grid");
        return;
    }
    if(s.kind==static_cast<std::uint32_t>(Kind::NodeControls)) {
        if(s.controlTicket!=controlRevision.load()) return;
        auto current=header;current.ticketSource=&controlRevision;current.ticket=s.controlTicket;
        auto line=ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset,nullptr,&s.icons));
        if(!line.empty()) speechq::emitOwned(std::move(line),current,"ffx2-grid",false,false);
        return;
    }
    if(s.kind==static_cast<std::uint32_t>(Kind::Text)) {
        // Equip slot labels; the English terms are inferred (no native label).
        constexpr const wchar_t* Slots[]={nullptr,L"Garment Grid",L"Dressphere",L"Accessory 1",L"Accessory 2"};
        auto name=s.empty?std::wstring{L"Empty"}:text(s.name.data(),s.nameBytes);
        if(name.empty() || s.slot>=std::size(Slots)) return;
        if(s.slot) name=std::wstring{Slots[s.slot]}+L": "+name;
        auto detail=ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset,nullptr,&s.icons));
        if(const auto status=ffx2menu::statusDetail(s.status,charset);!status.empty())
            detail+=(detail.empty()?L"":detail.back()==L'.'?L" ":L". ")+status;
        ffx2menu::emitFocus({name,detail},s.automatic,header,"ffx2-grid");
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
    if(help) {
        s.helpBytes=captureFfx2TableText(source,id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
        captureFfx2Icons(s.help.data(),s.helpBytes,s.icons);
    }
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
void captureNodeRow(const Event& e,const ffx2menu::GridSelection& node) {
    GridSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Node);s.empty=!node.populated;
    // The grid name leads only when the grid changes or the panel activates.
    if(!e.before[1] || (static_cast<unsigned>(e.before[2])>>16)!=node.grid)
        s.gridBytes=captureFfx2TableText(table(Ffx2Only::KernelGridText),node.grid,ffx2menu::TextNameField,
            s.grid.data(),static_cast<unsigned>(s.grid.size()));
    unsigned textId=0;
    if(node.populated && (!dressphereText(node.dressphere,textId,false) ||
       !captureText(s,table(Ffx2Only::KernelDressphereText),textId,false))) return;
    std::int16_t type=0;
    s.cannotPlace=ffx2GridNodeType(node.grid,node.node,type) && type!=0;
    submit(s,e.epoch);
}

void retireNodeControls() {
    if(!controls.record) return;
    ++controlRevision;
    controls={};
}

void captureNodeControls(const Event& e) {
    const auto panel=e.args[0];
    // The editor promotes its panel to mode 4 before PanelUpdate (0x1f2997).
    // The placement/switch word selects the help shown by the confirm callback.
    if(read<std::uint8_t>(ffx2Address(Ffx2Only::GridEditMode),0)!=4 ||
       read<std::uint32_t>(panel+0x34,0)!=ffx2Address(Ffx2Only::GridNodeEditConfirm)) {
        retireNodeControls();return;
    }
    const auto action=read<std::uint16_t>(panel+0x1a,0xffff);
    if(action>1) {retireNodeControls();return;}
    const unsigned record=0x1095+action;
    if(!e.before[1] || controls.epoch!=e.epoch || controls.record!=record) {
        retireNodeControls();
        controls={e.epoch,record,false};
    }
    if(controls.queued) return;
    GridSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::NodeControls);
    s.helpBytes=captureFfx2TableText(ffx2MenuTextTable(MenuTextSpace),record,ffx2menu::TextHelpField,
        s.help.data(),static_cast<unsigned>(s.help.size()));
    if(s.helpBytes<2) return;
    captureFfx2Icons(s.help.data(),s.helpBytes,s.icons);
    // Both records use these three actions. Retry on the next native update
    // if the bindings are incomplete so the worker never speaks partial help.
    for(const auto token:{0x35,0x34,0x36})
        if(!s.icons[ffx2text::fieldIconAction(static_cast<std::uint8_t>(token))][0]) return;
    s.controlTicket=controlRevision.load();
    controls.queued=submit(s,e.epoch);
}

void nodeAfter(Event& e) {
    ffx2menu::GridSelection node;bool active=false;
    if(!e.before[0] || !ffx2MainStory() || !readNode(e.args[0],node,active) || !active) {
        retireNodeControls();return;
    }
    if(!e.before[1] || e.before[2]!=nodeKey(node)) captureNodeRow(e,node);
    captureNodeControls(e);
}

// The choosers and the Equip panels are named by panel address and +0x3c
// selection callback: the Garment Grid chooser (0x1f2b50), the Abilities
// dressphere chooser (0x75a8a0, on the Garment Grids list panel) and Equip.
// Their row is read from the update, every frame.
enum class Chooser : std::uint32_t {GarmentGrids=1,AbilityDresspheres,Equip,EquipGrid,EquipDress,EquipAccessory};
struct ChooserSite {Chooser pane;Ffx2Only panel,callback;};
constexpr ChooserSite ChooserSites[]={
    {Chooser::GarmentGrids,Ffx2Only::GarmentGridChooserPanel,Ffx2Only::GarmentGridChooserCallback},
    {Chooser::AbilityDresspheres,Ffx2Only::GridListPanel,Ffx2Only::AbilityDressphereChooserCallback},
    {Chooser::Equip,Ffx2Only::EquipPanel,Ffx2Only::EquipSelect},
    {Chooser::EquipGrid,Ffx2Only::EquipGridPanel,Ffx2Only::EquipGridSelect},
    {Chooser::EquipDress,Ffx2Only::EquipDressPanel,Ffx2Only::EquipDressSelect},
    {Chooser::EquipAccessory,Ffx2Only::EquipAccessoryPanel,Ffx2Only::EquipAccessorySelect},
};
struct ChooserRow {
    Chooser pane{};unsigned row=0,id=0,character=0,slot=0;
    Ffx2Only table=Ffx2Only::KernelGridText;
    bool menuText=false,empty=false;
};
// Equip slots (0x75c420) skip heading rows 0, 2 and 4. 0x1e3770 draws menu
// text 0x106d for an empty accessory slot.
bool equipSlot(ChooserRow& out,int count) {
    if(count!=7) return false;
    switch(out.row) {
    case 1:
        out.slot=1;out.id=read<std::uint32_t>(ffx2Address(Ffx2Only::EquipGrid),~0u);
        return out.id<ffx2menu::GridCount;
    case 3:
        out.slot=2;out.table=Ffx2Only::KernelDressphereText;
        out.id=read<std::uint32_t>(ffx2Address(Ffx2Only::EquipDress),~0u);
        if((out.id>>12)!=5 && out.id>0x21) return false;
        out.id&=0xfff;
        return out.id>0 && out.id<ffx2menu::DresspheresPerClass;
    case 5: case 6:
        out.slot=out.row-2;
        out.id=read<std::uint32_t>(ffx2Address(Ffx2Only::EquipAccessories)+4*(out.row-5),~0u);
        if(!out.id) {out.menuText=true;out.id=0x106d;return true;}
        out.table=Ffx2Only::KernelAccessoryText;
        return (out.id>>12)==9;
    default: return false;
    }
}
// 0x75c490 reads the node memory of grid editing for the current grid; it
// needs a matching grid and a node whose layout type is zero.
bool equipDress(uintptr_t panel,ChooserRow& out) {
    ffx2menu::GridSelection node;bool active=false;std::int16_t type=0;
    if(!readNode(panel,node,active) || !active ||
       node.grid!=read<std::uint32_t>(ffx2Address(Ffx2Only::CurrentGrid),~0u) ||
       !ffx2GridNodeType(node.grid,node.node,type) || type!=0) return false;
    out.table=Ffx2Only::KernelDressphereText;out.id=node.dressphere;out.empty=!node.populated;
    return out.id<ffx2menu::DresspheresPerClass;
}
bool readChooser(uintptr_t panel,ChooserRow& out) {
    const ChooserSite* site=nullptr;
    for(const auto& candidate:ChooserSites) if(panel==ffx2Address(candidate.panel)) {site=&candidate;break;}
    if(!site || read<std::uint32_t>(panel+0x3c,0)!=ffx2Address(site->callback)) return false;
    out.pane=site->pane;
    std::uint8_t bytes[ffx2menu::PanelBytes]{};
    if(!ffx2MainStory() || !copy(panel,bytes,sizeof bytes) || !ffx2menu::activePanel(bytes[4],bytes[5],bytes[6])) return false;
    const int cursor=ffx2menu::panelShort(bytes,8),count=ffx2menu::panelShort(bytes,0x1e);
    if(cursor<0 || cursor>=count) return false;
    out.row=static_cast<unsigned>(cursor);
    if(out.pane!=Chooser::GarmentGrids) {
        out.character=read<std::uint32_t>(ffx2Address(Ffx2Only::MenuCharacter),~0u);
        if(out.character>0x16) return false;
    }
    switch(out.pane) {
    case Chooser::Equip: return equipSlot(out,count);
    case Chooser::EquipDress: return equipDress(panel,out);
    case Chooser::EquipAccessory:
        // 0x1e52ed adds one Remove row after up to 128 sorted accessory ids;
        // 0x75c52b compares the cursor with word +0xe minus one.
        if(count>129 || ffx2menu::panelShort(bytes,0xe)!=count) return false;
        if(cursor==count-1) {out.menuText=true;out.id=0x1071;return true;}
        out.table=Ffx2Only::KernelAccessoryText;
        out.id=0x9000u|read<std::uint8_t>(ffx2Address(Ffx2Only::EquipAccessoryIds)+out.row,0xff);
        return out.id!=0x90ff;
    case Chooser::GarmentGrids: case Chooser::EquipGrid:
        // Population 0x1eb2e0 stores at most 64 grid ids.
        if(count>static_cast<int>(ffx2menu::GridCount)) return false;
        out.id=read<std::uint8_t>(ffx2Address(Ffx2Only::GarmentGridChooserIds)+out.row,0xff);
        return out.id<ffx2menu::GridCount;
    case Chooser::AbilityDresspheres:
        if(count>static_cast<int>(ffx2menu::PanelIdBytes) ||
           out.row>=read<std::uint32_t>(ffx2Address(Ffx2Only::PanelIdCount),0)) return false;
        out.table=Ffx2Only::KernelDressphereText;
        out.id=read<std::uint8_t>(ffx2Address(Ffx2Only::PanelIds)+out.row,0xff);
        return out.id<ffx2menu::DresspheresPerClass;
    }
    return false;
}
bool questionPanel(uintptr_t panel,unsigned& site) {
    for(site=0;site<PromptCount;++site)
        if(panel==ffx2Address(PromptSites[site].panel)) return true;
    return false;
}
// 0x1f2f63 and 0x75bd24 install the draw and confirmation callbacks; Equip
// reuses the question panel slots with other callbacks.
bool questionActive(uintptr_t panel,unsigned site,std::uint8_t (&bytes)[ffx2menu::PanelBytes]) {
    return copy(panel,bytes,sizeof bytes) && ffx2menu::activePanel(bytes[4],bytes[5],bytes[6]) &&
        read<std::uint32_t>(panel+0x30,0)==ffx2Address(PromptSites[site].draw) &&
        read<std::uint32_t>(panel+0x34,0)==ffx2Address(PromptSites[site].confirm);
}
// Bind the names of the party slots flagged in a dword per slot, in slot
// order, and return their number. The rearrange draw 0x1f1eb0 shows nothing
// for a flag past the party; the modified draw 0x1f2490 skips it.
unsigned flaggedUsers(GridSnapshot& s,Ffx2Only flags,bool skipMissing) {
    unsigned users=0;
    const auto count=read<std::int32_t>(ffx2Address(Ffx2Only::PartySlotCount),0);
    for(unsigned slot=0;slot<QuestionUsers;++slot) {
        if(!read<std::uint32_t>(ffx2Address(flags)+4*slot,0)) continue;
        if(static_cast<int>(slot)>=count) {if(skipMissing) continue;return 0;}
        const uintptr_t record=read<std::uint32_t>(ffx2Address(Ffx2Only::PartySlots)+4*slot,0);
        if(!record) return 0;
        s.userBytes[users]=captureFfx2CharacterName(read<std::uint8_t>(record,0xff),s.users[users].data(),UserNameCapacity);
        if(s.userBytes[users]<2) return 0;
        ++users;
    }
    return users;
}
// The menu text record a prompt shows, with its names bound, or 0.
unsigned promptRecord(unsigned site,GridSnapshot& s) {
    switch(static_cast<Prompt>(site)) {
    case Prompt::Rearrange: {const auto users=flaggedUsers(s,Ffx2Only::GridUserFlags,false);return users?0x108au+users:0;}
    case Prompt::Layout: return 0x108e;
    case Prompt::Modified: {const auto users=flaggedUsers(s,Ffx2Only::GridModifiedFlags,true);return users?0x108eu+users:0;}
    case Prompt::ChooseDress:
    case Prompt::ChooseGrid:
        // 0x75b000 and 0x75b200 bind the menu character's name to value slot 1.
        s.userBytes[1]=captureFfx2CharacterName(read<std::uint32_t>(ffx2Address(Ffx2Only::MenuCharacter),~0u),
            s.users[1].data(),UserNameCapacity);
        return s.userBytes[1]<2?0:static_cast<Prompt>(site)==Prompt::ChooseDress?0x106eu:0x106fu;
    }
    return 0;
}
// A question speaks when it opens (prompt and choice) and when the cursor
// moves (choice). Yes and No are menu text 0x1092 and 0x1093. A notice speaks
// its text once when it opens.
void questionAfter(Event& e,unsigned site,const std::uint8_t (&bytes)[ffx2menu::PanelBytes]) {
    auto& visit=questions[site];
    if(visit.epoch!=e.epoch) visit={};
    visit.epoch=e.epoch;
    const bool question=site<=static_cast<unsigned>(Prompt::Layout);
    const int cursor=question?ffx2menu::panelShort(bytes,8):0;
    if(cursor<0 || cursor>1 || (visit.visible && cursor==visit.cursor)) return;
    GridSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Question);
    const auto menu=ffx2MenuTextTable(MenuTextSpace);
    if(!visit.visible) {
        const auto record=promptRecord(site,s);
        if(!record) return;
        s.helpBytes=captureFfx2TableText(menu,record,ffx2menu::TextNameField,s.help.data(),static_cast<unsigned>(s.help.size()));
        if(s.helpBytes<2) return;
    }
    if(question) {
        s.nameBytes=captureFfx2TableText(menu,0x1092u+cursor,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
        if(s.nameBytes<2) return;
    }
    if(submit(s,e.epoch)) {visit.visible=true;visit.cursor=cursor;}
}

void chooserAfter(Event& e) {
    const auto panel=e.args[0];
    unsigned site=0;
    if(questionPanel(panel,site)) {
        std::uint8_t bytes[ffx2menu::PanelBytes]{};
        if(ffx2MainStory() && questionActive(panel,site,bytes)) {questionAfter(e,site,bytes);chooserVisit={};return;}
        questions[site]={};
    }
    ChooserRow row;
    if(!readChooser(panel,row)) {if(chooserVisit.window==panel) chooserVisit={};return;}
    const auto state=(std::uint64_t{row.character}<<32)|(row.empty?0x100u:0u)|static_cast<std::uint32_t>(row.pane);
    if(chooserVisit.same(panel,e.epoch,e.arrival,row.row,row.id,state)) return;
    GridSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Text);s.slot=row.slot;s.empty=row.empty;
    // The help refresh 0x1e59b0 shows Remove help (0x1e58f7) but not the empty
    // accessory text, and otherwise help only for grids and the three player
    // characters.
    const bool help=row.menuText?row.pane==Chooser::EquipAccessory:
        row.pane==Chooser::GarmentGrids || row.character<3;
    unsigned id=row.id;
    if(row.table==Ffx2Only::KernelDressphereText && !row.empty && !dressphereText(row.id,id,true)) return;
    const auto source=row.menuText?ffx2MenuTextTable(MenuTextSpace):table(row.table);
    if(!row.empty && !captureText(s,source,id,help)) return;
    if(!row.empty && row.pane!=Chooser::GarmentGrids) ffx2menu::captureEquipmentStatus(row.character,s.status);
    if(submit(s,e.epoch)) chooserVisit={panel,e.epoch,row.row,row.id,state};
}

void updateBefore(Event& e) {
    if(e.args[0] && e.args[0]==panels.node) nodeBefore(e);
}
void updateAfter(Event& e) {
    const auto panel=e.args[0];
    if(!panel) return;
    if(panel==panels.node) nodeAfter(e);
    else chooserAfter(e);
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
        ffx2Address(Ffx2Only::GridNodePanel)};
    chooserVisit={};
    for(auto& visit:questions) visit={};
    return ffx2menu::installInputHooks(Hooks,speechq::Ffx2GridDomain,prepareGrid,
        "FFX-2 garment grid hooks refused: prologue mismatch at rva=%x");
}
}
#endif
