// FFX-2 Garment Grids reader: the production hooks and worker over synthetic
// native memory. Names, help lines, grids and glyphs are synthetic.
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
constexpr uintptr_t DressphereTable=0x500000,GridTable=0x540000,MenuTable=0x580000,AccessoryTable=0x5c0000,Charset=0x730000;
constexpr uintptr_t AbilityTable=0x5e0000,AbilityIds=0x5f0000;
constexpr uintptr_t NodeBytes=0x740000,Resources=0x750000,Block=0x760000,PartyRecords=0x770000,RenamedNames=0x780000;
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
// 74 one-byte glyphs then 118 two-byte glyphs: the 310-byte, 192-glyph shape.
const std::string Ascii=" .:,'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?-()/&";
std::vector<std::uint8_t> charset(){
    std::vector<std::uint8_t> bytes(Ascii.begin(),Ascii.end());
    for(unsigned i=0;i<118;++i){bytes.push_back(0xc3);bytes.push_back(0xa9);}
    return bytes;
}
std::vector<std::uint8_t> encode(const std::string& text){
    std::vector<std::uint8_t> out;
    // "#x" is the message value control 12 3x.
    for(std::size_t i=0;i<text.size();++i){
        if(text[i]=='#'&&i+1<text.size()){out.push_back(0x12);out.push_back(static_cast<std::uint8_t>(0x30+text[++i]-'0'));continue;}
        if(text[i]=='@') out.insert(out.end(),{0x0b,0x33});
        else if(text[i]=='$') out.insert(out.end(),{0x0b,0x35});
        else if(text[i]=='%') out.insert(out.end(),{0x0b,0x34});
        else if(text[i]=='^') out.insert(out.end(),{0x0b,0x36});
        else out.push_back(static_cast<std::uint8_t>(0x30+Ascii.find(text[i])));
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
// Panel prefix: +4 covered, +5 activated, +6 phase, cursor +8, kind/grid +0xe,
// type +0x18, count +0x1e, selection callback +0x3c.
void panel(uintptr_t address,std::uint16_t kind,std::uint16_t count,std::uint16_t type=0,uintptr_t callback=0){
    region(address,std::vector<std::uint8_t>(0x40,0));
    poke(address+5,std::uint8_t{1});poke(address+0xe,kind);poke(address+0x18,type);poke(address+0x1e,count);
    poke(address+0x3c,static_cast<std::uint32_t>(callback));
}
void cursor(uintptr_t address,std::int16_t row){poke(address+8,row);}
void setup(){
    memory.clear();hooks.clear();queued.clear();spoken.clear();receiver=nullptr;
    region(at(Ffx2Only::GridListSelect),{0x55,0x8b,0xec,0x8b,0x4d,0x08,0x56});
    region(at(Ffx2Only::DressphereMenuSelect),{0x55,0x8b,0xec,0x56,0x8b,0x75,0x08});
    region(at(Ffx2Only::PanelUpdate),{0x55,0x8b,0xec,0x83,0xec,0x08,0x53,0x8b,0x5d,0x08,0x56});
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    put(at(Ffx2Only::Charset),static_cast<std::uint32_t>(Charset));region(Charset,charset());
    constexpr uintptr_t bindings=0x3000000,keyLabel=0x3001000;
    put(at(Ffx2Only::InputConfig),bindings);put(at(Ffx2Only::IconDevice),0u);
    put(bindings+0x1a4+10*4,31u);put(at(Ffx2Only::KeyNames)+31*4,keyLabel);
    region(keyLabel,{'D',0});
    put(bindings+0x1a4+4*4,32u);put(at(Ffx2Only::KeyNames)+32*4,keyLabel+8);
    put(bindings+0x1a4+6*4,33u);put(at(Ffx2Only::KeyNames)+33*4,keyLabel+16);
    put(bindings+0x1a4+5*4,34u);put(at(Ffx2Only::KeyNames)+34*4,keyLabel+24);
    region(keyLabel+8,{'X',0});region(keyLabel+16,{'Y',0});region(keyLabel+24,{'Z',0});
    region(DressphereTable,kernelTable(0x22,0x14,{{0x5001,"Gunner|Press @ to fire."},{0x5002,"Gun Mage|Blue magic."},{0x5003,"Alchemist"}}));
    region(GridTable,kernelTable(0x3f,0x14,{{0,"First Steps|Starter grid."},{1,"Vanguard|Front line."}}));
    region(MenuTable,kernelTable(0x96,0x14,{{0x106d,"Nothing"},{0x1071,"Remove|Takes it off."},{0x1088,"Sort|Sorts the list."},{0x1089,"Remove All"},{0x108a,"Auto"},
        {0x106e,"Choose a dressphere for #1."},{0x106f,"Choose a Garment Grid for #1."},
        {0x108f,"The Garment Grid that #0 is using has been modified. Please choose a new dressphere."},
        {0x1090,"One or more currently equipped Garment Grids have been modified. Please choose new dresspheres for #0 and #1."},
        {0x108b,"#0 uses this grid. Change it?"},{0x108c,"#0 and #1 use this grid. Change it?"},
        {0x108e,"Dresspheres will be removed. Continue?"},{0x1092,"Yes"},{0x1093,"No"},
        {0x1095,"|$ Place. % Remove. ^ Done."},{0x1096,"|$ Switch. % Remove. ^ Done."}}));
    put(at(Ffx2Only::KernelDressphereText),static_cast<std::uint32_t>(DressphereTable));
    put(at(Ffx2Only::KernelGridText),static_cast<std::uint32_t>(GridTable));
    region(AccessoryTable,kernelTable(0x7f,0x14,{{0x9001,"Ribbon|Wards status."},{0x9002,"Power Ring"}}));
    put(at(Ffx2Only::KernelAccessoryText),static_cast<std::uint32_t>(AccessoryTable));
    region(at(Ffx2Only::MenuTextSpaces),std::vector<std::uint8_t>(5*12,0));
    poke(at(Ffx2Only::MenuTextSpaces)+12+8,static_cast<std::uint32_t>(MenuTable));
    // Identity remap: word per dressphere and class.
    region(at(Ffx2Only::DressphereTextRemap),std::vector<std::uint8_t>(0x22*3*2,0));
    for(std::uint16_t id=0;id<0x22;++id)for(unsigned cls=0;cls<3;++cls)
        poke(at(Ffx2Only::DressphereTextRemap)+(id*3+cls)*2,static_cast<std::uint16_t>(0x5000|id));
    put(at(Ffx2Only::MenuCharacter),std::uint32_t{0});
    region(at(Ffx2Only::PanelIds),std::vector<std::uint8_t>(0x68,0));
    poke(at(Ffx2Only::PanelIds),std::uint8_t{1});poke(at(Ffx2Only::PanelIds)+1,std::uint8_t{2});
    put(at(Ffx2Only::PanelIdCount),std::uint32_t{2});
    region(at(Ffx2Only::GarmentGridChooserIds),std::vector<std::uint8_t>(64,0));
    poke(at(Ffx2Only::GarmentGridChooserIds),std::uint8_t{1});
    // Grid 1: node 0 holds Gunner, node 1 is empty and locked.
    region(NodeBytes,std::vector<std::uint8_t>(64*32,0));poke(NodeBytes+32,std::uint8_t{1});
    put(at(Ffx2Only::GridNodes),static_cast<std::uint32_t>(NodeBytes));
    // GridResources is the per-grid array itself (0x1ecc70).
    region(at(Ffx2Only::GridResources),std::vector<std::uint8_t>(64*4,0));poke(at(Ffx2Only::GridResources)+4,static_cast<std::uint32_t>(Resources+0x200));
    region(Resources+0x200,std::vector<std::uint8_t>(0x40,0));
    poke(Resources+0x200+0x24,std::uint32_t{0x30});poke(Resources+0x200+0x30,static_cast<std::uint32_t>(Block));
    region(Block,std::vector<std::uint8_t>(4+32*32,0));poke(Block,std::uint32_t{32});poke(Block+4+32,std::int16_t{1});
    panel(at(Ffx2Only::GridListPanel),0,5,0,at(Ffx2Only::GridListSelect));
    panel(at(Ffx2Only::DressphereMenuPanel),1,2,0,at(Ffx2Only::DressphereMenuSelect));
    panel(at(Ffx2Only::GridNodePanel),1,32,2);
    panel(at(Ffx2Only::GarmentGridChooserPanel),0,2,0,at(Ffx2Only::GarmentGridChooserCallback));
    // Equip: grid 1, Gunner, Ribbon and an empty second accessory.
    put(at(Ffx2Only::EquipGrid),std::uint32_t{1});put(at(Ffx2Only::EquipDress),std::uint32_t{0x5001});
    region(at(Ffx2Only::EquipAccessories),std::vector<std::uint8_t>(8,0));poke(at(Ffx2Only::EquipAccessories),std::uint32_t{0x9001});
    region(at(Ffx2Only::EquipAccessoryIds),std::vector<std::uint8_t>(128,0xff));
    poke(at(Ffx2Only::EquipAccessoryIds),std::uint8_t{1});poke(at(Ffx2Only::EquipAccessoryIds)+1,std::uint8_t{2});
    put(at(Ffx2Only::CurrentGrid),std::uint32_t{1});
    // Party Yuna, Rikku, Paine with default names; no slot uses the grid.
    put(at(Ffx2Only::NameTableIndex),std::int32_t{0});
    region(at(Ffx2Only::CharacterNames),std::vector<std::uint8_t>(23*40,0));
    for(const auto& [index,name]:std::map<unsigned,std::string>{{0,"Yuna"},{1,"Rikku"},{2,"Paine"}}){
        const auto bytes=encode(name);std::memcpy(memory[at(Ffx2Only::CharacterNames)].data()+index*40,bytes.data(),bytes.size());
    }
    region(at(Ffx2Only::NameTables),std::vector<std::uint8_t>(8*4,0));
    region(RenamedNames,std::vector<std::uint8_t>(23*40,0));
    for(const auto& [index,name]:std::map<unsigned,std::string>{{0,"Lenne"},{2,"Paine"}}){
        const auto bytes=encode(name);std::memcpy(memory[RenamedNames].data()+index*40,bytes.data(),bytes.size());
    }
    region(PartyRecords,{0,1,2});
    put(at(Ffx2Only::PartySlotCount),std::int32_t{3});
    region(at(Ffx2Only::PartySlots),std::vector<std::uint8_t>(3*4,0));
    for(unsigned slot=0;slot<3;++slot)poke(at(Ffx2Only::PartySlots)+4*slot,static_cast<std::uint32_t>(PartyRecords+slot));
    region(at(Ffx2Only::GridUserFlags),std::vector<std::uint8_t>(3*4,0));
    region(at(Ffx2Only::GridModifiedFlags),std::vector<std::uint8_t>(3*4,0));
    for(const auto name:{Ffx2Only::GridModifiedPanel,Ffx2Only::ChooseDressPanel,Ffx2Only::ChooseGridPanel})panel(at(name),0,1);
    panel(at(Ffx2Only::EquipPanel),0,7,0,at(Ffx2Only::EquipSelect));
    panel(at(Ffx2Only::EquipGridPanel),0,2,0,at(Ffx2Only::EquipGridSelect));
    panel(at(Ffx2Only::EquipDressPanel),1,32,2,at(Ffx2Only::EquipDressSelect));
    panel(at(Ffx2Only::EquipAccessoryPanel),3,3,0,at(Ffx2Only::EquipAccessorySelect));
}
// The worker runs with no game memory mapped.
void drain(){
    decltype(memory) saved;memory.swap(saved);nativeOwner=false;
    if(receiver&&!queued.empty())receiver(queuedHeader,queued);
    memory.swap(saved);nativeOwner=true;queued.clear();
}
std::wstring runHook(Ffx2Only name,uintptr_t object,const std::function<void()>& change={},bool arrival=false){
    auto it=hooks.find(at(name));
    if(it==hooks.end()){check(false,"fixture called an uninstalled grid hook");return{};}
    ffx::Event e;e.rva=ffx::ffx2Rva(name);e.epoch=epoch;e.arrival=arrival;e.args[0]=object;
    if(it->second.first)it->second.first(e);
    if(change)change();
    if(it->second.second)it->second.second(e);
    drain();auto text=spoken;spoken.clear();return text;
}
std::wstring gridList(const std::function<void()>& change={}){return runHook(Ffx2Only::GridListSelect,at(Ffx2Only::GridListPanel),change);}
std::wstring menu(const std::function<void()>& change={}){return runHook(Ffx2Only::DressphereMenuSelect,at(Ffx2Only::DressphereMenuPanel),change);}
std::wstring update(Ffx2Only panelName,const std::function<void()>& change={}){return runHook(Ffx2Only::PanelUpdate,at(panelName),change);}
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
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){check(domain==Ffx2GridDomain,"grid registers its own worker domain");receiver=fn;}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current){
    check(nativeOwner,"snapshot queued on native owner");check(domain==Ffx2GridDomain,"snapshot uses grid domain");
    if(!queueAccepted)return false;
    queued.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));queuedHeader.generation=current;return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool){
    check(!nativeOwner,"grid text assembled on preparation worker");spoken=std::move(text);return true;
}
}
}

