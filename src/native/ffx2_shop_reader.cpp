// FFX-2 main-story shop reader (module slot 9). Hooks the Buy and Sell list
// inputs, the two quantity inputs and the shared message constructor. It
// speaks the focused item with its price, owned count and help line, the
// quantity with its total, and the shop's capacity and insufficient-gil
// messages. The native owner copies encoded text and numbers into an owned
// snapshot; the preparation worker decodes and builds the line.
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
#include <array>
#include <cstring>
#include <string>

namespace ffx {
namespace {
// The buy builder 0x383cc0 takes up to 16 stock ids; sell rows hold 256.
constexpr unsigned BuyLimit=16,SellLimit=256,QuantityLimit=99;
// Shared list input 0x3830c0: phase 5 takes input, +0x42 shows the row.
constexpr unsigned ListInputPhase=5,QuantityInputPhase=3;
constexpr std::size_t NameCapacity=96,HelpCapacity=256;

enum class Kind : std::uint32_t {Selection,Quantity,LimitMessage};
struct ShopSnapshot {
    bool automatic=false;
    std::uint32_t kind=0,quantity=0,unitPrice=0,total=0,owned=0,equipped=0;
    std::uint32_t hasOwned=0,hasEquipped=0,nameBytes=0,helpBytes=0,charsetBytes=0;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,NameCapacity> name{};
    std::array<std::uint8_t,HelpCapacity> help{};
    ffx2text::FieldIconNames icons{};
};
struct Selection {unsigned phase=0,row=0,id=0,kind=0;bool rowOwned=false,valid=false;};

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}
std::uint32_t read32(uintptr_t p,std::uint32_t fallback=0) {return read<std::uint32_t>(p,fallback);}

// Item ids are 0x2xxx and accessory ids 0x9xxx (kernel tables 0x9f8170, 0x9f8190).
bool validItemId(unsigned id,bool accessory) {
    return accessory?(id>=0x9000 && id<=0x9fff):(id>=0x2000 && id<=0x2fff);
}
uintptr_t itemTable(unsigned id) {
    if(validItemId(id,false)) return read32(ffx2Address(Ffx2Only::KernelItemText));
    if(validItemId(id,true)) return read32(ffx2Address(Ffx2Only::KernelAccessoryText));
    return 0;
}

// The command bar hands focus to the Buy list, and the Sell sub-bar to the
// Sell list, when its signed byte +0x48 becomes positive.
bool parentActive(bool sell) {
    const auto parent=read32(ffx2Address(sell?Ffx2Only::SubBar:Ffx2Only::CommandBar));
    return parent && read<std::int8_t>(parent+0x48,0)>0;
}

bool buyRow(unsigned row,unsigned& id) {
    id=0;if(row>=BuyLimit) return false;
    const auto table=read32(ffx2Address(Ffx2Only::ShopStockTable));
    const auto key=read32(ffx2Address(Ffx2Only::ShopStockKey),0xffffffffu);
    uintptr_t record=0,strings=0;
    if(key>0xfff || !ffx2TableRecord(table,key,4+2*row,record,strings)) return false;
    id=read<std::uint16_t>(record+2+2*row,0);
    return validItemId(id,false) || validItemId(id,true);
}
// Sell mode 0 lists items and mode 2 accessories. Row byte +2 gates the
// stock panel (0x38479c) and byte +3 the name and price (0x3852d1).
bool sellRow(unsigned mode,unsigned row,unsigned& id,bool& rowOwned) {
    id=0;rowOwned=false;if(row>=SellLimit || (mode!=0 && mode!=2)) return false;
    const auto rows=ffx2Address(mode==0?Ffx2Only::ItemRows:Ffx2Only::AccessoryRows);
    std::uint8_t entry[4]{};if(!copy(rows+4*row,entry,sizeof entry)) return false;
    id=entry[0]|(unsigned{entry[1]}<<8);
    rowOwned=entry[2]==1;
    return entry[3]!=0 && validItemId(id,mode==2);
}

// Buy: base (item +0x88, accessory +0x20) times the multiplier over 100
// (0x383be0). Sell: a quarter of the base (0x3851fd, 0x385353).
bool itemPrice(unsigned id,bool sell,std::uint32_t& price) {
    price=0;const auto table=itemTable(id);if(!table) return false;
    const bool accessory=validItemId(id,true);
    uintptr_t record=0,strings=0;
    if(!ffx2TableRecord(table,id,accessory?0x24:0x8c,record,strings)) return false;
    std::uint32_t base=0;
    if(!copy(record+(accessory?0x20:0x88),&base,sizeof base)) return false;
    if(sell) price=base>>2;
    else {
        std::uint32_t multiplier=0;
        if(!copy(ffx2Address(Ffx2Only::GilMultiplier),&multiplier,sizeof multiplier)) return false;
        price=static_cast<std::uint32_t>(base*multiplier)/100;
    }
    return true;
}

bool readSelection(uintptr_t object,bool sell,Selection& out) {
    out={};if(!object || !ffx2MainStory() || !parentActive(sell)) return false;
    if(read32(ffx2Address(sell?Ffx2Only::ShopSellList:Ffx2Only::ShopBuyList))!=object) return false;
    out.phase=read32(object+0x28,0xffffffffu);
    out.kind=read<std::uint8_t>(object+0x46,0xff);
    const auto count=read<std::uint16_t>(object+0x30,0xffff);
    const auto row=read<std::int16_t>(object+0x4c,-1);
    const auto visible=read<std::uint8_t>(object+0x42,0);
    if(out.phase!=ListInputPhase || visible!=1 || count==0 || count>(sell?SellLimit:BuyLimit) ||
       row<0 || static_cast<unsigned>(row)>=count) return false;
    out.row=static_cast<unsigned>(row);
    if(sell?!sellRow(out.kind,out.row,out.id,out.rowOwned):!buyRow(out.row,out.id)) return false;
    out.valid=true;return true;
}

// Preparation worker only.
void prepareShop(const speechq::Header& header,const std::wstring& owned) {
    ShopSnapshot s;
    if(!speechq::ownedSnapshot(header,owned,s)) return;
    if(s.nameBytes>s.name.size() || s.helpBytes>s.help.size() || s.charsetBytes>s.charset.size()) return;
    if(s.kind==static_cast<std::uint32_t>(Kind::Quantity)) {
        ffx2menu::emitFocus({L"Quantity "+std::to_wstring(s.quantity)+L". Total: "+std::to_wstring(s.total)+L" gil",{}},
            true,header,"ffx2-shop");
        return;
    }
    ffx2text::Charset charset;
    if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    const auto name=ffx2text::menuLine(ffx2text::decode(s.name.data(),s.nameBytes,charset));
    if(name.empty()) return;
    if(s.kind==static_cast<std::uint32_t>(Kind::LimitMessage)) {
        ffx2menu::emitFocus({name,{}},true,header,"ffx2-shop");
        return;
    }
    if(s.kind!=static_cast<std::uint32_t>(Kind::Selection)) return;
    auto row=name+L". Price: "+std::to_wstring(s.unitPrice)+L" gil";
    if(s.hasOwned) row+=L". Owned: "+std::to_wstring(s.owned);
    if(s.hasEquipped) row+=L". Equipped: "+std::to_wstring(s.equipped);
    // The Help bar shows the item's help line for the focused row.
    ffx2menu::emitFocus({row,ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset,nullptr,&s.icons))},
        s.automatic,header,"ffx2-shop");
}

