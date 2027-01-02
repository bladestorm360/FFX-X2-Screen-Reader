// FFX-2 Abilities reader: the production hooks and worker over synthetic
// native memory. Names, help lines, AP values and glyphs are synthetic.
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
constexpr uintptr_t AbilityTable=0x500000,DressphereTable=0x540000,AutoTable=0x580000;
constexpr uintptr_t LearnWindow=0x700000,AbilityWindow=0x701000,Charset=0x730000,Message=0x740000;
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
// 16-byte row: shown +0, Master +2, learning +3, id +4, current AP +8, AP to master +12.
void row(uintptr_t address,std::uint8_t shown,std::uint32_t id,std::uint8_t master=0,std::uint8_t learning=0,
         std::uint32_t current=0,std::uint32_t maximum=0){
    poke(address,shown);poke(address+2,master);poke(address+3,learning);
    poke(address+4,id);poke(address+8,current);poke(address+12,maximum);
}
// Block b, slot i: one header row, then 16 rows.
uintptr_t learnRow(unsigned block,unsigned slot){return at(Ffx2Only::DressphereRows)+16*(17*block+slot);}
uintptr_t abilityRow(unsigned slot){return at(Ffx2Only::AbilityRows)+16*slot;}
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
// "Learn <value slot>?" with the given 12 3x parameter.
std::vector<std::uint8_t> message(std::uint8_t slot){
    auto bytes=encode("Learn ");bytes.pop_back();
    bytes.push_back(0x12);bytes.push_back(slot);
    const auto tail=encode("?");bytes.insert(bytes.end(),tail.begin(),tail.end());
    return bytes;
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
void setup(){
    memory.clear();hooks.clear();queued.clear();spoken.clear();receiver=nullptr;
    region(at(Ffx2Only::DressphereListInput),{0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0xe8});
    region(at(Ffx2Only::AbilityListInput),{0x55,0x8b,0xec,0x53,0x56,0xe8});
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    put(at(Ffx2Only::Charset),static_cast<std::uint32_t>(Charset));region(Charset,charset());
    region(AbilityTable,kernelTable(3,0x14,{{0x3001,"Cure|Restores HP."},{0x3002,"Fire|Press @ to hit the target."}}));
    region(DressphereTable,kernelTable(0x22,0x14,{{0x5001,"Gunner|Fires guns."},{0x5022,"Extra"}}));
    region(AutoTable,kernelTable(2,0x14,{{0x8001,"First Strike|Acts first."}}));
    put(at(Ffx2Only::KernelAbilityText),static_cast<std::uint32_t>(AbilityTable));
    put(at(Ffx2Only::KernelDressphereText),static_cast<std::uint32_t>(DressphereTable));
    put(at(Ffx2Only::KernelAutoAbilityText),static_cast<std::uint32_t>(AutoTable));
    region(at(Ffx2Only::DressphereRows),std::vector<std::uint8_t>(4*0x110-0x10,0));
    region(at(Ffx2Only::AbilityRows),std::vector<std::uint8_t>(64*16,0));
    region(at(Ffx2Only::CharacterBlocks),std::vector<std::uint8_t>(64,0));
    put(at(Ffx2Only::AbilityCharacter),std::int8_t{0});poke(at(Ffx2Only::CharacterBlocks),std::uint8_t{1});
    row(learnRow(1,0),1,0x3001,0,1,10,40);row(learnRow(1,1),1,0x8001,1,0,60,60);
    row(learnRow(1,2),0,0x3002,0,0,5,30);row(learnRow(1,3),1,0x5001);
    row(learnRow(0,0),1,0x3002,0,0,0,20);
    row(abilityRow(0),1,0x3002);row(abilityRow(1),0,0x3001);
    for(auto window:{LearnWindow,AbilityWindow}){
        region(window,std::vector<std::uint8_t>(0x9c,0));
        poke(window+0x28,std::uint32_t{5});poke(window+0x45,std::uint8_t{2});poke(window+0x60,std::uint32_t{1});poke(window+0x98,std::uint32_t{16});
    }
    poke(LearnWindow+0x80,std::uint32_t{1});poke(LearnWindow+0x24,static_cast<std::uint32_t>(Message));region(Message,message(0x31));
    put(at(Ffx2Only::DressphereListWindow),static_cast<std::uint32_t>(LearnWindow));
    put(at(Ffx2Only::AbilityListWindow),static_cast<std::uint32_t>(AbilityWindow));
}
// The worker runs with no game memory mapped.
void drain(){
    decltype(memory) saved;memory.swap(saved);nativeOwner=false;
    if(receiver&&!queued.empty())receiver(queuedHeader,queued);
    memory.swap(saved);nativeOwner=true;queued.clear();
}
std::wstring runHook(Ffx2Only name,uintptr_t object,const std::function<void()>& change={},bool arrival=false){
    auto it=hooks.find(at(name));
    if(it==hooks.end()||!it->second.second){check(false,"fixture called an uninstalled abilities hook");return{};}
    ffx::Event e;e.rva=ffx::ffx2Rva(name);e.epoch=epoch;e.arrival=arrival;e.args[0]=object;
    if(it->second.first)it->second.first(e);
    if(change)change();
    it->second.second(e);
    drain();auto text=spoken;spoken.clear();return text;
}
std::wstring learn(const std::function<void()>& change={}){return runHook(Ffx2Only::DressphereListInput,LearnWindow,change);}
std::wstring ability(const std::function<void()>& change={}){return runHook(Ffx2Only::AbilityListInput,AbilityWindow,change);}
// Two columns: slot = column base (+0x5c, +0x60) + 2 * row.
void focus(uintptr_t window,std::int16_t slot){poke(window+0x48,static_cast<std::int8_t>(slot%2));poke(window+0x4c,static_cast<std::int16_t>(slot/2));}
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
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){check(domain==Ffx2AbilitiesDomain,"abilities registers its own worker domain");receiver=fn;}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current){
    check(nativeOwner,"snapshot queued on native owner");check(domain==Ffx2AbilitiesDomain,"snapshot uses abilities domain");
    if(!queueAccepted)return false;
    queued.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));queuedHeader.generation=current;return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool){
    check(!nativeOwner,"abilities text assembled on preparation worker");spoken=std::move(text);return true;
}
}
}

