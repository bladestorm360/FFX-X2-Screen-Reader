// FFX-2 main-story Items menu and command bar reader. Hooks the Items window
// input (use list, accessories, field abilities, key items) and the shared
// command bar input (Items Use/Sort/Key Items, shop Buy/Sell/Done and the Sell
// sub-bar). It speaks the focused row with its count or MP cost, an
// unavailable mark and the help line, and "No accessories." for an empty
// accessory list. The item target window speaks each party member with HP and
// MP, or everyone when the item targets the whole party. The native owner copies encoded text and numbers into an
// owned snapshot; the preparation worker decodes and builds the line.
// Addresses and evidence: profile.hpp (ffx2OnlyAddresses).
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "ffx2_list_window.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_table_text.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <array>
#include <cstring>
#include <string>

namespace ffx {
namespace {
// Items: phase 2 (0x37e785) and 3 (0x37e7a0) set the input phase 4. The mode
// 0 row array ends where the mode 2 array begins (0x11b9400). The command bar
// takes input in phase 5 and draws at most eight entries.
constexpr unsigned ItemsInputPhase=4,ItemRowLimit=0x180,AlternateRowLimit=256;
constexpr unsigned BarInputPhase=5,BarEntryLimit=8,BarEntryBytes=12;
constexpr unsigned TargetInputPhase=5,PlayerRecordBytes=0x80,LastPlayer=0x16;
constexpr std::size_t WindowBytes=ffx2menu::ListWindowBytes,NameCapacity=96,HelpCapacity=256;

enum class Kind : std::uint32_t {Row,NoAccessories,Command,Target};
struct ItemsSnapshot {
    bool automatic=false;
    std::uint32_t kind=0,quantity=0,hasQuantity=0,mpCost=0,unavailable=0,all=0;
    std::int32_t hp=0,mp=0,maxHp=0,maxMp=0;
    std::uint32_t nameBytes=0,helpBytes=0,charsetBytes=0;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,NameCapacity> name{};
    std::array<std::uint8_t,HelpCapacity> help{};
};
struct Entry {unsigned row=0,id=0,quantity=0;bool available=false,hasQuantity=false;};

ffx2menu::ListVisit listVisit; // Native owner only.

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}
std::uint32_t read32(uintptr_t p,std::uint32_t fallback=0) {return read<std::uint32_t>(p,fallback);}
// These modes share the input callback. Key Items opens a second window over
// the primary list. Each alternate row array is cleared as 256 four-byte rows.
struct ItemMode {unsigned mode,family;Ffx2Only owner,rows;};
constexpr ItemMode ItemModes[]={
    {2,9,Ffx2Only::ItemsWindow,Ffx2Only::AccessoryRows},
    {4,3,Ffx2Only::ItemsWindow,Ffx2Only::FieldAbilityRows},
    {6,7,Ffx2Only::KeyItemWindow,Ffx2Only::KeyItemRows},
};
bool alternateRow(unsigned mode,uintptr_t window,Entry& entry) {
    for(const auto& site:ItemModes) {
        if(site.mode!=mode) continue;
        if(entry.row>=AlternateRowLimit || read32(ffx2Address(site.owner))!=window) return false;
        std::uint8_t row[4]{};
        if(!copy(ffx2Address(site.rows)+4*entry.row,row,sizeof row)) return false;
        entry.id=row[0]|(unsigned{row[1]}<<8);
        if((entry.id>>12)!=site.family || (mode==6 && !row[3])) return false;
        // 0x37f810 draws accessory stock. 0x37fa6a draws nonzero MP cost.
        // Key items only draw a name; the help callback checks their +3 flag.
        entry.quantity=row[3];entry.available=mode!=2 || row[3]!=0;
        entry.hasQuantity=mode==2 || (mode==4 && row[3]!=0);
        return true;
    }
    return false;
}

// The focused row of the active Items or Key Items window. +0x84 is 1 while
// the command bar owns focus. Mode 0 rows: word id, byte usable, byte count.
bool readEntry(uintptr_t window,Entry& entry,unsigned& mode) {
    entry={};mode=0;
    if(!window || window>UINTPTR_MAX-WindowBytes || !ffx2MainStory()) return false;
    const bool primary=read32(ffx2Address(Ffx2Only::ItemsWindow))==window;
    if(!primary && read32(ffx2Address(Ffx2Only::KeyItemWindow))!=window) return false;
    std::uint8_t bytes[WindowBytes]{};
    if(!copy(window,bytes,sizeof bytes) || ffx2menu::windowDword(bytes,0x84)==1 || !ffx2menu::listRowIndex(bytes,ItemRowLimit,entry.row)) return false;
    mode=bytes[0x46];
    if(mode) return alternateRow(mode,window,entry);
    std::uint8_t row[4]{};
    if(!primary || !copy(ffx2Address(Ffx2Only::ItemRows)+4*entry.row,row,sizeof row)) return false;
    entry.id=row[0]|(unsigned{row[1]}<<8);
    entry.available=row[2]!=0;entry.quantity=row[3];entry.hasQuantity=true;
    return (entry.id>>12)==2;
}

uintptr_t textTable(unsigned id) {
    switch(id>>12) {
    case 2: return read32(ffx2Address(Ffx2Only::KernelItemText));
    case 3: return read32(ffx2Address(Ffx2Only::KernelAbilityText));
    case 7: return read32(ffx2Address(Ffx2Only::KernelKeyItemText));
    case 9: return read32(ffx2Address(Ffx2Only::KernelAccessoryText));
    default: return 0;
    }
}

// Preparation worker only. The game draws a pair only within its maximum.
void appendPair(std::wstring& line,const wchar_t* label,std::int32_t value,std::int32_t maximum) {
    if(maximum>0 && value>=0 && value<=maximum)
        line+=L", "+std::wstring(label)+L" "+std::to_wstring(value)+L"/"+std::to_wstring(maximum);
}
std::wstring targetLine(const ItemsSnapshot& s,const ffx2text::Charset& charset) {
    std::wstring line=L"All party members";
    if(!s.all) {
        line=ffx2text::menuLine(ffx2text::decode(s.name.data(),s.nameBytes,charset));
        if(line.empty()) return line;
        appendPair(line,L"HP",s.hp,s.maxHp);appendPair(line,L"MP",s.mp,s.maxMp);
    }
    if(s.unavailable) line+=L", unavailable";
    return line;
}
void prepareItems(const speechq::Header& header,const std::wstring& owned) {
    ItemsSnapshot s;
    if(!speechq::ownedSnapshot(header,owned,s)) return;
    if(s.kind==static_cast<std::uint32_t>(Kind::NoAccessories)) {
        ffx2menu::emitFocus({L"No accessories.",{}},true,header,"ffx2-items");
        return;
    }
    if(s.nameBytes>s.name.size() || s.helpBytes>s.help.size() || s.charsetBytes>s.charset.size()) return;
    ffx2text::Charset charset;
    if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    if(s.kind==static_cast<std::uint32_t>(Kind::Target)) {
        const auto line=targetLine(s,charset);
        if(!line.empty()) ffx2menu::emitFocus({line,{}},s.automatic,header,"ffx2-items");
        return;
    }
    auto line=ffx2text::menuLine(ffx2text::decode(s.name.data(),s.nameBytes,charset));
    if(line.empty()) return;
    if(s.hasQuantity) {
        line+=L", "+std::to_wstring(s.quantity);
        if(s.mpCost) line+=L" MP";
    }
    if(s.unavailable) line+=L", unavailable";
    ffx2menu::emitFocus({line,ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset))},
        s.automatic,header,"ffx2-items");
}

