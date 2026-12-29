// FFX-2 main-story Items menu and command bar reader. Hooks the Items window
// input (use list, accessories, field abilities, key items) and the shared
// command bar input (Items Use/Sort/Key Items, shop Buy/Sell/Done and the Sell
// sub-bar). It speaks the focused row with its count or MP cost, an
// unavailable mark and the help line, and "No accessories." for an empty
// accessory list. The native owner copies encoded text and numbers into an
// owned snapshot; the preparation worker decodes and builds the line.
// Addresses and evidence: profile.hpp (ffx2OnlyAddresses).
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_table_text.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <algorithm>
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
constexpr std::size_t WindowBytes=0x9c,NameCapacity=96,HelpCapacity=256;

enum class Kind : std::uint32_t {Row,NoAccessories,Command};
struct ItemsSnapshot {
    bool automatic=false;
    std::uint32_t kind=0,quantity=0,hasQuantity=0,mpCost=0,unavailable=0;
    std::uint32_t nameBytes=0,helpBytes=0,charsetBytes=0;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,NameCapacity> name{};
    std::array<std::uint8_t,HelpCapacity> help{};
};
struct Entry {unsigned row=0,id=0,quantity=0;bool available=false,hasQuantity=false;};

// The last row spoken for one window. The window is an identity only. A new
// epoch, a new window or the first live observation speaks again.
struct Visit {
    uintptr_t window=0;
    unsigned epoch=0,row=0,id=0;
    std::uint64_t state=0;
    bool same(uintptr_t w,unsigned e,bool arrival,unsigned r,unsigned i,std::uint64_t s) const {
        return !arrival && window && window==w && epoch==e && row==r && id==i && state==s;
    }
};
Visit listVisit; // Native owner only.

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}
std::uint32_t read32(uintptr_t p,std::uint32_t fallback=0) {return read<std::uint32_t>(p,fallback);}
std::uint32_t dword(const std::uint8_t* bytes,std::size_t at) {
    std::uint32_t value=0;std::memcpy(&value,bytes+at,sizeof value);return value;
}

// The game forwards help only for focus >= 0 (0x37ebec), then clamps it to
// the column count. Each column has its own base index at +0x5c.
bool rowIndex(const std::uint8_t* window,unsigned& index) {
    const auto focus=static_cast<std::int8_t>(window[0x48]);
    const unsigned columns=window[0x45];
    std::int16_t row=0;std::memcpy(&row,window+0x4c,sizeof row);
    const auto count=dword(window,0x98);
    if(focus<0 || columns<1 || columns>2 || row<0 || !count) return false;
    const unsigned column=std::min<unsigned>(static_cast<unsigned>(focus),columns-1);
    index=dword(window,0x5c+4*column)+2u*static_cast<unsigned>(row);
    return index<count && index<ItemRowLimit;
}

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
    if(!copy(window,bytes,sizeof bytes) || dword(bytes,0x84)==1 || !rowIndex(bytes,entry.row)) return false;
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

// Preparation worker only.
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
    static Visit primary,secondary; // Native owner only.
    const auto bar=e.args[0];
    if(!barWindow(bar) || !ffx2MainStory()) return;
    Visit* visit=nullptr;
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

struct Hook {Ffx2Only name;const std::uint8_t* prologue;std::size_t bytes;Handler before,after;};
// Each prologue ends in the call to the input getter 0x37b250.
// push ebp; mov ebp,esp; sub esp,8; push ebx; push esi; push edi; call rel32.
constexpr std::uint8_t ItemsPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x56,0x57,0xe8};
// push ebp; mov ebp,esp; push esi; push edi; call rel32.
constexpr std::uint8_t BarPrologue[]={0x55,0x8b,0xec,0x56,0x57,0xe8};
const Hook Hooks[]={
    {Ffx2Only::ItemsInput,ItemsPrologue,sizeof ItemsPrologue,itemsBefore,itemsAfter},
    {Ffx2Only::BarInput,BarPrologue,sizeof BarPrologue,barBefore,barAfter},
};
}

bool installFfx2Items() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    for(const auto& hook:Hooks) {
        std::uint8_t actual[sizeof ItemsPrologue]{};
        if(!copy(ffx2Address(hook.name),actual,hook.bytes) || std::memcmp(actual,hook.prologue,hook.bytes)) {
            recordLog("FFX-2 items hooks refused: prologue mismatch at rva=%x",ffx2Rva(hook.name));return false;
        }
    }
    speechq::registerDomain(speechq::Ffx2ItemsDomain,prepareItems,nullptr);
    bool installed=true;
    for(const auto& hook:Hooks)
        installed=hookAddress(ffx2Address(hook.name),ffx2HookId(ffx2Rva(hook.name)),hook.before,hook.after) && installed;
    return installed;
}
}
#endif