void captureSelection(const Selection& state,bool sell,unsigned epoch) {
    ShopSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Selection);
    if(!itemPrice(state.id,sell,s.unitPrice)) return;
    // Buy always shows the stock panel; Sell only when the row allows it.
    if(!sell || state.rowOwned) {
        const bool accessory=validItemId(state.id,true);
        const auto counts=ffx2Address(accessory?Ffx2Only::AccessoryCounts:Ffx2Only::ItemCounts)+2u*(state.id&0xffu);
        std::uint8_t bytes[2]{};
        if(!copy(counts,bytes,accessory?2u:1u)) return;
        s.owned=bytes[0];s.hasOwned=1;
        if(accessory) {s.equipped=bytes[1];s.hasEquipped=1;}
    }
    const auto table=itemTable(state.id);if(!table) return;
    s.nameBytes=captureFfx2TableText(table,state.id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
    if(!s.nameBytes) return;
    s.helpBytes=captureFfx2TableText(table,state.id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
    captureFfx2Icons(s.help.data(),s.helpBytes,s.icons);
    s.charsetBytes=captureFfx2Charset(s.charset);
    if(s.charsetBytes) ffx2menu::captureFocus(speechq::Ffx2ShopDomain,s,epoch);
}

// Speak a row on entry to the input phase and when the row, item or Sell
// category changes across the call.
void listBefore(Event& e,bool sell) {
    Selection s;readSelection(e.args[0],sell,s);
    e.before[0]=s.valid;e.before[1]=s.phase;e.before[2]=s.row;e.before[3]=s.id;e.before[4]=s.kind;
}
void listAfter(Event& e,bool sell) {
    Selection after;if(!readSelection(e.args[0],sell,after)) return;
    const bool changed=!e.before[0] || static_cast<unsigned>(e.before[2])!=after.row ||
        static_cast<unsigned>(e.before[3])!=after.id || static_cast<unsigned>(e.before[4])!=after.kind;
    if(changed) captureSelection(after,sell,e.epoch);
}
void buyBefore(Event& e) {listBefore(e,false);}
void buyAfter(Event& e) {listAfter(e,false);}
void sellBefore(Event& e) {listBefore(e,true);}
void sellAfter(Event& e) {listAfter(e,true);}

// Quantity owners render phase 3 with the amount at +0x4c, the item id at
// +0x60 and the unit price at +0x64; the total is their product (0x383b9d).
// Accept (phase 4) and cancel (phase 6) stay silent.
bool readQuantity(uintptr_t object,bool sell,unsigned& quantity,unsigned& id) {
    quantity=0;id=0;
    if(!object || !ffx2MainStory() ||
       read32(ffx2Address(sell?Ffx2Only::ShopSellAmount:Ffx2Only::ShopBuyAmount))!=object ||
       read32(object+0x28,0xffffffffu)!=QuantityInputPhase) return false;
    const auto amount=read<std::int16_t>(object+0x4c,-1);
    if(amount<1 || static_cast<unsigned>(amount)>QuantityLimit) return false;
    quantity=static_cast<unsigned>(amount);id=read32(object+0x60);
    return true;
}
void quantityBefore(Event& e,bool sell) {
    unsigned quantity=0,id=0;
    e.before[0]=readQuantity(e.args[0],sell,quantity,id);e.before[1]=quantity;e.before[2]=id;
}
void quantityAfter(Event& e,bool sell) {
    unsigned quantity=0,id=0;std::uint32_t unit=0;
    if(!readQuantity(e.args[0],sell,quantity,id) || (!validItemId(id,false) && !validItemId(id,true)) ||
       !copy(e.args[0]+0x64,&unit,sizeof unit)) return;
    if(e.before[0] && static_cast<unsigned>(e.before[1])==quantity && static_cast<unsigned>(e.before[2])==id) return;
    ShopSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Quantity);s.quantity=quantity;
    s.unitPrice=unit;s.total=static_cast<std::uint32_t>(unit*quantity);
    ffx2menu::captureFocus(speechq::Ffx2ShopDomain,s,e.epoch);
}
void buyQuantityBefore(Event& e) {quantityBefore(e,false);}
void buyQuantityAfter(Event& e) {quantityAfter(e,false);}
void sellQuantityBefore(Event& e) {quantityBefore(e,true);}
void sellQuantityAfter(Event& e) {quantityAfter(e,true);}

