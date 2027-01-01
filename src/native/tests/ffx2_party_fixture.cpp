// FFX-2 character selector and Creature ability list: the production hooks
// and worker over synthetic native memory. Names, stats and glyphs are synthetic.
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
constexpr uintptr_t AbilityTable=0x500000,MonsterTable=0x520000,AutoTable=0x540000,DressphereTable=0x560000;
constexpr uintptr_t MenuTable=0x580000,GrowthTable=0x5a0000;
constexpr uintptr_t SelectWindow=0x700000,CreaturePanel=0x701000,Roster=0x720000,Charset=0x730000;
constexpr unsigned Yuna=0,Rikku=1,Flan=15;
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
    for(char c:text)out.push_back(static_cast<std::uint8_t>(0x30+Ascii.find(c)));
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
uintptr_t player(unsigned id){return at(Ffx2Only::PlayerStatus)+0x80*id;}
void name(unsigned id,const std::string& text){
    const auto bytes=encode(text);
    for(unsigned i=0;i<bytes.size();++i)poke(at(Ffx2Only::CharacterNames)+40*id+i,bytes[i]);
}
// Selector roster or party slot i holds a record whose first byte is the character.
void slot(Ffx2Only rows,unsigned index,unsigned id){
    const auto record=Roster+(rows==Ffx2Only::PartySlots?0x100:0)+16*index;
    poke(record,static_cast<std::uint8_t>(id));poke(at(rows)+4*index,static_cast<std::uint32_t>(record));
}
// Selector mode: 0 Party Members (phase 5, two columns), 1..3 one column in phase 6.
void mode(unsigned value){
    poke(SelectWindow+0x84,std::uint32_t{value});poke(SelectWindow+0x28,std::uint32_t{value?6u:5u});
    poke(SelectWindow+0x45,static_cast<std::uint8_t>(value?1:2));poke(SelectWindow+0x48,std::uint8_t{0});
}
void rosterFocus(unsigned index){poke(SelectWindow+0x48,std::uint8_t{0});poke(SelectWindow+0x60,std::uint32_t{index});}
void partyFocus(unsigned index){poke(SelectWindow+0x48,std::uint8_t{1});poke(SelectWindow+0x70,std::uint32_t{index});}
void setup(){
    memory.clear();hooks.clear();queued.clear();spoken.clear();receiver=nullptr;
    region(at(Ffx2Only::CharacterSelectInput),{0x55,0x8b,0xec,0x51,0xe8,0xa7,0x61,0xd9,0xff});
    region(at(Ffx2Only::CreatureStatusInput),{0x55,0x8b,0xec,0xe8,0xe8,0xf2,0xda,0xff});
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    put(at(Ffx2Only::Charset),static_cast<std::uint32_t>(Charset));region(Charset,charset());
    region(AbilityTable,kernelTable(3,0x14,{{0x3001,"Cure|Restores HP."}}));
    region(MonsterTable,kernelTable(3,0x14,{{0x4001,"Bite|Bites a foe."}}));
    region(AutoTable,kernelTable(3,0x14,{{0x8001,"First Strike|Acts first."}}));
    region(DressphereTable,kernelTable(0x22,0x14,{{0x5001,"Gunner|Fires guns."}}));
    region(MenuTable,kernelTable(0x40,0x14,{{0x1035,"Change|Changes the party."}}));
    region(GrowthTable,kernelTable(2,8,{}));
    poke(GrowthTable+0x20+5,std::uint8_t{10});poke(GrowthTable+0x20+6,std::uint8_t{5});
    put(at(Ffx2Only::KernelAbilityText),static_cast<std::uint32_t>(AbilityTable));
    put(at(Ffx2Only::KernelMonsterCommandText),static_cast<std::uint32_t>(MonsterTable));
    put(at(Ffx2Only::KernelAutoAbilityText),static_cast<std::uint32_t>(AutoTable));
    put(at(Ffx2Only::KernelDressphereText),static_cast<std::uint32_t>(DressphereTable));
    put(at(Ffx2Only::PlayerGrowth),static_cast<std::uint32_t>(GrowthTable));
    region(at(Ffx2Only::MenuTextSpaces),std::vector<std::uint8_t>(5*12,0));
    poke(at(Ffx2Only::MenuTextSpaces)+12+8,static_cast<std::uint32_t>(MenuTable));
    put(at(Ffx2Only::NameTableIndex),std::int32_t{0});
    region(at(Ffx2Only::CharacterNames),std::vector<std::uint8_t>(23*40,0));
    name(Yuna,"Yuna");name(Rikku,"Rikku");name(Flan,"Flan");
    // Yuna wears Gunner (remap class 0 slot 1) with EXP 100: level 5.
    region(at(Ffx2Only::PlayerStatus),std::vector<std::uint8_t>(23*0x80,0));
    region(at(Ffx2Only::DressphereTextRemap),std::vector<std::uint8_t>(0x22*3*2,0));
    poke(at(Ffx2Only::DressphereTextRemap)+2*3,std::uint16_t{1});
    poke(player(Yuna)+0x36,std::uint16_t{0x5001});poke(player(Yuna)+0x14,std::int32_t{100});
    for(auto [offset,value]:{std::pair{0x1c,300},{0x20,20},{0x24,450},{0x28,30}})poke(player(Yuna)+offset,std::int32_t{value});
    poke(player(Flan)+0x1c,std::int32_t{50});poke(player(Flan)+0x24,std::int32_t{50});
    for(unsigned i=0;i<8;++i)poke(player(Flan)+0x2d+i,static_cast<std::uint8_t>(10*(i+1)));
    // Roster Yuna, Rikku, Flan then the action row; party Yuna, Rikku.
    region(Roster,std::vector<std::uint8_t>(0x200,0));
    region(at(Ffx2Only::CharacterRoster),std::vector<std::uint8_t>(14*4,0));
    region(at(Ffx2Only::PartySlots),std::vector<std::uint8_t>(14*4,0));
    slot(Ffx2Only::CharacterRoster,0,Yuna);slot(Ffx2Only::CharacterRoster,1,Rikku);slot(Ffx2Only::CharacterRoster,2,Flan);
    slot(Ffx2Only::PartySlots,0,Yuna);slot(Ffx2Only::PartySlots,1,Rikku);
    put(at(Ffx2Only::CharacterRosterCount),std::uint32_t{3});put(at(Ffx2Only::PartySlotCount),std::uint32_t{2});
    put(at(Ffx2Only::PartyCursorCount),std::uint32_t{2});
    region(SelectWindow,std::vector<std::uint8_t>(0x9c,0));
    poke(SelectWindow+0x90,std::uint32_t{1});poke(SelectWindow+0x68,std::uint32_t{1});mode(0);
    put(at(Ffx2Only::CharacterSelectWindow),static_cast<std::uint32_t>(SelectWindow));
    // Flan's Creature panel: one command (Bite), one auto-ability (First Strike), Bite learned.
    region(CreaturePanel,std::vector<std::uint8_t>(0x9c,0));
    poke(CreaturePanel+0x10,static_cast<std::uint32_t>(at(Ffx2Only::CreatureStatusDraw)));
    poke(CreaturePanel+0x28,std::uint32_t{2});poke(CreaturePanel+0x5c,std::uint32_t{15});
    poke(CreaturePanel+0x60,std::uint32_t{15});poke(CreaturePanel+0x68,std::uint32_t{15});
    poke(CreaturePanel+0x42,std::uint8_t{1});poke(CreaturePanel+0x94,std::uint32_t{1});
    put(at(Ffx2Only::CreatureStatusWindow),static_cast<std::uint32_t>(CreaturePanel));
    put(at(Ffx2Only::CreatureSelection),std::uint32_t{Flan});
    region(at(Ffx2Only::CreatureCommands),std::vector<std::uint8_t>(16,0xff));
    region(at(Ffx2Only::CreatureAutoAbilities),std::vector<std::uint8_t>(16,0xff));
    poke(at(Ffx2Only::CreatureCommands),std::uint16_t{0x4001});poke(at(Ffx2Only::CreatureAutoAbilities),std::uint16_t{0x8001});
    put(at(Ffx2Only::CreatureCommandCount),std::uint32_t{1});put(at(Ffx2Only::CreatureAutoCount),std::uint32_t{1});
    // Only Flan's learned record is mapped: the 0xe38-byte records span other tables.
    region(at(Ffx2Only::CreatureLearned)+Flan*0xe38,std::vector<std::uint8_t>(16,0xff));
    poke(at(Ffx2Only::CreatureLearned)+Flan*0xe38,std::uint16_t{0x4001});
}
// The worker runs with no game memory mapped.
void drain(){
    decltype(memory) saved;memory.swap(saved);nativeOwner=false;
    if(receiver&&!queued.empty())receiver(queuedHeader,queued);
    memory.swap(saved);nativeOwner=true;queued.clear();
}
std::wstring runHook(Ffx2Only name,uintptr_t object,const std::function<void()>& change={},bool arrival=false){
    auto it=hooks.find(at(name));
    if(it==hooks.end()||!it->second.first){check(false,"fixture called an uninstalled party hook");return{};}
    ffx::Event e;e.rva=ffx::ffx2Rva(name);e.epoch=epoch;e.arrival=arrival;e.args[0]=object;
    it->second.first(e);if(change)change();if(it->second.second)it->second.second(e);
    drain();auto text=spoken;spoken.clear();return text;
}
std::wstring select(const std::function<void()>& change={}){return runHook(Ffx2Only::CharacterSelectInput,SelectWindow,change);}
std::wstring creature(const std::function<void()>& change={}){return runHook(Ffx2Only::CreatureStatusInput,CreaturePanel,change);}
const std::wstring YunaLine=L"Yuna. Gunner, level 5, HP 300/450, MP 20/30";
const std::wstring FlanStatus=L"Strength 10, Defense 20, Agility 50, Evasion 70, Magic 30, Magic Defense 40, Accuracy 60, Luck 80. Abilities. Bite, First Strike";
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
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){check(domain==Ffx2PartyDomain,"party registers its own worker domain");receiver=fn;}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current){
    check(nativeOwner,"snapshot queued on native owner");check(domain==Ffx2PartyDomain,"snapshot uses party domain");
    if(!queueAccepted)return false;
    queued.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));queuedHeader.generation=current;return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool){
    check(!nativeOwner,"party text assembled on preparation worker");spoken=std::move(text);return true;
}
}
}