bool submit(ItemsSnapshot& s,unsigned epoch) {
    if(s.kind!=static_cast<std::uint32_t>(Kind::NoAccessories)) {
        s.charsetBytes=captureFfx2Charset(s.charset);
        if(!s.charsetBytes) return false;
    }
    return ffx2menu::captureFocus(speechq::Ffx2ItemsDomain,s,epoch);
}

// +0x98 is capacity (0x21db2a), including unused 0xff slots. Only populated
// rows increment the counter at 0x37d5aa.
bool noAccessories(uintptr_t window) {
    if(!window || window>UINTPTR_MAX-WindowBytes || !ffx2MainStory() ||
       read32(ffx2Address(Ffx2Only::ItemsWindow))!=window || read<std::uint8_t>(window+0x46,0)!=2 ||
       read32(window+0x84,1)) return false;
    const auto capacity=read32(window+0x98,~0u);
    return !capacity || (capacity==128 && read32(ffx2Address(Ffx2Only::AccessoryCount),~0u)==0);
}

void itemsBefore(Event& e) {
    Entry entry;unsigned mode=0;
    e.before[0]=readEntry(e.args[0],entry,mode);
}
void itemsAfter(Event& e) {
    const auto window=e.args[0];
    Entry entry;unsigned mode=0;
    const bool input=read32(window+0x28,~0u)==ItemsInputPhase;
    if(!input || !readEntry(window,entry,mode)) {
        if(input && noAccessories(window)) {
            constexpr std::uint64_t Empty=~std::uint64_t{0};
            if(listVisit.same(window,e.epoch,e.arrival,0,0,Empty)) return;
            ItemsSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::NoAccessories);
            if(submit(s,e.epoch)) listVisit={window,e.epoch,0,0,Empty};
            return;
        }
        if(listVisit.window==window) listVisit={};
        return;
    }
    // The mode and count are part of the row: Use changes the count in place.
    const auto state=(std::uint64_t{mode}<<32)|(std::uint64_t{entry.available}<<16)|entry.quantity;
    if(e.before[0] && listVisit.same(window,e.epoch,e.arrival,entry.row,entry.id,state)) return;
    const auto table=textTable(entry.id);if(!table) return;
    ItemsSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Row);
    s.quantity=entry.quantity;s.hasQuantity=entry.hasQuantity;
    s.mpCost=mode==4;s.unavailable=!entry.available;
    s.nameBytes=captureFfx2TableText(table,entry.id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
    if(s.nameBytes<2) return;
    // An entry the game greys out gets no help line (0x37eb80, 0x377820).
    if(entry.available)
        s.helpBytes=captureFfx2TableText(table,entry.id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
    if(submit(s,e.epoch)) listVisit={window,e.epoch,entry.row,entry.id,state};
}

// Command bar entries: label pointer +0x5c and help pointer +0x60, twelve
// bytes each. Count word +0x30, cursor word +0x4c, signed state byte +0x48
// (positive while a child list owns focus), +0x41 set while hidden.
struct BarState {unsigned phase=0,cursor=0,count=0;int state=-1;};
bool barWindow(uintptr_t bar) {return bar>=0x10000 && bar<=UINTPTR_MAX-(0x5c+BarEntryBytes*BarEntryLimit);}
BarState readBar(uintptr_t bar) {
    BarState s;
    s.phase=read32(bar+0x28,~0u);
    s.cursor=static_cast<unsigned>(read<std::int16_t>(bar+0x4c,-1));
    s.count=read<std::uint16_t>(bar+0x30,0xffff);
    s.state=read<std::int8_t>(bar+0x48,-1);
    return s;
}
void barBefore(Event& e) {
    if(!barWindow(e.args[0])) return;
    const auto s=readBar(e.args[0]);
    e.before[0]=1;e.before[1]=s.phase;e.before[2]=s.cursor;e.before[3]=s.count;e.before[4]=s.state;
}
// Both callbacks run while the Sell sub-bar is open. An inactive parent must
// neither take focus nor rearm the child on each input tick.
void barAfter(Event& e) {
    static ffx2menu::ListVisit primary,secondary; // Native owner only.
    const auto bar=e.args[0];
    if(!barWindow(bar) || !ffx2MainStory()) return;
    ffx2menu::ListVisit* visit=nullptr;
    if(read32(ffx2Address(Ffx2Only::CommandBar))==bar) visit=&primary;
    else if(read32(ffx2Address(Ffx2Only::SubBar))==bar) visit=&secondary;
    else return;
    const auto s=readBar(bar);
    if(s.count>BarEntryLimit || s.state!=0 || read<std::uint8_t>(bar+0x41,1) || s.phase!=BarInputPhase ||
       s.cursor>=s.count) {*visit={};return;}
    const bool moved=!e.before[0] || static_cast<unsigned>(e.before[1])!=s.phase ||
        static_cast<unsigned>(e.before[2])!=s.cursor || static_cast<unsigned>(e.before[3])!=s.count ||
        static_cast<int>(e.before[4])!=s.state;
    if(!moved && visit->same(bar,e.epoch,e.arrival,s.cursor,0,s.count)) return;
    const auto entry=bar+0x5c+BarEntryBytes*s.cursor;
    ItemsSnapshot snap{};snap.kind=static_cast<std::uint32_t>(Kind::Command);
    snap.nameBytes=captureFfx2Encoded(read32(entry),snap.name.data(),static_cast<unsigned>(snap.name.size()));
    if(snap.nameBytes<2) return;
    snap.helpBytes=captureFfx2Encoded(read32(entry+4),snap.help.data(),static_cast<unsigned>(snap.help.size()));
    if(submit(snap,e.epoch)) *visit={bar,e.epoch,s.cursor,0,s.count};
}

// Item target window (0x37fea0, opened only by the Items controller). Phase 5
// takes input (0x37e8f8). Cursor word +0x4c indexes the roster 0x362c70 reads.
// The all byte or the L/R toggle word targets everyone; otherwise confirm needs
// the character's bit in the mask. HP, MP, maximum HP and MP are at +0x1c.
struct Target {unsigned slot=0,character=0;bool all=false,available=false;std::int32_t vitals[4]{};};
bool readTarget(uintptr_t window,Target& t) {
    t={};
    if(!window || window>UINTPTR_MAX-WindowBytes || !ffx2MainStory() ||
       read32(ffx2Address(Ffx2Only::ItemTargetWindow))!=window || read32(window+0x28,~0u)!=TargetInputPhase) return false;
    const auto mask=read32(ffx2Address(Ffx2Only::ItemTargetMask));
    t.all=read<std::uint8_t>(ffx2Address(Ffx2Only::ItemTargetAll),0)==1 ||
        read<std::uint16_t>(ffx2Address(Ffx2Only::ItemTargetAllToggle),0)==1;
    if(t.all) {t.available=mask!=0;return true;}
    const auto cursor=read<std::int16_t>(window+0x4c,-1);
    if(cursor<0 || cursor>=read<std::int32_t>(ffx2Address(Ffx2Only::ItemTargetCount),0) ||
       cursor>=read<std::int32_t>(ffx2Address(Ffx2Only::CharacterRosterCount),0)) return false;
    const uintptr_t record=read32(ffx2Address(Ffx2Only::CharacterRoster)+4*cursor);
    t.slot=static_cast<unsigned>(cursor);t.character=record?read<std::uint8_t>(record,0xff):0xff;
    if(t.character>LastPlayer) return false;
    t.available=((mask>>t.character)&1)!=0;
    return copy(ffx2Address(Ffx2Only::PlayerStatus)+t.character*PlayerRecordBytes+0x1c,t.vitals,sizeof t.vitals);
}
void targetBefore(Event& e) {
    Target t;
    e.before[0]=readTarget(e.args[0],t);
}
void targetAfter(Event& e) {
    static ffx2menu::ListVisit visit; // Native owner only.
    const auto window=e.args[0];
    Target t;
    if(!readTarget(window,t)) {if(visit.window==window) visit={};return;}
    // Using an item keeps the window open: new HP or MP speaks the target again.
    const auto row=t.all?~0u:t.slot;
    const auto state=(std::uint64_t{t.all}<<63)|(std::uint64_t{t.available}<<62)|
        (std::uint64_t{static_cast<std::uint16_t>(t.vitals[0])}<<16)|static_cast<std::uint16_t>(t.vitals[1]);
    if(e.before[0] && visit.same(window,e.epoch,e.arrival,row,t.character,state)) return;
    ItemsSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Target);
    s.all=t.all;s.unavailable=!t.available;
    s.hp=t.vitals[0];s.mp=t.vitals[1];s.maxHp=t.vitals[2];s.maxMp=t.vitals[3];
    if(!t.all) {
        s.nameBytes=captureFfx2CharacterName(t.character,s.name.data(),static_cast<unsigned>(s.name.size()));
        if(s.nameBytes<2) return;
    }
    if(submit(s,e.epoch)) visit={window,e.epoch,row,t.character,state};
}