namespace {
using namespace ffx;
void listChecks(){
    const auto list=at(Ffx2Only::GridListPanel);
    check(gridList()==L"Gunner. Press D to fire.","the grid list speaks the focused dressphere and help");
    check(nativeOutputs==0,"hooks never speak directly");
    check(gridList([&]{cursor(list,1);})==L"Gun Mage. Blue magic.","moving the cursor speaks the next dressphere");
    check(gridList([&]{cursor(list,2);})==L"Sort","an action row speaks its label without the help line");
    check(gridList([&]{cursor(list,3);})==L"Remove All","a later action row speaks its label");
    check(gridList([&]{cursor(list,5);}).empty(),"a cursor past the count stays silent");
    check(gridList([&]{cursor(list,-1);}).empty(),"a negative cursor stays silent");
    cursor(list,0);
    poke(at(Ffx2Only::DressphereTextRemap)+(1*3+0)*2,std::uint16_t{0x5003});
    check(gridList()==L"Alchemist","the class remap selects the shown dressphere");
    poke(at(Ffx2Only::DressphereTextRemap)+(1*3+0)*2,std::uint16_t{0x5022});
    check(gridList().empty(),"a remapped id past 0x21 stays silent");
    poke(at(Ffx2Only::DressphereTextRemap)+(1*3+0)*2,std::uint16_t{0x5001});
    check(runHook(Ffx2Only::GridListSelect,at(Ffx2Only::DressphereMenuPanel)).empty(),"another panel stays silent");
    put(at(Ffx2Only::PanelIdCount),std::uint32_t{0x69});
    check(gridList().empty(),"an id count past the list stays silent");
    put(at(Ffx2Only::PanelIdCount),std::uint32_t{2});
    const auto dresspheres=at(Ffx2Only::DressphereMenuPanel);
    check(menu([&]{cursor(dresspheres,1);})==L"Gun Mage. Blue magic.","the Dresspheres menu speaks its row");
    check(menu([&]{cursor(dresspheres,2);}).empty(),"a kind 1 list has no action rows");
    cursor(dresspheres,0);
}
void nodeChecks(){
    const auto node=at(Ffx2Only::GridNodePanel);
    poke(node+0xe,std::uint16_t{1});poke(node+5,std::uint8_t{0});
    check(update(Ffx2Only::GridNodePanel,[&]{poke(node+5,std::uint8_t{1});})==L"Vanguard. Gunner","activation speaks the grid and node");
    check(update(Ffx2Only::GridNodePanel).empty(),"an unchanged node stays silent");
    // Native grid editor mode 4 and its confirmation callback select help by +0x1a.
    put(at(Ffx2Only::GridEditMode),std::uint8_t{4});
    poke(node+0x34,static_cast<std::uint32_t>(at(Ffx2Only::GridNodeEditConfirm)));
    const auto doneLabel=at(Ffx2Only::KeyNames)+34*4;
    const auto savedBinding=memory[doneLabel];
    put(doneLabel,std::uint32_t{0});
    check(update(Ffx2Only::GridNodePanel).empty(),"incomplete bindings withhold the control help");
    region(doneLabel,savedBinding);
    check(update(Ffx2Only::GridNodePanel)==L"X Place. Y Remove. Z Done.","editor entry names the bound button");
    check(update(Ffx2Only::GridNodePanel).empty(),"unchanged editor instructions stay silent");
    poke(node+0x1a,std::uint16_t{1});
    check(update(Ffx2Only::GridNodePanel)==L"X Switch. Y Remove. Z Done.","editor action change replaces the instructions");
    put(at(Ffx2Only::GridEditMode),std::uint8_t{0});
    check(update(Ffx2Only::GridNodePanel).empty(),"leaving the editor stays silent");
    put(at(Ffx2Only::GridEditMode),std::uint8_t{4});
    check(update(Ffx2Only::GridNodePanel)==L"X Switch. Y Remove. Z Done.","re-entering the editor repeats its instructions");
    put(at(Ffx2Only::GridEditMode),std::uint8_t{0});

    check(update(Ffx2Only::GridNodePanel,[&]{cursor(node,1);})==L"Empty. Cannot place a dressphere.","a locked empty node says so");
    check(update(Ffx2Only::GridNodePanel,[&]{poke(NodeBytes+33,std::uint8_t{2});})==L"Gun Mage. Cannot place a dressphere.","a placed dressphere speaks again");
    poke(NodeBytes+33,std::uint8_t{0});update(Ffx2Only::GridNodePanel);
    check(update(Ffx2Only::GridNodePanel,[&]{poke(node+0xe,std::uint16_t{0});})==L"First Steps. Empty","a grid change speaks the new grid");
    check(update(Ffx2Only::GridNodePanel,[&]{poke(node+0xe,std::uint16_t{1});cursor(node,0);poke(node+4,std::uint8_t{1});}).empty(),"a covered panel stays silent");
    check(update(Ffx2Only::GridNodePanel,[&]{poke(node+4,std::uint8_t{0});})==L"Vanguard. Gunner","uncovering speaks the grid and node");
    check(update(Ffx2Only::GridNodePanel,[&]{poke(node+0x18,std::uint16_t{3});}).empty(),"the Dresspheres child display is refused");
    poke(node+0x18,std::uint16_t{2});update(Ffx2Only::GridNodePanel);
    check(update(Ffx2Only::GridNodePanel,[&]{cursor(node,32);}).empty(),"a node past 32 stays silent");
    cursor(node,0);update(Ffx2Only::GridNodePanel);
    poke(Block,std::uint32_t{40});
    check(update(Ffx2Only::GridNodePanel,[&]{cursor(node,1);})==L"Empty","a malformed layout drops the lock warning");
    poke(Block,std::uint32_t{32});cursor(node,0);update(Ffx2Only::GridNodePanel);
}
void chooserChecks(){
    const auto chooser=at(Ffx2Only::GarmentGridChooserPanel);
    check(update(Ffx2Only::GarmentGridChooserPanel)==L"Vanguard. Front line.","the grid chooser speaks the grid and help");
    check(update(Ffx2Only::GarmentGridChooserPanel).empty(),"the chooser speaks once per row");
    check(update(Ffx2Only::GarmentGridChooserPanel,[&]{cursor(chooser,1);})==L"First Steps. Starter grid.","moving the chooser speaks the next grid");
    check(update(Ffx2Only::GarmentGridChooserPanel,[&]{poke(chooser+0x3c,std::uint32_t{0});}).empty(),"another callback stays silent");
    poke(chooser+0x3c,static_cast<std::uint32_t>(at(Ffx2Only::GarmentGridChooserCallback)));
    check(update(Ffx2Only::GarmentGridChooserPanel)==L"First Steps. Starter grid.","returning to the chooser speaks its row");
    check(update(Ffx2Only::GarmentGridChooserPanel,[&]{poke(chooser+5,std::uint8_t{0});}).empty(),"an inactive chooser stays silent");
    poke(chooser+5,std::uint8_t{1});
    const auto list=at(Ffx2Only::GridListPanel);
    poke(list+0x3c,static_cast<std::uint32_t>(at(Ffx2Only::AbilityDressphereChooserCallback)));poke(list+0x1e,std::uint16_t{2});
    put(at(Ffx2Only::LastMissionFlag),std::uint8_t{1});
    check(update(Ffx2Only::GridListPanel).empty(),"Last Mission rejects a story chooser even when its panel and callback match");
    put(at(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    check(update(Ffx2Only::GridListPanel)==L"Gunner. Press D to fire.","the Abilities dressphere chooser speaks dressphere and help");
    check(update(Ffx2Only::GridListPanel,[&]{cursor(list,1);put(at(Ffx2Only::MenuCharacter),std::uint32_t{4});})==L"Gun Mage",
        "other characters get no dressphere help");
    put(at(Ffx2Only::MenuCharacter),std::uint32_t{0});
    check(update(Ffx2Only::GridListPanel)==L"Gun Mage. Blue magic.","a character change speaks again");
    check(update(Ffx2Only::GridListPanel,[&]{put(at(Ffx2Only::MenuCharacter),std::uint32_t{0x17});}).empty(),"an unknown character stays silent");
    put(at(Ffx2Only::MenuCharacter),std::uint32_t{0});cursor(list,0);
    poke(list+0x3c,static_cast<std::uint32_t>(at(Ffx2Only::GridListSelect)));poke(list+0x1e,std::uint16_t{5});
    check(update(Ffx2Only::GridListPanel).empty(),"the grid list itself speaks only through its callback");
    check(update(Ffx2Only::DressphereMenuPanel).empty(),"other panels stay silent in the update");
}
void equipChecks(){
    const auto slots=at(Ffx2Only::EquipPanel);
    check(update(Ffx2Only::EquipPanel).empty(),"the Equip heading row stays silent");
    check(update(Ffx2Only::EquipPanel,[&]{cursor(slots,1);})==L"Garment Grid: Vanguard. Front line.","the grid slot names its slot and grid");
    check(update(Ffx2Only::EquipPanel).empty(),"an unchanged slot stays silent");
    check(update(Ffx2Only::EquipPanel,[&]{cursor(slots,3);})==L"Dressphere: Gunner. Press D to fire.","the dressphere slot names its dressphere");
    check(update(Ffx2Only::EquipPanel,[&]{cursor(slots,5);})==L"Accessory 1: Ribbon. Wards status.","the first accessory slot names its accessory");
    check(update(Ffx2Only::EquipPanel,[&]{cursor(slots,6);})==L"Accessory 2: Nothing","an empty accessory slot speaks the native text without help");
    check(update(Ffx2Only::EquipPanel,[&]{poke(at(Ffx2Only::EquipAccessories)+4,std::uint32_t{0x9002});})==L"Accessory 2: Power Ring",
        "equipping an accessory speaks the slot again");
    poke(at(Ffx2Only::EquipAccessories)+4,std::uint32_t{0x5001});
    check(update(Ffx2Only::EquipPanel,[&]{cursor(slots,5);cursor(slots,6);}).empty(),"a non-accessory id stays silent");
    poke(at(Ffx2Only::EquipAccessories)+4,std::uint32_t{0});
    check(update(Ffx2Only::EquipPanel,[&]{cursor(slots,5);put(at(Ffx2Only::MenuCharacter),std::uint32_t{4});})==L"Accessory 1: Ribbon",
        "other characters get no help");
    put(at(Ffx2Only::MenuCharacter),std::uint32_t{0});
    check(update(Ffx2Only::EquipPanel,[&]{cursor(slots,3);put(at(Ffx2Only::EquipDress),std::uint32_t{0x5022});}).empty(),"a dressphere past 0x21 stays silent");
    put(at(Ffx2Only::EquipDress),std::uint32_t{0x5001});
    check(update(Ffx2Only::EquipPanel,[&]{poke(slots+0x1e,std::int16_t{6});}).empty(),"a slot panel without seven rows stays silent");
    poke(slots+0x1e,std::int16_t{7});
    check(update(Ffx2Only::EquipPanel,[&]{poke(slots+0x3c,std::uint32_t{0});}).empty(),"another callback on the slot panel stays silent");
    poke(slots+0x3c,static_cast<std::uint32_t>(at(Ffx2Only::EquipSelect)));
    check(update(Ffx2Only::EquipGridPanel)==L"Vanguard. Front line.","the grid picker speaks the grid");
    check(update(Ffx2Only::EquipGridPanel,[&]{cursor(at(Ffx2Only::EquipGridPanel),1);})==L"First Steps. Starter grid.","the grid picker follows the cursor");
    const auto dress=at(Ffx2Only::EquipDressPanel);
    check(update(Ffx2Only::EquipDressPanel)==L"Gunner. Press D to fire.","the dressphere picker speaks the node dressphere");
    check(update(Ffx2Only::EquipDressPanel,[&]{cursor(dress,1);}).empty(),"a node with a nonzero layout type stays silent");
    check(update(Ffx2Only::EquipDressPanel,[&]{cursor(dress,2);})==L"Empty","an empty node says Empty");
    check(update(Ffx2Only::EquipDressPanel,[&]{cursor(dress,0);put(at(Ffx2Only::CurrentGrid),std::uint32_t{0});}).empty(),
        "a node of another grid stays silent");
    put(at(Ffx2Only::CurrentGrid),std::uint32_t{1});
    const auto accessory=at(Ffx2Only::EquipAccessoryPanel);
    check(update(Ffx2Only::EquipAccessoryPanel)==L"Ribbon. Wards status.","the accessory picker speaks the accessory");
    check(update(Ffx2Only::EquipAccessoryPanel,[&]{cursor(accessory,2);})==L"Remove. Takes it off.","the last row speaks Remove with help");
    check(update(Ffx2Only::EquipAccessoryPanel,[&]{cursor(accessory,0);put(at(Ffx2Only::MenuCharacter),std::uint32_t{4});})==L"Ribbon",
        "accessory help follows the character");
    check(update(Ffx2Only::EquipAccessoryPanel,[&]{cursor(accessory,2);})==L"Remove. Takes it off.","Remove keeps its help for any character");
    put(at(Ffx2Only::MenuCharacter),std::uint32_t{0});cursor(accessory,0);
    check(update(Ffx2Only::EquipAccessoryPanel,[&]{poke(accessory+0xe,std::int16_t{4});}).empty(),"a count mismatch stays silent");
    poke(accessory+0xe,std::int16_t{3});
    check(update(Ffx2Only::EquipAccessoryPanel,[&]{poke(at(Ffx2Only::EquipAccessoryIds),std::uint8_t{0xff});}).empty(),"an unused id stays silent");
    poke(at(Ffx2Only::EquipAccessoryIds),std::uint8_t{1});
    // The status panel beside the list: stats of the equipped dressphere and
    // the commands panel's abilities.
    region(at(Ffx2Only::PlayerStatus),std::vector<std::uint8_t>(0x80,0));
    poke(at(Ffx2Only::PlayerStatus)+0x36,std::uint16_t{0x5001});
    for(unsigned i=0;i<8;++i)poke(at(Ffx2Only::PlayerStatus)+0x2d+i,static_cast<std::uint8_t>(i+1));
    const auto menuPanel=at(Ffx2Only::DressphereMenuPanel),node=at(Ffx2Only::GridNodePanel);
    poke(menuPanel+6,std::uint8_t{1});poke(menuPanel+0x30,static_cast<std::uint32_t>(at(Ffx2Only::StatusDraw)));
    poke(node+6,std::uint8_t{1});poke(node+0x30,static_cast<std::uint32_t>(at(Ffx2Only::StatusCommandDraw)));
    region(AbilityTable,kernelTable(3,0x14,{{0x3001,"Cure|Restores HP."}}));
    put(at(Ffx2Only::KernelAbilityText),static_cast<std::uint32_t>(AbilityTable));
    region(AbilityIds,{0x01,0x30});
    region(at(Ffx2Only::StatusAbilityLists),std::vector<std::uint8_t>(16,0));
    poke(at(Ffx2Only::StatusAbilityLists),static_cast<std::uint32_t>(AbilityIds));poke(at(Ffx2Only::StatusAbilityLists)+8,std::uint32_t{1});
    const std::wstring status=L" Strength 1, Defense 2, Agility 5, Evasion 7, Magic 3, Magic Defense 4, Accuracy 6, Luck 8. Abilities. Cure";
    check(update(Ffx2Only::EquipPanel,[&]{cursor(slots,1);cursor(slots,3);})==L"Dressphere: Gunner. Press D to fire."+status,
        "Equip adds the status panel to the slot help");
    check(update(Ffx2Only::EquipGridPanel,[&]{cursor(at(Ffx2Only::EquipGridPanel),0);})==L"Vanguard. Front line."+status,
        "the Equip grid picker adds the status panel");
    check(update(Ffx2Only::EquipPanel,[&]{cursor(slots,1);poke(menuPanel+0x30,std::uint32_t{0});})==L"Garment Grid: Vanguard. Front line.",
        "a status panel drawn by another callback is left out");
    poke(menuPanel+6,std::uint8_t{0});poke(node+6,std::uint8_t{0});poke(node+0x30,std::uint32_t{0});
}
// The question panels share Equip's panel slots; the draw and confirmation
// callbacks tell them apart.
void ask(Ffx2Only panel,Ffx2Only draw,Ffx2Only confirm){
    const auto address=at(panel);
    poke(address+0x30,static_cast<std::uint32_t>(at(draw)));poke(address+0x34,static_cast<std::uint32_t>(at(confirm)));
    poke(address+0x3c,std::uint32_t{0});cursor(address,0);
}
void close(Ffx2Only panel){poke(at(panel)+5,std::uint8_t{0});update(panel);poke(at(panel)+5,std::uint8_t{1});}
// Notices have only OK: they speak their text once when they open.
void noticeChecks(){
    const auto flags=at(Ffx2Only::GridModifiedFlags);
    ask(Ffx2Only::GridModifiedPanel,Ffx2Only::GridModifiedDraw,Ffx2Only::GridModifiedConfirm);
    check(update(Ffx2Only::GridModifiedPanel).empty(),"a modified notice with no flagged slot stays silent");
    poke(flags+4,std::uint32_t{1});
    check(update(Ffx2Only::GridModifiedPanel)==L"The Garment Grid that Rikku is using has been modified. Please choose a new dressphere.",
        "the modified notice names the flagged slot");
    check(update(Ffx2Only::GridModifiedPanel,[&]{cursor(at(Ffx2Only::GridModifiedPanel),1);}).empty(),"a notice speaks only once");
    close(Ffx2Only::GridModifiedPanel);
    poke(flags,std::uint32_t{1});put(at(Ffx2Only::PartySlotCount),std::int32_t{1});
    check(update(Ffx2Only::GridModifiedPanel)==L"The Garment Grid that Yuna is using has been modified. Please choose a new dressphere.",
        "the modified notice skips a slot past the party, as its draw does");
    put(at(Ffx2Only::PartySlotCount),std::int32_t{3});close(Ffx2Only::GridModifiedPanel);
    check(update(Ffx2Only::GridModifiedPanel)==L"One or more currently equipped Garment Grids have been modified. Please choose new dresspheres for Yuna and Rikku.",
        "the modified notice names each flagged slot");
    poke(flags,std::uint32_t{0});poke(flags+4,std::uint32_t{0});
    ask(Ffx2Only::ChooseDressPanel,Ffx2Only::ChooseDressDraw,Ffx2Only::ChooseDressConfirm);
    put(at(Ffx2Only::MenuCharacter),std::uint32_t{2});
    check(update(Ffx2Only::ChooseDressPanel)==L"Choose a dressphere for Paine.","the dressphere title names the menu character");
    check(update(Ffx2Only::ChooseDressPanel).empty(),"an unchanged title stays silent");
    put(at(Ffx2Only::MenuCharacter),std::uint32_t{0});
    ask(Ffx2Only::ChooseGridPanel,Ffx2Only::ChooseGridDraw,Ffx2Only::ChooseGridConfirm);
    check(update(Ffx2Only::ChooseGridPanel)==L"Choose a Garment Grid for Yuna.","the Garment Grid title names the menu character");
    poke(at(Ffx2Only::ChooseGridPanel)+0x34,std::uint32_t{0});close(Ffx2Only::ChooseGridPanel);
    check(update(Ffx2Only::ChooseGridPanel).empty(),"other callbacks on a notice panel stay silent");
}
void questionChecks(){
    const auto question=at(Ffx2Only::GridQuestionPanel),flags=at(Ffx2Only::GridUserFlags);
    ask(Ffx2Only::GridQuestionPanel,Ffx2Only::GridQuestionDraw,Ffx2Only::GridQuestionConfirm);
    check(update(Ffx2Only::GridQuestionPanel).empty(),"a question with no flagged user stays silent");
    poke(flags,std::uint32_t{1});
    check(update(Ffx2Only::GridQuestionPanel)==L"Yuna uses this grid. Change it? Yes","the question speaks its prompt and first choice");
    check(update(Ffx2Only::GridQuestionPanel).empty(),"an unchanged question stays silent");
    check(update(Ffx2Only::GridQuestionPanel,[&]{cursor(question,1);})==L"No","moving the cursor speaks the choice");
    check(update(Ffx2Only::GridQuestionPanel,[&]{cursor(question,2);}).empty(),"a cursor past No stays silent");
    cursor(question,0);close(Ffx2Only::GridQuestionPanel);
    poke(flags+8,std::uint32_t{1});
    check(update(Ffx2Only::GridQuestionPanel)==L"Yuna and Paine use this grid. Change it? Yes","a reopened question names each flagged slot");
    close(Ffx2Only::GridQuestionPanel);
    put(at(Ffx2Only::NameTableIndex),std::int32_t{1});poke(at(Ffx2Only::NameTables),static_cast<std::uint32_t>(RenamedNames));
    check(update(Ffx2Only::GridQuestionPanel)==L"Lenne and Paine use this grid. Change it? Yes","a renamed table supplies the names");
    put(at(Ffx2Only::NameTableIndex),std::int32_t{0});close(Ffx2Only::GridQuestionPanel);
    poke(PartyRecords+2,std::uint8_t{0x40});
    check(update(Ffx2Only::GridQuestionPanel).empty(),"an unknown character stays silent");
    poke(PartyRecords+2,std::uint8_t{2});
    put(at(Ffx2Only::PartySlotCount),std::int32_t{2});
    check(update(Ffx2Only::GridQuestionPanel).empty(),"a flag past the party count stays silent");
    put(at(Ffx2Only::PartySlotCount),std::int32_t{3});
    poke(flags,std::uint32_t{0});poke(flags+8,std::uint32_t{0});
    poke(question+0x34,std::uint32_t{0});
    check(update(Ffx2Only::GridQuestionPanel).empty(),"other callbacks on the question panel stay silent");
    ask(Ffx2Only::GridLayoutQuestionPanel,Ffx2Only::GridLayoutQuestionDraw,Ffx2Only::GridLayoutQuestionConfirm);
    check(update(Ffx2Only::GridLayoutQuestionPanel)==L"Dresspheres will be removed. Continue? Yes","the layout question speaks its fixed prompt");
    check(update(Ffx2Only::GridLayoutQuestionPanel,[&]{cursor(at(Ffx2Only::GridLayoutQuestionPanel),1);})==L"No","the layout question follows the cursor");
    noticeChecks();
    // Restore Equip's callbacks on the shared panels.
    for(const auto& [name,select]:{std::pair{Ffx2Only::EquipDressPanel,Ffx2Only::EquipDressSelect},{Ffx2Only::EquipAccessoryPanel,Ffx2Only::EquipAccessorySelect}}){
        poke(at(name)+0x30,std::uint32_t{0});poke(at(name)+0x34,std::uint32_t{0});
        poke(at(name)+0x3c,static_cast<std::uint32_t>(at(select)));cursor(at(name),0);
    }
}
void guardChecks(){
    const auto list=at(Ffx2Only::GridListPanel);
    auto savedCharset=memory[Charset];memory[Charset][100]=0xff;
    check(gridList().empty(),"malformed charset suppresses decoded speech");region(Charset,savedCharset);
    queueAccepted=false;check(gridList().empty(),"queue pressure drops the packet");queueAccepted=true;
    auto hook=hooks.at(at(Ffx2Only::GridListSelect));Event stale;stale.epoch=epoch;stale.args[0]=list;
    hook.second(stale);check(!queued.empty(),"stale-generation check starts with a queued packet");
    ++epoch;drain();check(spoken.empty(),"generation change drops the stale packet");
    put(at(Ffx2Only::StoryMode),std::uint32_t{1});
    check(gridList().empty() && update(Ffx2Only::GarmentGridChooserPanel).empty(),"other story modes stay silent");
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{1});
    check(gridList().empty(),"Last Mission stays silent");
}
void tests(){
    nativeProfile=NativeProfile::Reference;hooks.clear();
    check(!installFfx2Grid()&&hooks.empty()&&!receiver,"FFX profile installs no grid reader or worker");
    nativeProfile=NativeProfile::Ffx2;setup();setSetting(Setting::AutoDetail,1);
    check(installFfx2Grid()&&hooks.size()==3&&receiver,"verified profile and all prologues install hooks and worker");
    listChecks();nodeChecks();chooserChecks();equipChecks();questionChecks();guardChecks();
    Base=0x500000;setup();memory[at(Ffx2Only::PanelUpdate)][3]=0;
    check(!installFfx2Grid()&&hooks.empty()&&!receiver,"one mismatched prologue installs nothing");
    Base=0x600000;setup();check(installFfx2Grid()&&hooks.size()==3,"relocated module prologues install against the relocated base");
    check(gridList()==L"Gunner. Press D to fire.","relocated tables speak");
}
}
int main(){tests();std::printf("FFX-2 grid fixture: %d checks, %d failures.\n",checks,failures);return failures?1:0;}
