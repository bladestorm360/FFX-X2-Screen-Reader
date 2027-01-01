// FFX-2 Items reader: the production hooks and worker over synthetic native
// memory. Names, help lines, counts and glyphs are synthetic.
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
constexpr uintptr_t ItemTable=0x500000,AccessoryTable=0x540000,AbilityTable=0x580000,KeyItemTable=0x5c0000;
constexpr uintptr_t Window=0x700000,KeyWindow=0x701000,Bar=0x710000,SubBar=0x711000,Charset=0x730000;
constexpr uintptr_t BarText=0x740000,Target=0x720000,Roster=0x750000;
int checks=0,failures=0;
bool nativeOwner=true,queueAccepted=true;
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
// Writes inside an existing region, so one copy can read the whole object.
template<class T> void poke(uintptr_t address,T value){
    for(auto& [start,bytes]:memory)if(address>=start&&address-start+sizeof value<=bytes.size()){
        std::memcpy(bytes.data()+(address-start),&value,sizeof value);return;}
    check(false,"fixture pokes mapped memory");
}
void row(Ffx2Only rows,unsigned index,std::uint16_t id,std::uint8_t third,std::uint8_t fourth){
    poke(at(rows)+4*index,id);poke(at(rows)+4*index+2,third);poke(at(rows)+4*index+3,fourth);
}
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
void barEntry(uintptr_t bar,unsigned index,const std::string& label,const std::string& help){
    const auto text=BarText+0x100*(index+8*(bar==SubBar));
    region(text,encode(label));region(text+0x80,encode(help));
    poke(bar+0x5c+12*index,static_cast<std::uint32_t>(text));poke(bar+0x60+12*index,static_cast<std::uint32_t>(text+0x80));
}
void setup(){
    memory.clear();hooks.clear();queued.clear();spoken.clear();receiver=nullptr;
    region(at(Ffx2Only::ItemsInput),{0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x56,0x57,0xe8});
    region(at(Ffx2Only::BarInput),{0x55,0x8b,0xec,0x56,0x57,0xe8});
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    put(at(Ffx2Only::Charset),static_cast<std::uint32_t>(Charset));region(Charset,charset());
    region(ItemTable,kernelTable(3,0x8c,{{0x2001,"Potion|Restores 200 HP."},{0x2002,"Hi-Potion|Restores 1000 HP."},{0x2003,"Ether"}}));
    region(AccessoryTable,kernelTable(2,0x24,{{0x9001,"Ring|Raises defense."}}));
    region(AbilityTable,kernelTable(2,0x14,{{0x3001,"Libra|Shows enemy data."}}));
    region(KeyItemTable,kernelTable(2,0x14,{{0x7001,"Map|A worn map."}}));
    put(at(Ffx2Only::KernelItemText),static_cast<std::uint32_t>(ItemTable));put(at(Ffx2Only::KernelAccessoryText),static_cast<std::uint32_t>(AccessoryTable));
    put(at(Ffx2Only::KernelAbilityText),static_cast<std::uint32_t>(AbilityTable));put(at(Ffx2Only::KernelKeyItemText),static_cast<std::uint32_t>(KeyItemTable));
    region(at(Ffx2Only::ItemRows),std::vector<std::uint8_t>(0x180*4,0));
    for(auto rows:{Ffx2Only::AccessoryRows,Ffx2Only::FieldAbilityRows,Ffx2Only::KeyItemRows})region(at(rows),std::vector<std::uint8_t>(256*4,0));
    row(Ffx2Only::ItemRows,0,0x2001,1,3);row(Ffx2Only::ItemRows,1,0x2002,0,1);row(Ffx2Only::ItemRows,2,0x2003,1,5);
    row(Ffx2Only::AccessoryRows,0,0x9001,0,2);row(Ffx2Only::FieldAbilityRows,0,0x3001,0,2);row(Ffx2Only::KeyItemRows,0,0x7001,0,1);
    put(at(Ffx2Only::AccessoryCount),std::uint32_t{1});
    put(at(Ffx2Only::ItemsWindow),static_cast<std::uint32_t>(Window));put(at(Ffx2Only::KeyItemWindow),std::uint32_t{0});
    for(auto window:{Window,KeyWindow}){
        region(window,std::vector<std::uint8_t>(0x9c,0));
        poke(window+0x28,std::uint32_t{4});poke(window+0x45,std::uint8_t{2});poke(window+0x5c+4,std::uint32_t{1});
        poke(window+0x98,std::uint32_t{0x180});
    }
    put(at(Ffx2Only::CommandBar),static_cast<std::uint32_t>(Bar));put(at(Ffx2Only::SubBar),static_cast<std::uint32_t>(SubBar));
    for(auto bar:{Bar,SubBar}){
        region(bar,std::vector<std::uint8_t>(0x100,0));
        poke(bar+0x28,std::uint32_t{5});poke(bar+0x30,std::uint16_t{3});
    }
    barEntry(Bar,0,"Use","Use an item.");barEntry(Bar,1,"Sort","");barEntry(Bar,2,"Key Items","View key items.");
    barEntry(SubBar,0,"Items","");barEntry(SubBar,1,"Accessories","");
    region(at(Ffx2Only::ItemTargetInput),{0x55,0x8b,0xec,0x51,0x53,0x56,0xe8});
    put(at(Ffx2Only::ItemTargetWindow),static_cast<std::uint32_t>(Target));
    region(Target,std::vector<std::uint8_t>(0x9c,0));poke(Target+0x28,std::uint32_t{5});
    put(at(Ffx2Only::ItemTargetCount),std::int32_t{2});put(at(Ffx2Only::CharacterRosterCount),std::int32_t{2});
    put(at(Ffx2Only::ItemTargetAll),std::uint8_t{0});put(at(Ffx2Only::ItemTargetMask),std::uint32_t{1});
    put(at(Ffx2Only::ItemTargetAllToggle),std::uint16_t{0});
    region(Roster,{0,2});
    region(at(Ffx2Only::CharacterRoster),std::vector<std::uint8_t>(8,0));
    poke(at(Ffx2Only::CharacterRoster),static_cast<std::uint32_t>(Roster));poke(at(Ffx2Only::CharacterRoster)+4,static_cast<std::uint32_t>(Roster+1));
    region(at(Ffx2Only::PlayerStatus),std::vector<std::uint8_t>(23*0x80,0));
    const std::int32_t yuna[]={120,10,450,30},paine[]={0,20,500,25};
    for(unsigned i=0;i<4;++i){poke(at(Ffx2Only::PlayerStatus)+0x1c+4*i,yuna[i]);poke(at(Ffx2Only::PlayerStatus)+2*0x80+0x1c+4*i,paine[i]);}
    put(at(Ffx2Only::NameTableIndex),std::int32_t{0});
    std::vector<std::uint8_t> names(3*40,0);
    for(const auto& [index,name]:std::map<unsigned,std::string>{{0,"Yuna"},{2,"Paine"}}){const auto text=encode(name);std::copy(text.begin(),text.end(),names.begin()+40*index);}
    region(at(Ffx2Only::CharacterNames),names);
}
// The worker runs with no game memory mapped.
void drain(){
    decltype(memory) saved;memory.swap(saved);nativeOwner=false;
    if(receiver&&!queued.empty())receiver(queuedHeader,queued);
    memory.swap(saved);nativeOwner=true;queued.clear();
}
std::wstring runHook(Ffx2Only name,uintptr_t object,const std::function<void()>& change={},bool arrival=false){
    auto it=hooks.find(at(name));
    if(it==hooks.end()||!it->second.second){check(false,"fixture called an uninstalled items hook");return{};}
    ffx::Event e;e.rva=ffx::ffx2Rva(name);e.epoch=epoch;e.arrival=arrival;e.args[0]=object;
    if(it->second.first)it->second.first(e);
    if(change)change();
    it->second.second(e);
    drain();auto text=spoken;spoken.clear();return text;
}
std::wstring items(const std::function<void()>& change={}){return runHook(Ffx2Only::ItemsInput,Window,change);}
std::wstring bar(uintptr_t object,const std::function<void()>& change={}){return runHook(Ffx2Only::BarInput,object,change);}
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
bool attachHook(const HookRequest& request,HookListener& added){
    if(!hookAddress(request.target,request.id,request.enter,request.leave)) return false;
    added={request.target,0};return true;
}
bool withdrawHook(HookListener listener){return hooks.erase(listener.target)!=0;}
bool outputAt(const std::wstring&,bool,const char*,unsigned){++nativeOutputs;return true;}
void formatLogCapture(LogCapture&,char*,size_t){}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){check(domain==Ffx2ItemsDomain,"items registers its own worker domain");receiver=fn;}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current){
    check(nativeOwner,"snapshot queued on native owner");check(domain==Ffx2ItemsDomain,"snapshot uses items domain");
    if(!queueAccepted)return false;
    queued.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));queuedHeader.generation=current;return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool){
    check(!nativeOwner,"items text assembled on preparation worker");spoken=std::move(text);return true;
}
}
}