namespace {
using namespace ffx;
void selectorChecks(){
    check(select()==YunaLine,"the selector speaks the character with dressphere, level, HP and MP");
    check(nativeOutputs==0,"hooks never speak directly");
    check(select().empty(),"unchanged character stays silent");
    check(select([]{rosterFocus(1);})==L"Rikku","a character without a dressphere has no vitals");
    check(select([]{rosterFocus(3);})==L"Change","the roster action speaks its label only");
    check(select([]{partyFocus(0);})==L"Yuna","the party column hides detail while the roster rests on the action");
    check(select([]{rosterFocus(0);partyFocus(1);})==L"Rikku","the party column speaks its slot");
    check(select([]{partyFocus(2);}).empty(),"a party slot past the cursor range stays silent");
    check(select([]{rosterFocus(0);})==YunaLine,"returning to the roster speaks again");
    check(select([]{rosterFocus(4);}).empty(),"a row past the action stays silent");
    rosterFocus(0);select();
    check(select([]{mode(2);rosterFocus(2);})==L"Flan, unavailable. HP 50/50","Abilities refuses a creature and keeps its HP");
    check(select([]{rosterFocus(0);})==YunaLine,"Abilities accepts a heroine");
    check(select([]{poke(SelectWindow+0x28,std::uint32_t{5});}).empty(),"the wrong phase stays silent");
    check(select([]{mode(3);rosterFocus(2);})==L"Flan. "+FlanStatus,"Creature speaks the creature's stats and abilities");
    check(select([]{rosterFocus(0);})==L"Yuna, unavailable","Creature refuses a heroine without creature status");
    check(select([]{rosterFocus(2);put(at(Ffx2Only::CreatureSelection),std::uint32_t{Rikku});}).empty(),"a stale creature selection stays silent");
    check(select([]{put(at(Ffx2Only::CreatureSelection),std::uint32_t{Flan});})==L"Flan. "+FlanStatus,"the published selection speaks on the next input");
    check(select([]{poke(SelectWindow+0x90,std::uint32_t{0});}).empty(),"an inactive selector stays silent");
    poke(SelectWindow+0x90,std::uint32_t{1});
    check(runHook(Ffx2Only::CharacterSelectInput,CreaturePanel).empty(),"an unregistered window stays silent");
    mode(0);rosterFocus(0);
    setSetting(Setting::AutoDetail,0);speechq::repeatLine.clear();
    check(runHook(Ffx2Only::CharacterSelectInput,SelectWindow,{},true)==L"Yuna" && speechq::repeatLine==YunaLine,
        "Autodetail Off keeps the vitals for repeat");
    setSetting(Setting::AutoDetail,1);
}
void creatureChecks(){
    poke(CreaturePanel+0x28,std::uint32_t{4});
    check(creature()==L"Ability 1: Bite. Bites a foe.","a learned creature command speaks slot, name and help");
    check(creature().empty(),"unchanged ability stays silent");
    check(creature([]{poke(CreaturePanel+0x4c,std::uint16_t{1});})==L"Ability 2: Empty","an unused command slot says empty");
    check(creature([]{poke(CreaturePanel+0x4c,std::uint16_t{8});})==L"Auto-ability 1: First Strike, unavailable. Acts first.",
        "an ability outside the learned slots is unavailable");
    check(creature([]{poke(at(Ffx2Only::CreatureLearned)+Flan*0xe38+8,std::uint16_t{0x8001});})==L"Auto-ability 1: First Strike. Acts first.",
        "learning the ability speaks it again");
    check(creature([]{poke(CreaturePanel+0x4c,std::uint16_t{16});}).empty(),"a row past the list stays silent");
    check(creature([]{poke(CreaturePanel+0x4c,std::uint16_t{0});put(at(Ffx2Only::CreatureSelection),std::uint32_t{Rikku});}).empty(),
        "a heroine selection stays silent");
    put(at(Ffx2Only::CreatureSelection),std::uint32_t{Flan});
    check(creature([]{poke(CreaturePanel+0x94,std::uint32_t{0});}).empty(),"an inactive list stays silent");
    poke(CreaturePanel+0x94,std::uint32_t{1});
    check(creature([]{poke(at(Ffx2Only::CreatureCommands),std::uint16_t{0x6001});}).empty(),"an unknown ability family stays silent");
    poke(at(Ffx2Only::CreatureCommands),std::uint16_t{0x4001});
    check(creature()==L"Ability 1: Bite. Bites a foe.","a known ability speaks again");
    check(creature([]{poke(CreaturePanel+0x10,std::uint32_t{0});}).empty(),"another panel stays silent");
    poke(CreaturePanel+0x10,static_cast<std::uint32_t>(at(Ffx2Only::CreatureStatusDraw)));
}
void guardChecks(){
    auto savedCharset=memory[Charset];memory[Charset][100]=0xff;
    check(select([]{rosterFocus(1);}).empty(),"malformed charset suppresses decoded speech");region(Charset,savedCharset);
    queueAccepted=false;check(select([]{rosterFocus(0);}).empty(),"queue pressure drops the packet");queueAccepted=true;
    auto hook=hooks.at(at(Ffx2Only::CharacterSelectInput));Event stale;stale.epoch=epoch;stale.arrival=true;stale.args[0]=SelectWindow;
    hook.first(stale);hook.second(stale);check(!queued.empty(),"stale-generation check starts with a queued packet");
    ++epoch;drain();check(spoken.empty(),"generation change drops the stale packet");
    put(at(Ffx2Only::StoryMode),std::uint32_t{1});
    check(runHook(Ffx2Only::CharacterSelectInput,SelectWindow,{},true).empty() && runHook(Ffx2Only::CreatureStatusInput,CreaturePanel,{},true).empty(),
        "other story modes stay silent");
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{1});
    check(runHook(Ffx2Only::CharacterSelectInput,SelectWindow,{},true).empty(),"Last Mission stays silent");
}
void tests(){
    nativeProfile=NativeProfile::Reference;hooks.clear();
    check(!installFfx2Party()&&hooks.empty()&&!receiver,"FFX profile installs no party reader or worker");
    nativeProfile=NativeProfile::Ffx2;setup();setSetting(Setting::AutoDetail,1);
    check(installFfx2Party()&&hooks.size()==2&&receiver,"verified profile and both prologues install hooks and worker");
    selectorChecks();creatureChecks();guardChecks();
    Base=0x500000;setup();memory[at(Ffx2Only::CreatureStatusInput)][3]=0;
    check(!installFfx2Party()&&hooks.empty()&&!receiver,"one mismatched prologue installs nothing");
    Base=0x600000;setup();check(installFfx2Party()&&hooks.size()==2,"relocated module prologues install against the relocated base");
    check(select()==YunaLine,"relocated tables speak");
}
}
int main(){tests();std::printf("FFX-2 party fixture: %d checks, %d failures.\n",checks,failures);return failures?1:0;}