namespace {
using namespace ffx;
void learnChecks(){
    constexpr uintptr_t bindings=0x3000000,keyLabel=0x3001000;
    put(at(Ffx2Only::InputConfig),bindings);put(at(Ffx2Only::IconDevice),0u);
    put(bindings+0x1a4+10*4,31u);put(at(Ffx2Only::KeyNames)+31*4,keyLabel);
    region(keyLabel,{'D',0});
    check(learn()==L"Cure. Learning. 10/40 AP. Restores HP.","the learning target speaks its mark, AP and help");
    check(nativeOutputs==0,"hooks never speak directly");
    check(learn().empty(),"unchanged row stays silent");
    poke(LearnWindow+0x48,std::int8_t{-1});
    check(learn([]{focus(LearnWindow,0);}).empty(),"re-published opening slot stays silent");
    check(learn([]{poke(learnRow(1,0)+8,std::uint32_t{11});})==L"Cure. Learning. 11/40 AP. Restores HP.","an AP change on the same row speaks again");
    check(learn([]{focus(LearnWindow,1);})==L"First Strike. Master. Acts first.","a mastered auto-ability says Master");
    check(learn([]{focus(LearnWindow,2);})==L"Empty slot","a hidden slot says empty");
    check(learn().empty(),"the empty slot is spoken once");
    check(learn([]{focus(LearnWindow,3);})==L"Gunner. Fires guns.","a dressphere row has no AP");
    check(learn([]{row(learnRow(1,3),1,0x5022);}).empty(),"a dressphere id past 0x21 stays silent");
    check(learn([]{row(learnRow(1,3),2,0x5001);}).empty(),"a row not shown as 1 stays silent");
    row(learnRow(1,3),1,0x5001);
    check(learn([]{focus(LearnWindow,0);poke(learnRow(1,0)+3,std::uint8_t{0});})==L"Cure. 11/40 AP. Restores HP.","clearing the learning mark speaks again");
    check(learn([]{poke(learnRow(1,0)+3,std::uint8_t{1});poke(learnRow(1,0)+2,std::uint8_t{1});})==L"Cure. Master. Restores HP.","Master hides the learning mark");
    row(learnRow(1,0),1,0x3001,0,1,11,40);
    check(learn([]{poke(at(Ffx2Only::CharacterBlocks),std::uint8_t{0});})==L"Fire. 0/20 AP. Press D to hit the target.","the character's block selects the rows");
    check(learn([]{poke(at(Ffx2Only::CharacterBlocks),std::uint8_t{0xff});}).empty(),"an unused block stays silent");
    check(learn([]{poke(at(Ffx2Only::CharacterBlocks),std::uint8_t{1});put(at(Ffx2Only::AbilityCharacter),std::int8_t{-1});}).empty(),"no character stays silent");
    put(at(Ffx2Only::AbilityCharacter),std::int8_t{0});
    check(learn([]{poke(LearnWindow+0x4c,std::int16_t{16});poke(LearnWindow+0x98,std::uint32_t{20});}).empty(),"a row past 16 stays silent");
    poke(LearnWindow+0x98,std::uint32_t{16});focus(LearnWindow,0);
    setSetting(Setting::AutoDetail,0);speechq::repeatLine.clear();
    check(runHook(Ffx2Only::DressphereListInput,LearnWindow,{},true)==L"Cure. Learning. 11/40 AP" &&
        speechq::repeatLine==L"Cure. Learning. 11/40 AP. Restores HP.","Autodetail Off keeps the help for repeat");
    setSetting(Setting::AutoDetail,1);
}
void messageChecks(){
    check(learn([]{poke(LearnWindow+0x28,std::uint32_t{10});})==L"Learn Cure?","the learning message binds the ability name");
    check(learn().empty(),"the message is spoken once");
    check(learn([]{poke(LearnWindow+0x28,std::uint32_t{5});})==L"Cure. Learning. 11/40 AP. Restores HP.","closing the message speaks the row again");
    check(learn([]{poke(LearnWindow+0x28,std::uint32_t{10});poke(LearnWindow+0x80,std::uint32_t{0});}).empty(),"the refusal path stays silent");
    poke(LearnWindow+0x80,std::uint32_t{1});poke(LearnWindow+0x28,std::uint32_t{5});learn();
    region(Message,message(0x30));
    check(learn([]{poke(LearnWindow+0x28,std::uint32_t{10});}).empty(),"a message without value slot 1 stays silent");
    region(Message,message(0x31));poke(LearnWindow+0x28,std::uint32_t{5});learn();
    focus(LearnWindow,1);learn();
    check(learn([]{poke(LearnWindow+0x28,std::uint32_t{10});}).empty(),"a mastered row has no learning message");
    poke(LearnWindow+0x28,std::uint32_t{5});focus(LearnWindow,0);learn();
    check(learn([]{poke(LearnWindow+0x28,std::uint32_t{6});}).empty(),"other phases stay silent");
    poke(LearnWindow+0x28,std::uint32_t{5});
}
void abilityChecks(){
    check(ability()==L"Fire. Press D to hit the target.","the ability pane speaks name and help without AP");
    check(ability().empty(),"unchanged ability stays silent");
    check(ability([]{focus(AbilityWindow,1);}).empty(),"a hidden ability stays silent");
    check(learn()==L"Cure. Learning. 11/40 AP. Restores HP.","moving to the learn pane speaks its row");
    check(ability([]{focus(AbilityWindow,0);})==L"Fire. Press D to hit the target.","moving back speaks the ability again");
    poke(AbilityWindow+0x48,std::int8_t{-1});
    check(ability([]{focus(AbilityWindow,0);}).empty(),"re-published ability cursor stays silent");
    check(ability([]{poke(AbilityWindow+0x28,std::uint32_t{6});}).empty(),"closing the ability pane stays silent");
    constexpr uintptr_t bindings=0x3000000,padLabel=0x3002000;
    put(at(Ffx2Only::IconDevice),1u);put(bindings+0x1a4+24*4,16u);
    put(at(Ffx2Only::PadNames)+16*4,padLabel);region(padLabel,{'R','B',0});
    check(ability([]{poke(AbilityWindow+0x28,std::uint32_t{5});})==L"Fire. Press RB to hit the target.",
        "reopening the same row names the active controller binding");
    check(ability([]{focus(AbilityWindow,64);poke(AbilityWindow+0x98,std::uint32_t{80});}).empty(),"a row past the guard stays silent");
    poke(AbilityWindow+0x98,std::uint32_t{16});focus(AbilityWindow,0);
    check(runHook(Ffx2Only::AbilityListInput,LearnWindow).empty(),"an unregistered window stays silent");
}
void guardChecks(){
    auto savedCharset=memory[Charset];memory[Charset][100]=0xff;
    check(learn([]{focus(LearnWindow,3);}).empty(),"malformed charset suppresses decoded speech");region(Charset,savedCharset);
    queueAccepted=false;check(learn([]{focus(LearnWindow,0);}).empty(),"queue pressure drops the packet");queueAccepted=true;
    auto hook=hooks.at(at(Ffx2Only::DressphereListInput));Event stale;stale.epoch=epoch;stale.arrival=true;stale.args[0]=LearnWindow;
    hook.second(stale);check(!queued.empty(),"stale-generation check starts with a queued packet");
    ++epoch;drain();check(spoken.empty(),"generation change drops the stale packet");
    put(at(Ffx2Only::StoryMode),std::uint32_t{1});
    check(runHook(Ffx2Only::DressphereListInput,LearnWindow,{},true).empty() && runHook(Ffx2Only::AbilityListInput,AbilityWindow,{},true).empty(),"other story modes stay silent");
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{1});
    check(runHook(Ffx2Only::DressphereListInput,LearnWindow,{},true).empty(),"Last Mission stays silent");
}
void tests(){
    nativeProfile=NativeProfile::Reference;hooks.clear();
    check(!installFfx2Abilities()&&hooks.empty()&&!receiver,"FFX profile installs no abilities reader or worker");
    nativeProfile=NativeProfile::Ffx2;setup();setSetting(Setting::AutoDetail,1);
    check(installFfx2Abilities()&&hooks.size()==2&&receiver,"verified profile and both prologues install hooks and worker");
    learnChecks();messageChecks();abilityChecks();guardChecks();
    Base=0x500000;setup();memory[at(Ffx2Only::AbilityListInput)][3]=0;
    check(!installFfx2Abilities()&&hooks.empty()&&!receiver,"one mismatched prologue installs nothing");
    Base=0x600000;setup();check(installFfx2Abilities()&&hooks.size()==2,"relocated module prologues install against the relocated base");
    check(learn()==L"Cure. Learning. 10/40 AP. Restores HP.","relocated tables speak");
}
}
int main(){tests();std::printf("FFX-2 abilities fixture: %d checks, %d failures.\n",checks,failures);return failures?1:0;}