namespace {
using namespace ffx;
void listChecks(){
    check(items()==L"Potion, 3. Restores 200 HP.","first live observation speaks the focused item, count and help");
    check(nativeOutputs==0,"hooks never speak directly");
    check(items().empty(),"unchanged row stays silent");
    poke(Window+0x48,std::int8_t{-1});
    check(items([]{poke(Window+0x48,std::int8_t{0});}).empty(),
        "restoring the opening cursor within the same visit stays silent");
    check(items([]{poke(Window+0x48,std::int8_t{1});})==L"Hi-Potion, 1, unavailable","second column speaks a greyed item without help");
    check(items([]{poke(Window+0x48,std::int8_t{0});poke(Window+0x4c,std::int16_t{1});})==L"Ether, 5","next row speaks an item without help");
    check(items([]{row(Ffx2Only::ItemRows,2,0x2003,1,4);})==L"Ether, 4","a count change on the same row speaks again");
    check(runHook(Ffx2Only::ItemsInput,Window,{},true)==L"Ether, 4","a new arrival speaks the same row again");
    poke(Window+0x4c,std::int16_t{0});
    setSetting(Setting::AutoDetail,0);speechq::repeatLine.clear();
    check(items([]{poke(Window+0x4c,std::int16_t{0});row(Ffx2Only::ItemRows,0,0x2001,1,2);})==L"Potion, 2" &&
        speechq::repeatLine==L"Potion, 2. Restores 200 HP.","Autodetail Off keeps the help for repeat");
    setSetting(Setting::AutoDetail,1);
    check(items([]{poke(Window+0x84,std::uint32_t{1});}).empty(),"command bar focus keeps the list silent");poke(Window+0x84,std::uint32_t{0});
    check(items([]{poke(Window+0x48,std::int8_t{-1});}).empty(),"negative focus stays silent");poke(Window+0x48,std::int8_t{0});
    check(items([]{poke(Window+0x28,std::uint32_t{5});}).empty(),"other phases stay silent");poke(Window+0x28,std::uint32_t{4});
    check(items()==L"Potion, 2. Restores 200 HP.","returning to input speaks again");
    check(items([]{row(Ffx2Only::ItemRows,0,0x3001,1,2);}).empty(),"a non-item id in the use list stays silent");
    row(Ffx2Only::ItemRows,0,0x2001,1,2);
    check(items([]{poke(Window+0x98,std::uint32_t{1});poke(Window+0x48,std::int8_t{1});}).empty(),"a row past the count stays silent");
    poke(Window+0x98,std::uint32_t{0x180});poke(Window+0x48,std::int8_t{0});
    check(runHook(Ffx2Only::ItemsInput,KeyWindow).empty(),"an unregistered window stays silent");
}
void modeChecks(){
    constexpr uintptr_t bindings=0x3000000,keyLabel=0x3001000;
    put(at(Ffx2Only::InputConfig),bindings);put(at(Ffx2Only::IconDevice),0u);
    put(bindings+0x1a4+10*4,31u);put(at(Ffx2Only::KeyNames)+31*4,keyLabel);
    region(keyLabel,{'D',0});
    region(AbilityTable,kernelTable(2,0x14,{{0x3001,"Libra|Press @ to view enemy data."}}));
    check(items([]{poke(Window+0x46,std::uint8_t{2});})==L"Ring, 2. Raises defense.","accessories speak their stock");
    check(items([]{row(Ffx2Only::AccessoryRows,0,0x9001,0,0);})==L"Ring, 0, unavailable","an empty accessory stock is unavailable");
    check(items([]{row(Ffx2Only::AccessoryRows,0,0x2001,0,2);}).empty(),"a wrong-family accessory row stays silent");
    row(Ffx2Only::AccessoryRows,0,0x9001,0,2);
    check(items([]{poke(Window+0x46,std::uint8_t{4});})==L"Libra, 2 MP. Press D to view enemy data.","field abilities speak their MP cost");
    check(items([]{row(Ffx2Only::FieldAbilityRows,0,0x3001,0,0);})==L"Libra. Press D to view enemy data.","a zero MP cost is not drawn or spoken");
    check(items([]{poke(Window+0x46,std::uint8_t{3});}).empty(),"an unknown mode stays silent");
    put(at(Ffx2Only::KeyItemWindow),static_cast<std::uint32_t>(KeyWindow));poke(KeyWindow+0x46,std::uint8_t{6});
    check(runHook(Ffx2Only::ItemsInput,KeyWindow)==L"Map. A worn map.","key items speak the name and help");
    check(runHook(Ffx2Only::ItemsInput,KeyWindow,[]{row(Ffx2Only::KeyItemRows,0,0x7001,0,0);}).empty(),"an unowned key item stays silent");
    poke(Window+0x46,std::uint8_t{2});poke(Window+0x98,std::uint32_t{0});
    check(items()==L"No accessories.","an empty accessory list says so");
    check(items().empty(),"the empty message is spoken once");
    poke(Window+0x98,std::uint32_t{128});put(at(Ffx2Only::AccessoryCount),std::uint32_t{0});
    row(Ffx2Only::AccessoryRows,0,0xffff,0xff,0xff); // unused slot
    check(runHook(Ffx2Only::ItemsInput,Window,{},true)==L"No accessories.","full capacity with no populated rows is empty");
    row(Ffx2Only::AccessoryRows,0,0x9001,0,2);put(at(Ffx2Only::AccessoryCount),std::uint32_t{1});poke(Window+0x98,std::uint32_t{0x180});poke(Window+0x46,std::uint8_t{0});
}
void barChecks(){
    check(bar(Bar)==L"Use. Use an item.","command bar speaks the label and help");
    check(bar(Bar).empty(),"unchanged command stays silent");
    check(bar(Bar,[]{poke(Bar+0x4c,std::int16_t{1});})==L"Sort","moving speaks a command without help");
    check(bar(Bar,[]{poke(Bar+0x48,std::int8_t{1});}).empty(),"an inactive parent bar stays silent");
    check(bar(SubBar,[]{poke(SubBar+0x4c,std::int16_t{1});})==L"Accessories","the sub-bar tracks its own focus");
    check(bar(Bar).empty(),"the inactive parent does not take focus back");
    check(bar(Bar,[]{poke(Bar+0x48,std::int8_t{0});})==L"Sort","the parent speaks again when the child closes");
    check(bar(Bar,[]{poke(Bar+0x41,std::uint8_t{1});}).empty(),"a hidden bar stays silent");poke(Bar+0x41,std::uint8_t{0});
    check(bar(Bar,[]{poke(Bar+0x30,std::uint16_t{9});}).empty(),"more than eight entries is refused");poke(Bar+0x30,std::uint16_t{3});
    check(bar(Bar,[]{poke(Bar+0x4c,std::int16_t{3});}).empty(),"a cursor past the count stays silent");
    check(bar(Bar,[]{poke(Bar+0x4c,std::int16_t{2});})==L"Key Items. View key items.","the last command speaks");
    check(bar(0x720000).empty(),"another bar object stays silent");
}
std::wstring target(const std::function<void()>& change={}){return runHook(Ffx2Only::ItemTargetInput,Target,change);}
void targetChecks(){
    check(target()==L"Yuna, HP 120/450, MP 10/30","the target window speaks the focused member with HP and MP");
    check(target().empty(),"an unchanged target stays silent");
    check(target([]{poke(Target+0x4c,std::int16_t{1});})==L"Paine, HP 0/500, MP 20/25, unavailable",
        "a member outside the item's mask is unavailable");
    check(target([]{poke(at(Ffx2Only::PlayerStatus)+2*0x80+0x1c,std::int32_t{250});})==L"Paine, HP 250/500, MP 20/25, unavailable",
        "a changed HP speaks the target again");
    check(target([]{put(at(Ffx2Only::ItemTargetAllToggle),std::uint16_t{1});})==L"All party members","the L/R toggle targets everyone");
    put(at(Ffx2Only::ItemTargetAllToggle),std::uint16_t{0});put(at(Ffx2Only::ItemTargetAll),std::uint8_t{1});put(at(Ffx2Only::ItemTargetMask),std::uint32_t{0});
    check(target([]{})==L"All party members, unavailable","an all-target item with no usable member is unavailable");
    put(at(Ffx2Only::ItemTargetAll),std::uint8_t{0});put(at(Ffx2Only::ItemTargetMask),std::uint32_t{1});
    check(target([]{poke(Target+0x28,std::uint32_t{6});}).empty(),"the target window is silent outside its input phase");
    check(target([]{poke(Target+0x28,std::uint32_t{5});poke(Target+0x4c,std::int16_t{0});})==L"Yuna, HP 120/450, MP 10/30",
        "returning to input speaks the focused member");
    check(target([]{poke(Target+0x4c,std::int16_t{2});}).empty(),"a cursor past the party stays silent");
    poke(Target+0x4c,std::int16_t{0});put(at(Ffx2Only::ItemTargetWindow),std::uint32_t{0});
    check(runHook(Ffx2Only::ItemTargetInput,Target,{},true).empty(),"a window that is not the live target window stays silent");
    put(at(Ffx2Only::ItemTargetWindow),static_cast<std::uint32_t>(Target));
}
void guardChecks(){
    auto savedCharset=memory[Charset];memory[Charset][100]=0xff;
    check(items([]{poke(Window+0x4c,std::int16_t{1});}).empty(),"malformed charset suppresses decoded speech");region(Charset,savedCharset);
    queueAccepted=false;check(items([]{poke(Window+0x4c,std::int16_t{0});}).empty(),"queue pressure drops the packet");queueAccepted=true;
    auto hook=hooks.at(at(Ffx2Only::ItemsInput));Event stale;stale.epoch=epoch;stale.arrival=true;stale.args[0]=Window;
    hook.second(stale);check(!queued.empty(),"stale-generation check starts with a queued packet");
    ++epoch;drain();check(spoken.empty(),"generation change drops the stale packet");
    put(at(Ffx2Only::StoryMode),std::uint32_t{1});
    check(runHook(Ffx2Only::ItemsInput,Window,{},true).empty() && runHook(Ffx2Only::BarInput,Bar,{},true).empty(),"other story modes stay silent");
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{1});
    check(runHook(Ffx2Only::ItemsInput,Window,{},true).empty(),"Last Mission stays silent");
}
void tests(){
    nativeProfile=NativeProfile::Reference;hooks.clear();
    check(!installFfx2Items()&&hooks.empty()&&!receiver,"FFX profile installs no items reader or worker");
    nativeProfile=NativeProfile::Ffx2;setup();setSetting(Setting::AutoDetail,1);
    check(installFfx2Items()&&hooks.size()==3&&receiver,"verified profile and every prologue install hooks and worker");
    listChecks();modeChecks();barChecks();targetChecks();guardChecks();
    Base=0x500000;setup();memory[at(Ffx2Only::BarInput)][3]=0;
    check(!installFfx2Items()&&hooks.empty()&&!receiver,"one mismatched prologue installs nothing");
    Base=0x600000;setup();check(installFfx2Items()&&hooks.size()==3,"relocated module prologues install against the relocated base");
    check(items()==L"Potion, 3. Restores 200 HP.","relocated tables speak");
}
}
int main(){tests();std::printf("FFX-2 items fixture: %d checks, %d failures.\n",checks,failures);return failures?1:0;}
