// FFX-2 shop reader: the production hooks and worker over synthetic native
// memory. Names, help lines, prices and glyphs are synthetic.
#include "../ffx2_table_text.hpp"
#include "../events.hpp"
#include "../log_capture.hpp"
#include "../profile.hpp"
#include "../settings.hpp"
#include "../speech_domains.hpp"
#include "../x2_boot.hpp"
#include "ffx2_focus_output.hpp"
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace {
using ffx::Ffx2Only;
uintptr_t Base=0x400000;
constexpr uintptr_t ItemTable=0x500000,AccessoryTable=0x600000,StockTable=0x700000;
constexpr uintptr_t ParentBuy=0x710000,ParentSell=0x711000,BuyWindow=0x720000,SellWindow=0x721000;
constexpr uintptr_t BuyQuantity=0x722000,SellQuantity=0x723000,Charset=0x730000,GilText=0x740000;
int checks=0,failures=0;
bool nativeOwner=true,queueAccepted=true,interrupted=false;
unsigned epoch=7,nativeOutputs=0;
std::map<uintptr_t,std::vector<std::uint8_t>> memory;
std::map<uintptr_t,std::pair<ffx::Handler,ffx::Handler>> hooks;
ffx::speechq::DomainHandler receiver=nullptr;
ffx::speechq::Header queuedHeader{};
std::wstring queued,spoken;
void check(bool ok,const char* name){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
uintptr_t at(Ffx2Only name){return Base+ffx::ffx2Rva(name);}
template<class T> void put(uintptr_t address,T value){auto& bytes=memory[address];bytes.resize(sizeof value);std::memcpy(bytes.data(),&value,sizeof value);}
void region(uintptr_t address,const std::vector<std::uint8_t>& bytes){memory[address]=bytes;}
// 74 one-byte glyphs then 118 two-byte glyphs: the 310-byte, 192-glyph shape.
const std::string Ascii=" .:,'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?-()/&";
std::vector<std::uint8_t> charset(){
    std::vector<std::uint8_t> bytes(Ascii.begin(),Ascii.end());
    for(unsigned i=0;i<118;++i){bytes.push_back(0xc3);bytes.push_back(0xa9);}
    return bytes;
}
std::vector<std::uint8_t> encode(const std::string& text){
    std::vector<std::uint8_t> out;
    for(char c:text) {
        if(c=='@') out.insert(out.end(),{0x0b,0x33});
        else out.push_back(static_cast<std::uint8_t>(0x30+Ascii.find(c)));
    }
    out.push_back(0);return out;
}
// One-range kernel table. "Name|Help" fills the name word (+0) and help word (+4).
std::vector<std::uint8_t> kernelTable(unsigned last,unsigned stride,const std::map<unsigned,std::string>& names){
    const std::uint32_t records=0x20,strings=(last+1)*stride;
    std::vector<std::uint8_t> table(records+strings+4096,0);
    const std::uint32_t header[]={1,0,0,0,last,stride,strings,records};std::memcpy(table.data(),header,sizeof header);
    unsigned cursor=0;
    for(const auto& [id,entry]:names){
        const auto record=records+(id&0xfff)*stride;const auto bar=entry.find('|');
        const std::string fields[]={entry.substr(0,bar),bar==std::string::npos?std::string{}:entry.substr(bar+1)};
        for(unsigned field=0;field<2;++field){
            const auto text=encode(fields[field]);const auto offset=static_cast<std::uint16_t>(cursor);
            std::memcpy(table.data()+record+4*field,&offset,2);
            std::memcpy(table.data()+strings+records+cursor,text.data(),text.size());cursor+=static_cast<unsigned>(text.size());
        }
    }
    return table;
}
void setPrologues(){
    // mov eax,[abs] operands carry the relocated parent bar addresses.
    const auto buyAbs=static_cast<std::uint32_t>(at(Ffx2Only::CommandBar)),sellAbs=static_cast<std::uint32_t>(at(Ffx2Only::SubBar));
    std::vector<std::uint8_t> a={0x55,0x8b,0xec,0xa1},b=a;
    for(unsigned i=0;i<4;++i){a.push_back(static_cast<std::uint8_t>(buyAbs>>(8*i)));b.push_back(static_cast<std::uint8_t>(sellAbs>>(8*i)));}
    region(at(Ffx2Only::ShopBuyInput),a);region(at(Ffx2Only::ShopSellInput),b);
    for(auto name:{Ffx2Only::ShopBuyAmountInput,Ffx2Only::ShopSellAmountInput})region(at(name),{0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0xe8});
    region(at(Ffx2Only::MessageWindow),{0x55,0x8b,0xec,0x6a,0x00,0xff,0x75,0x10});
}
void setup(){
    memory.clear();hooks.clear();queued.clear();spoken.clear();receiver=nullptr;setPrologues();
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    put(at(Ffx2Only::Charset),static_cast<std::uint32_t>(Charset));region(Charset,charset());
    put(at(Ffx2Only::CommandBar),static_cast<std::uint32_t>(ParentBuy));put(at(Ffx2Only::SubBar),static_cast<std::uint32_t>(ParentSell));
    put(ParentBuy+0x48,std::int8_t{1});put(ParentSell+0x48,std::int8_t{1});
    put(at(Ffx2Only::ShopBuyList),static_cast<std::uint32_t>(BuyWindow));put(at(Ffx2Only::ShopSellList),static_cast<std::uint32_t>(SellWindow));
    put(at(Ffx2Only::ShopBuyAmount),static_cast<std::uint32_t>(BuyQuantity));put(at(Ffx2Only::ShopSellAmount),static_cast<std::uint32_t>(SellQuantity));
    for(auto [object,phase]:{std::pair{BuyWindow,5u},std::pair{SellWindow,5u},std::pair{BuyQuantity,3u},std::pair{SellQuantity,3u}}){
        put(object+0x28,phase);put(object+0x30,std::uint16_t{3});put(object+0x42,std::uint8_t{1});
        put(object+0x46,std::uint8_t{0});put(object+0x4c,std::int16_t{0});
    }
    // Stock record 1 (stride 34): Potion, Hi-Potion, Ring, and Potion again in slot 15.
    std::vector<std::uint8_t> stock(0x40+2*34,0);const std::uint32_t sh[]={1,0,0,0,1,34,2*34,0x40};
    std::memcpy(stock.data(),sh,sizeof sh);const auto rec=0x40+34;std::uint16_t id=0x2001;
    std::memcpy(stock.data()+rec+2,&id,2);id=0x2002;std::memcpy(stock.data()+rec+4,&id,2);
    id=0x9001;std::memcpy(stock.data()+rec+6,&id,2);id=0x2001;std::memcpy(stock.data()+rec+2+2*15,&id,2);region(StockTable,stock);
    put(at(Ffx2Only::ShopStockTable),static_cast<std::uint32_t>(StockTable));put(at(Ffx2Only::ShopStockKey),std::uint32_t{1});
    region(ItemTable,kernelTable(2,0x8c,{{0x2001,"Potion|Restores 200 HP."},{0x2002,"Hi-Potion"}}));
    region(AccessoryTable,kernelTable(2,0x24,{{0x9001,"Ring"}}));
    put(at(Ffx2Only::KernelItemText),static_cast<std::uint32_t>(ItemTable));put(at(Ffx2Only::KernelAccessoryText),static_cast<std::uint32_t>(AccessoryTable));
    auto rows=std::vector<std::uint8_t>(256*4,0);const std::uint8_t item[]={1,0x20,1,1},accessory[]={1,0x90,1,1};
    std::memcpy(rows.data(),item,4);std::memcpy(rows.data()+16*4,item,4);region(at(Ffx2Only::ItemRows),rows);
    std::memcpy(rows.data(),accessory,4);for(unsigned row:{15u,16u,255u})std::memcpy(rows.data()+row*4,accessory,4);region(at(Ffx2Only::AccessoryRows),rows);
    std::uint32_t basePrice=1234;std::memcpy(memory[ItemTable].data()+0x20+1*0x8c+0x88,&basePrice,4);
    basePrice=456;std::memcpy(memory[ItemTable].data()+0x20+2*0x8c+0x88,&basePrice,4);
    basePrice=800;std::memcpy(memory[AccessoryTable].data()+0x20+1*0x24+0x20,&basePrice,4);
    std::vector<std::uint8_t> owned(512,0);owned[2]=3;region(at(Ffx2Only::ItemCounts),owned);owned[2]=2;owned[3]=1;region(at(Ffx2Only::AccessoryCounts),owned);
    put(at(Ffx2Only::GilMultiplier),std::uint32_t{100});
    put(BuyQuantity+0x60,std::uint32_t{0x2001});put(BuyQuantity+0x64,std::uint32_t{1234});put(BuyQuantity+0x4c,std::int16_t{1});
    put(SellQuantity+0x60,std::uint32_t{0x2001});put(SellQuantity+0x64,std::uint32_t{308});put(SellQuantity+0x4c,std::int16_t{1});
    region(GilText,encode("No gil"));
}
// The worker runs with no game memory mapped.
void drain(){
    decltype(memory) saved;memory.swap(saved);nativeOwner=false;
    if(receiver&&!queued.empty())receiver(queuedHeader,queued);
    memory.swap(saved);nativeOwner=true;queued.clear();
}
std::wstring runHook(Ffx2Only name,uintptr_t object,const std::function<void()>& change={}){
    auto it=hooks.find(at(name));
    if(it==hooks.end()||!it->second.first){check(false,"fixture called an uninstalled shop hook");return{};}
    ffx::Event e;e.rva=ffx::ffx2Rva(name);e.epoch=epoch;e.args[0]=object;it->second.first(e);if(change)change();if(it->second.second)it->second.second(e);
    drain();auto text=spoken;spoken.clear();return text;
}
std::wstring enterList(Ffx2Only name,uintptr_t object){
    put(object+0x28,std::uint32_t{4});
    return runHook(name,object,[=]{put(object+0x28,std::uint32_t{5});});
}
}

namespace ffx {
uintptr_t address(unsigned rva){return rva?Base+rva:Base;}
unsigned generation(){return epoch;}
bool copy(uintptr_t source,void* out,size_t size){
    check(nativeOwner,"game memory is only copied on native hook owner");
    for(const auto& [start,bytes]:memory)if(source>=start&&source-start<=bytes.size()&&size<=bytes.size()-(source-start)){
        std::memcpy(out,bytes.data()+(source-start),size);return true;}
    return false;
}
bool hookAddress(uintptr_t target,unsigned id,Handler before,Handler after){
    check(target==address(id&0x00ffffffu),"hook target follows relocated module base");hooks[target]={before,after};return true;
}
bool outputAt(const std::wstring&,bool,const char*,unsigned){++nativeOutputs;return true;}
void formatLogCapture(LogCapture&,char*,size_t){}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){check(domain==Ffx2ShopDomain,"shop registers its own worker domain");receiver=fn;}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current){
    check(nativeOwner,"snapshot queued on native owner");check(domain==Ffx2ShopDomain,"snapshot uses shop domain");
    if(!queueAccepted)return false;
    queued.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));queuedHeader.generation=current;return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool interrupt){
    check(!nativeOwner,"shop text assembled on preparation worker");spoken=std::move(text);interrupted=interrupt;return true;
}
}
}