// Only the shop's own call (return 0x382eb3) is read; every other message
// constructed through 0x38a6f0 is left to its own reader.
void limitMessageBefore(Event& e) {
    if(e.caller!=ffx2Address(Ffx2Only::ShopLimitReturn) || !ffx2MainStory()) return;
    ShopSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::LimitMessage);
    s.nameBytes=captureFfx2Encoded(e.args[0],s.name.data(),static_cast<unsigned>(s.name.size()));
    if(s.nameBytes) s.charsetBytes=captureFfx2Charset(s.charset);
    if(s.nameBytes && s.charsetBytes) ffx2menu::captureFocus(speechq::Ffx2ShopDomain,s,e.epoch);
}

struct Hook {Ffx2Only name;const std::uint8_t* prologue;std::size_t bytes;Handler before,after;};
// push ebp; mov ebp,esp; mov eax,[parent bar]. The operand is checked too.
constexpr std::uint8_t ListPrologue[]={0x55,0x8b,0xec,0xa1};
// push ebp; mov ebp,esp; push ecx; push ebx; push esi; push edi; call rel32.
constexpr std::uint8_t QuantityPrologue[]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0xe8};
// push ebp; mov ebp,esp; push 0; push [ebp+0x10].
constexpr std::uint8_t MessagePrologue[]={0x55,0x8b,0xec,0x6a,0x00,0xff,0x75,0x10};
const Hook Hooks[]={
    {Ffx2Only::ShopBuyInput,ListPrologue,sizeof ListPrologue,buyBefore,buyAfter},
    {Ffx2Only::ShopSellInput,ListPrologue,sizeof ListPrologue,sellBefore,sellAfter},
    {Ffx2Only::ShopBuyAmountInput,QuantityPrologue,sizeof QuantityPrologue,buyQuantityBefore,buyQuantityAfter},
    {Ffx2Only::ShopSellAmountInput,QuantityPrologue,sizeof QuantityPrologue,sellQuantityBefore,sellQuantityAfter},
    {Ffx2Only::MessageWindow,MessagePrologue,sizeof MessagePrologue,limitMessageBefore,nullptr},
};
}

bool installFfx2Shop() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    for(const auto& hook:Hooks) {
        const auto target=ffx2Address(hook.name);
        std::uint8_t actual[sizeof QuantityPrologue]{};
        const bool list=hook.prologue==ListPrologue;
        const bool parentMatches=!list || read32(target+sizeof ListPrologue)==
            ffx2Address(hook.name==Ffx2Only::ShopBuyInput?Ffx2Only::CommandBar:Ffx2Only::SubBar);
        if(!parentMatches || !copy(target,actual,hook.bytes) || std::memcmp(actual,hook.prologue,hook.bytes)) {
            recordLog("FFX-2 shop hooks refused: prologue mismatch at rva=%x",ffx2Rva(hook.name));return false;
        }
    }
    speechq::registerDomain(speechq::Ffx2ShopDomain,prepareShop,nullptr);
    bool installed=true;
    for(const auto& hook:Hooks)
        installed=hookAddress(ffx2Address(hook.name),ffx2HookId(ffx2Rva(hook.name)),hook.before,hook.after) && installed;
    return installed;
}
}
#endif