// Each prologue ends in the call to the input getter 0x37b250.
// push ebp; mov ebp,esp; sub esp,8; push ebx; push esi; push edi; call rel32.
constexpr std::uint8_t ItemsPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x56,0x57,0xe8};
// push ebp; mov ebp,esp; push esi; push edi; call rel32.
constexpr std::uint8_t BarPrologue[]={0x55,0x8b,0xec,0x56,0x57,0xe8};
// push ebp; mov ebp,esp; push ecx; push ebx; push esi; call rel32.
constexpr std::uint8_t TargetPrologue[]={0x55,0x8b,0xec,0x51,0x53,0x56,0xe8};
const ffx2menu::InputHook Hooks[]={
    {Ffx2Only::ItemsInput,ItemsPrologue,sizeof ItemsPrologue,itemsBefore,itemsAfter},
    {Ffx2Only::BarInput,BarPrologue,sizeof BarPrologue,barBefore,barAfter},
    {Ffx2Only::ItemTargetInput,TargetPrologue,sizeof TargetPrologue,targetBefore,targetAfter},
};
}

bool installFfx2Items() {
    return ffx2menu::installInputHooks(Hooks,speechq::Ffx2ItemsDomain,prepareItems,
        "FFX-2 items hooks refused: prologue mismatch at rva=%x");
}
}
#endif