namespace {
using namespace ffx;
void detailChecks(){
    constexpr uintptr_t bindings=0x3000000,keyLabel=0x3001000;
    put(at(Ffx2Only::InputConfig),bindings);put(at(Ffx2Only::IconDevice),0u);
    put(bindings+0x1a4+10*4,31u);put(at(Ffx2Only::KeyNames)+31*4,keyLabel);
    region(keyLabel,{'D',0});
    const auto savedTable=memory[ItemTable];
    auto itemTable=kernelTable(2,0x8c,{{0x2001,"Potion|Press @ to apply."},{0x2002,"Hi-Potion"}});
    for(unsigned id:{1u,2u}) {
        const auto price=0x20+id*0x8c+0x88;
        std::memcpy(itemTable.data()+price,savedTable.data()+price,4);
    }
    region(ItemTable,itemTable);
    setSetting(Setting::AutoDetail,0);speechq::repeatLine.clear();
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow)==L"Potion. Price: 1234 gil. Owned: 3" &&
        speechq::repeatLine==L"Potion. Price: 1234 gil. Owned: 3. Press D to apply.","Autodetail Off keeps the item help for repeat");
    check(interrupted,"shop focus interrupts the previous line");
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow)==L"Potion. Price: 1234 gil. Owned: 3","re-entry speaks the row again");
    put(BuyWindow+0x4c,std::int16_t{1});speechq::repeatLine=L"stale";
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow)==L"Hi-Potion. Price: 456 gil. Owned: 0","an item without help speaks the row alone");
    put(BuyWindow+0x4c,std::int16_t{0});
    region(ItemTable,savedTable);
    setSetting(Setting::AutoDetail,1);
}
void tests(){
    nativeProfile=NativeProfile::Reference;Base=0x400000;hooks.clear();
    check(!installFfx2Shop()&&hooks.empty()&&!receiver,"FFX profile installs no shop reader or worker");
    nativeProfile=NativeProfile::Ffx2;setup();
    check(installFfx2Shop()&&hooks.size()==5&&receiver,"verified profile and all five prologues install hooks and worker");
    detailChecks();
    auto text=enterList(Ffx2Only::ShopBuyInput,BuyWindow);
    check(text==L"Potion. Price: 1234 gil. Owned: 3. Restores 200 HP.","buy list speaks item, computed gil price, owned count and help line");
    check(nativeOutputs==0,"hooks never speak directly");
    put(BuyWindow+0x4c,std::int16_t{0});text=runHook(Ffx2Only::ShopBuyInput,BuyWindow,[&]{put(BuyWindow+0x4c,std::int16_t{1});});
    check(text==L"Hi-Potion. Price: 456 gil. Owned: 0","buy row change speaks the selection after the call");
    check(runHook(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"unchanged row stays silent");
    put(at(Ffx2Only::GilMultiplier),std::uint32_t{150});put(BuyWindow+0x4c,std::int16_t{0});
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).find(L"Price: 1851 gil")!=std::wstring::npos,"buy price applies the gil multiplier");
    put(at(Ffx2Only::GilMultiplier),std::uint32_t{100});
    put(BuyWindow+0x30,std::uint16_t{16});put(BuyWindow+0x4c,std::int16_t{15});
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).find(L"Potion")!=std::wstring::npos,"buy row 15 is valid in its 16-slot stock block");
    put(BuyWindow+0x30,std::uint16_t{17});put(BuyWindow+0x4c,std::int16_t{16});
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"buy row 16 exceeds the 16-slot stock bound");
    put(BuyWindow+0x30,std::uint16_t{3});put(BuyWindow+0x4c,std::int16_t{0});
    check(runHook(Ffx2Only::ShopBuyInput,BuyWindow,[&]{put(BuyWindow+0x4c,std::int16_t{-1});}).empty(),"negative buy row suppressed");
    put(BuyWindow+0x4c,std::int16_t{0});put(BuyWindow+0x28,std::uint32_t{6});
    check(runHook(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"cancel/closed phase suppressed");put(BuyWindow+0x28,std::uint32_t{5});
    put(BuyWindow+0x42,std::uint8_t{0});check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"hidden buy row suppressed");put(BuyWindow+0x42,std::uint8_t{1});
    put(BuyWindow+0x4c,std::int16_t{1});
    auto hiPotion=memory[ItemTable];std::uint32_t zeroPrice=0;std::memcpy(hiPotion.data()+0x20+2*0x8c+0x88,&zeroPrice,4);region(ItemTable,hiPotion);
    text=enterList(Ffx2Only::ShopBuyInput,BuyWindow);check(text.find(L"Hi-Potion. Price: 0 gil")!=std::wstring::npos,"zero price stays explicit");
    put(BuyWindow+0x4c,std::int16_t{2});text=enterList(Ffx2Only::ShopBuyInput,BuyWindow);
    check(text==L"Ring. Price: 800 gil. Owned: 2. Equipped: 1","buy accessory uses its own record, price field and equipped count");
    put(BuyWindow+0x30,std::uint16_t{4});put(BuyWindow+0x4c,std::int16_t{3});
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"unstocked row id is suppressed");put(BuyWindow+0x30,std::uint16_t{3});
    put(BuyWindow+0x4c,std::int16_t{0});put(ParentBuy+0x48,std::int8_t{0});
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"inactive command bar keeps the Buy list silent");put(ParentBuy+0x48,std::int8_t{1});
    auto listPtr=memory[at(Ffx2Only::ShopBuyList)];put(at(Ffx2Only::ShopBuyList),std::uint32_t{BuyWindow+4});
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"selection from a different shop list object is suppressed");
    region(at(Ffx2Only::ShopBuyList),listPtr);
    put(at(Ffx2Only::ShopStockKey),std::uint32_t{0x1000});
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"stock key outside twelve bits is refused");
    put(at(Ffx2Only::ShopStockKey),std::uint32_t{1});
    put(BuyWindow+0x28,std::uint32_t{6});check(runHook(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"cancel remains silent");
    put(BuyWindow+0x28,std::uint32_t{4});text=runHook(Ffx2Only::ShopBuyInput,BuyWindow,[&]{put(BuyWindow+0x28,std::uint32_t{5});});
    check(text.find(L"Potion")!=std::wstring::npos,"re-entry after cancel speaks the focused row once");
    // Sell
    put(SellWindow+0x46,std::uint8_t{0});
    text=enterList(Ffx2Only::ShopSellInput,SellWindow);
    check(text==L"Potion. Price: 308 gil. Owned: 3. Restores 200 HP.","sell item speaks a quarter price and guarded owned count");
    put(ParentSell+0x48,std::int8_t{0});
    check(enterList(Ffx2Only::ShopSellInput,SellWindow).empty(),"inactive Sell sub-bar keeps the Sell list silent");put(ParentSell+0x48,std::int8_t{1});
    put(SellWindow+0x46,std::uint8_t{2});text=enterList(Ffx2Only::ShopSellInput,SellWindow);
    check(text==L"Ring. Price: 200 gil. Owned: 2. Equipped: 1","sell accessory and equipped count");
    put(SellWindow+0x46,std::uint8_t{1});check(enterList(Ffx2Only::ShopSellInput,SellWindow).empty(),"unknown Sell category stays silent");
    put(SellWindow+0x46,std::uint8_t{2});
    put(SellWindow+0x4c,std::int16_t{0});text=runHook(Ffx2Only::ShopSellInput,SellWindow,[&]{put(SellWindow+0x46,std::uint8_t{0});});
    check(text.find(L"Potion")!=std::wstring::npos,"switching Sell category on the same row speaks the new item");
    put(SellWindow+0x46,std::uint8_t{2});
    put(SellWindow+0x30,std::uint16_t{256});put(SellWindow+0x4c,std::int16_t{16});
    check(enterList(Ffx2Only::ShopSellInput,SellWindow).find(L"Ring")!=std::wstring::npos,"sell row 16 is within the 256-row table");
    put(SellWindow+0x4c,std::int16_t{15});check(enterList(Ffx2Only::ShopSellInput,SellWindow).find(L"Ring")!=std::wstring::npos,"sell row 15 is supported");
    put(SellWindow+0x4c,std::int16_t{255});check(enterList(Ffx2Only::ShopSellInput,SellWindow).find(L"Ring")!=std::wstring::npos,"sell row 255 is supported at the bound");
    put(SellWindow+0x4c,std::int16_t{256});check(enterList(Ffx2Only::ShopSellInput,SellWindow).empty(),"sell row beyond the 256-row bound suppressed");
    put(SellWindow+0x30,std::uint16_t{2});put(SellWindow+0x4c,std::int16_t{0});
    // Quantity
    put(BuyQuantity+0x4c,std::int16_t{2});text=runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity,[&]{put(BuyQuantity+0x4c,std::int16_t{3});});
    check(text==L"Quantity 3. Total: 3702 gil","buy quantity update speaks changed amount and total");
    put(BuyQuantity+0x4c,std::int16_t{2});text=runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity,[&]{put(BuyQuantity+0x4c,std::int16_t{1});});
    check(text==L"Quantity 1. Total: 1234 gil","buy quantity lower endpoint accepted");
    put(BuyQuantity+0x4c,std::int16_t{98});text=runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity,[&]{put(BuyQuantity+0x4c,std::int16_t{99});});
    check(text==L"Quantity 99. Total: 122166 gil","buy quantity upper endpoint accepted");
    put(BuyQuantity+0x4c,std::int16_t{100});check(runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity).empty(),"quantity above 99 suppressed");
    put(BuyQuantity+0x4c,std::int16_t{0});check(runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity).empty(),"zero quantity suppressed");
    put(SellQuantity+0x4c,std::int16_t{1});text=runHook(Ffx2Only::ShopSellAmountInput,SellQuantity,[&]{put(SellQuantity+0x4c,std::int16_t{2});});
    check(text==L"Quantity 2. Total: 616 gil","sell quantity update speaks total from unit price");
    put(SellQuantity+0x4c,std::int16_t{98});text=runHook(Ffx2Only::ShopSellAmountInput,SellQuantity,[&]{put(SellQuantity+0x4c,std::int16_t{99});});
    check(text==L"Quantity 99. Total: 30492 gil","sell quantity upper endpoint accepted");
    put(BuyQuantity+0x4c,std::int16_t{2});put(BuyQuantity+0x28,std::uint32_t{4});
    check(runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity).empty(),"quantity confirmation does not invent success speech");
    put(BuyQuantity+0x60,std::uint32_t{0x1001});put(BuyQuantity+0x28,std::uint32_t{3});put(BuyQuantity+0x4c,std::int16_t{1});
    check(runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity,[&]{put(BuyQuantity+0x4c,std::int16_t{2});}).empty(),"quantity for a non-item id stays silent");
    put(BuyQuantity+0x60,std::uint32_t{0x2001});
    put(at(Ffx2Only::ShopBuyAmount),std::uint32_t{BuyQuantity+4});
    check(runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity,[&]{put(BuyQuantity+0x4c,std::int16_t{3});}).empty(),"another quantity window stays silent");
    put(at(Ffx2Only::ShopBuyAmount),static_cast<std::uint32_t>(BuyQuantity));
    put(BuyQuantity+0x4c,std::int16_t{1});put(BuyQuantity+0x64,std::uint32_t{0});put(BuyQuantity+0x28,std::uint32_t{2});
    check(runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity,[&]{put(BuyQuantity+0x28,std::uint32_t{3});})==L"Quantity 1. Total: 0 gil","quantity entry speaks first amount and zero total");
    check(runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity).empty(),"unchanged quantity stays silent");
    check(runHook(Ffx2Only::ShopBuyAmountInput,BuyQuantity,[&]{put(BuyQuantity+0x28,std::uint32_t{6});}).empty(),"quantity cancellation stays silent");
    // Limit messages
    auto msg=hooks.find(at(Ffx2Only::MessageWindow));check(msg!=hooks.end()&&msg->second.first,"shared message constructor is hooked");
    if(msg!=hooks.end()){
        Event e;e.epoch=epoch;e.args[0]=GilText;e.caller=at(Ffx2Only::ShopLimitReturn);msg->second.first(e);drain();
        check(spoken==L"No gil","the shop's own caller copies the game text");spoken.clear();
        e.caller=at(Ffx2Only::ShopLimitReturn)+1;msg->second.first(e);drain();check(spoken.empty(),"other message callers are ignored");
        e.caller=at(Ffx2Only::ShopLimitReturn);put(at(Ffx2Only::LastMissionFlag),std::uint8_t{1});msg->second.first(e);drain();
        check(spoken.empty(),"Last Mission messages are ignored");put(at(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    }
    check(runHook(Ffx2Only::ShopSellInput,SellWindow).empty(),"idle sell focus stays silent");
    put(SellWindow+0x46,std::uint8_t{0});memory[at(Ffx2Only::ItemRows)][2]=0;
    check(enterList(Ffx2Only::ShopSellInput,SellWindow)==L"Potion. Price: 308 gil. Restores 200 HP.","sell item with hidden stock panel omits the count");
    memory[at(Ffx2Only::ItemRows)][3]=0;
    check(enterList(Ffx2Only::ShopSellInput,SellWindow).empty(),"undrawn sell name and price are silent");
    auto savedCharset=memory[Charset];memory[Charset][100]=0xff;
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"malformed charset suppresses decoded shop speech");region(Charset,savedCharset);
    memory.erase(Charset);check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"missing charset suppresses shop speech");region(Charset,savedCharset);
    queueAccepted=false;
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"queue pressure drops the owned packet without native speech");queueAccepted=true;
    // Queue a packet, retire its generation, then run the worker.
    auto buyHook=hooks.at(at(Ffx2Only::ShopBuyInput));Event stale;stale.epoch=epoch;stale.args[0]=BuyWindow;put(BuyWindow+0x28,std::uint32_t{4});
    buyHook.first(stale);put(BuyWindow+0x28,std::uint32_t{5});buyHook.second(stale);
    check(!queued.empty(),"stale-generation check starts with a queued packet");
    ++epoch;drain();check(spoken.empty(),"generation change drops the stale shop packet");
    // Main-story only.
    put(at(Ffx2Only::StoryMode),std::uint32_t{1});
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"other story modes stay silent");
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{1});
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"Last Mission stays silent");
    // One mismatch keeps every hook and the worker off.
    Base=0x500000;setup();memory[at(Ffx2Only::ShopBuyInput)][0]=0;
    check(!installFfx2Shop()&&hooks.empty()&&!receiver,"one mismatched prologue installs nothing");
    setup();memory[at(Ffx2Only::ShopSellInput)][4]^=1;
    check(!installFfx2Shop()&&hooks.empty(),"a list prologue loading another parent installs nothing");
    setup();memory[at(Ffx2Only::MessageWindow)][7]=0x0c;
    check(!installFfx2Shop()&&hooks.empty(),"a message prologue mismatch installs nothing");
    // The prologue operands relocate with the executable base.
    Base=0x600000;setup();check(installFfx2Shop()&&hooks.size()==5,"relocated module prologues install against the relocated base");
    // Short native records never produce a row.
    auto shortTable=memory[ItemTable];std::uint32_t shortStride=0x24;std::memcpy(shortTable.data()+20,&shortStride,4);region(ItemTable,shortTable);
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"item record stride too short refuses price and name");
    setup();installFfx2Shop();auto missing=memory[ItemTable];missing.resize(0x134);region(ItemTable,missing);
    check(enterList(Ffx2Only::ShopBuyInput,BuyWindow).empty(),"missing native item fields suppress row speech");
}
}
int main(){tests();std::printf("FFX-2 shop fixture: %d checks, %d failures.\n",checks,failures);return failures?1:0;}
