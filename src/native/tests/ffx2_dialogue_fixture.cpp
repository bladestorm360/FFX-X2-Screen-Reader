// FFX-2 field dialogue: the production hooks and worker over synthetic
// native memory. Names, pages, labels and glyphs are synthetic.
#include "../ffx2_table_text.hpp"
#include "../ffx2_gagazet.hpp"
#include "../settings.hpp"
#include <chrono>
#include "../events.hpp"
#include "../log_capture.hpp"
#include "../profile.hpp"
#include "../speech_domains.hpp"
#include "../x2_boot.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace {
using ffx::Ffx2Only;
uintptr_t Base=0x400000;
constexpr uintptr_t Window=0x2000000,Text=0x2010000,Charset=0x2020000,Records=0x2030000,ItemTable=0x2040000;
constexpr uintptr_t Buttons=0x2050000,Bank=0x2060000,BankTable=0x2061000,IconConfig=0x2070000,Labels=0x2080000;
int checks=0,failures=0;
bool nativeOwner=true,queueAccepted=true;
unsigned epoch=7;
std::map<uintptr_t,std::vector<std::uint8_t>> memory;
std::map<uintptr_t,std::pair<ffx::Handler,ffx::Handler>> hooks;
ffx::speechq::DomainHandler receiver=nullptr,missionReceiver=nullptr;
struct Pending {ffx::speechq::DomainHandler handler=nullptr;ffx::speechq::Header header{};std::wstring data;};
std::vector<Pending> pending;
std::vector<std::wstring> spoken;
std::vector<bool> interrupts;
std::vector<float> tones;
std::vector<ffx::speechq::Header> headers;
// The production sink drops an item whose ticket changed before delivery.
bool live(const ffx::speechq::Header& h){return !h.ticketSource || h.ticketSource->load()==h.ticket;}
void (*repeatKey)(bool)=nullptr;
bool (*repeatAvailable)()=nullptr;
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
// Digits are glyphs 0-9 and ':' is glyph 0x1a, as in ffx2sjistbl_us.bin.
// Glyph 313 is '#', past the 310-byte menu table.
const std::string Ascii="0123456789ABCDEFGHIJKLMNOP:QRSTUVWXYZ abcdefghijklmnopqrstuvwxyz.,'!?-/";
std::vector<std::string> glyphs;
void loadCharset(){
    std::vector<std::uint8_t> bytes;
    for(const auto& glyph:glyphs) bytes.insert(bytes.end(),glyph.begin(),glyph.end());
    bytes.push_back(0);region(Charset,bytes);
}
void glyph(unsigned index,const char* text){glyphs[index]=text;loadCharset();}
void resetCharset(){
    glyphs.assign(314,"_");
    for(unsigned i=0;i<Ascii.size();++i) glyphs[i]=std::string(1,Ascii[i]);
    glyphs[313]="#";loadCharset();
}
std::vector<std::uint8_t> encode(const std::string& text,bool terminate=true){
    std::vector<std::uint8_t> out;
    for(char c:text)out.push_back(static_cast<std::uint8_t>(0x30+Ascii.find(c)));
    if(terminate) out.push_back(0);
    return out;
}
// A page from text and raw token bytes: {"Hi", {0x03}, "there"}.
struct Part {std::string text;std::vector<std::uint8_t> raw;Part(const char* t):text(t){}Part(std::initializer_list<std::uint8_t> r):raw(r){}};
std::vector<std::uint8_t> pageBytes(std::initializer_list<Part> parts){
    std::vector<std::uint8_t> out;
    for(const auto& part:parts){
        const auto bytes=part.raw.empty()?encode(part.text,false):part.raw;
        out.insert(out.end(),bytes.begin(),bytes.end());
    }
    out.push_back(0);return out;
}
// One-range kernel table with name words at +0.
std::vector<std::uint8_t> kernelTable(unsigned last,unsigned stride,const std::map<unsigned,std::string>& names){
    const std::uint32_t records=0x20,strings=(last+1)*stride;
    std::vector<std::uint8_t> table(records+strings+256,0);
    const std::uint32_t header[]={1,0,0,0,last,stride,strings,records};std::memcpy(table.data(),header,sizeof header);
    unsigned cursor=0;
    for(const auto& [id,entry]:names){
        const auto text=encode(entry);const auto offset=static_cast<std::uint16_t>(cursor);
        std::memcpy(table.data()+records+id*stride,&offset,2);
        std::memcpy(table.data()+records+strings+cursor,text.data(),text.size());cursor+=static_cast<unsigned>(text.size());
    }
    return table;
}
void name(unsigned id,const std::string& text){
    const auto bytes=encode(text);
    for(unsigned i=0;i<bytes.size();++i)poke(at(Ffx2Only::CharacterNames)+40*id+i,bytes[i]);
}
void page(const std::vector<std::uint8_t>& bytes){region(Text,bytes);}
// Choice focus: cursor enabled, state 1 and the focused row.
void focus(unsigned row){poke(Window+0x146,std::uint8_t{1});poke(Window+0x144,std::uint16_t{1});poke(Window+0x148,static_cast<std::uint8_t>(row));}
void unfocus(){poke(Window+0x146,std::uint8_t{0});poke(Window+0x144,std::uint16_t{0});}
// Binds action 10 (icon token 33) on the keyboard or the pad.
void bindConfirm(bool pad,const char* label){
    poke(at(Ffx2Only::IconDevice),std::uint32_t{pad?1u:0u});
    poke(IconConfig+0x1a4+4*(10+(pad?14:0)),std::uint32_t{5});
    region(Labels,std::vector<std::uint8_t>(label,label+std::strlen(label)+1));
    poke(at(pad?Ffx2Only::PadNames:Ffx2Only::KeyNames)+4*5,static_cast<std::uint32_t>(Labels));
}
void setup(){
    memory.clear();hooks.clear();pending.clear();spoken.clear();interrupts.clear();receiver=nullptr;repeatKey=nullptr;repeatAvailable=nullptr;
    region(at(Ffx2Only::FieldTextSet),{0x55,0x8b,0xec,0x83,0x3d});
    region(at(Ffx2Only::FieldTextOpen),{0x55,0x8b,0xec,0x56,0x8b,0x75,0x08});
    region(at(Ffx2Only::FieldTextPage),{0x55,0x8b,0xec,0x81,0xec,0x14,0x01,0x00,0x00});
    region(at(Ffx2Only::FieldTextChoice),{0x55,0x8b,0xec,0x8b,0x55,0x08,0x66,0xa1});
    region(at(Ffx2Only::FieldNumberInput),{0x55,0x8b,0xec,0x83,0xec,0x14});
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    put(at(Ffx2Only::BattlePhase),std::uint8_t{0});
    put(at(Ffx2Only::Charset),static_cast<std::uint32_t>(Charset));resetCharset();
    put(at(Ffx2Only::NameTableIndex),std::int32_t{0});
    region(at(Ffx2Only::CharacterNames),std::vector<std::uint8_t>(23*40,0));
    name(0,"Yuna");name(1,"Rikku");
    region(at(Ffx2Only::FieldTextWindows),std::vector<std::uint8_t>(8*4,0));
    poke(at(Ffx2Only::FieldTextWindows),static_cast<std::uint32_t>(Window));
    region(Window,std::vector<std::uint8_t>(0x5a0,0));
    poke(Window,std::uint8_t{1});poke(Window+0xf4,static_cast<std::uint32_t>(Text));
    // Room 50, play time 61 seconds and 27 frames at normal speed.
    region(at(Ffx2Only::FieldSave),std::vector<std::uint8_t>(0x140,0));
    poke(at(Ffx2Only::FieldSave),std::uint16_t{50});
    poke(at(Ffx2Only::FieldSave)+0x12c,std::int32_t{61});poke(at(Ffx2Only::FieldSave)+0x130,std::int32_t{27});
    put(at(Ffx2Only::FieldTimeMode),std::uint8_t{0});put(at(Ffx2Only::FieldTimeSpeedFlag),std::uint8_t{0});
    // Value records of slot 0: a number, an item and a negative number.
    region(at(Ffx2Only::ValueRecords),std::vector<std::uint8_t>(8*4,0));
    poke(at(Ffx2Only::ValueRecords),static_cast<std::uint32_t>(Records));
    region(Records,std::vector<std::uint8_t>(0x80,0));
    poke(Records+1,std::uint8_t{1});poke(Records+4,std::int32_t{21});
    poke(Records+16+1,std::uint8_t{0x33});poke(Records+16+4,std::uint32_t{0x80001002});
    poke(Records+32+1,std::uint8_t{0x2d});poke(Records+32+4,std::int32_t{-5});
    region(ItemTable,kernelTable(3,0x14,{{2,"Potion"}}));
    put(at(Ffx2Only::KernelItemText),static_cast<std::uint32_t>(ItemTable));
    // Button text 0 is "Start"; entry 1 is the device placeholder.
    auto buttons=std::vector<std::uint8_t>{8,0,0,0,0x0a,0,0,0};
    const auto start=encode("Start");buttons.insert(buttons.end(),start.begin(),start.end());
    region(Buttons,buttons);put(at(Ffx2Only::ButtonText),static_cast<std::uint32_t>(Buttons));
    // Location bank 0x2c: entry 1 is "Luca".
    region(Bank,std::vector<std::uint8_t>(0x40,0));poke(Bank+0x2c,static_cast<std::uint32_t>(BankTable));
    auto bank=std::vector<std::uint8_t>{8,0,0,0,0x0a,0,0,0};
    for(const auto* text:{"X","Luca"}){const auto bytes=encode(text);bank.insert(bank.end(),bytes.begin(),bytes.end());}
    region(BankTable,bank);put(at(Ffx2Only::TextBanks),static_cast<std::uint32_t>(Bank));
    // Keyboard layout 0; labels are bound per test.
    put(at(Ffx2Only::IconDevice),std::uint32_t{0});put(at(Ffx2Only::BindingLayout),std::uint8_t{0});
    region(IconConfig,std::vector<std::uint8_t>(0x400,0xff));put(at(Ffx2Only::InputConfig),static_cast<std::uint32_t>(IconConfig));
    region(at(Ffx2Only::KeyNames),std::vector<std::uint8_t>(128*4,0));region(at(Ffx2Only::PadNames),std::vector<std::uint8_t>(128*4,0));
    page(pageBytes({"Hello"}));
}
// The worker runs with no game memory mapped.
void drain(){
    decltype(memory) saved;memory.swap(saved);nativeOwner=false;
    auto packets=std::move(pending);pending.clear();
    for(const auto& p:packets) if(p.handler) p.handler(p.header,p.data);
    memory.swap(saved);nativeOwner=true;
}
void invoke(Ffx2Only name,uintptr_t argument){
    auto it=hooks.find(at(name));
    if(it==hooks.end()){check(false,"fixture called an uninstalled dialogue hook");return;}
    ffx::Event e;e.rva=ffx::ffx2Rva(name);e.epoch=epoch;e.args[0]=argument;
    if(it->second.first)it->second.first(e);
    if(it->second.second)it->second.second(e);
}
void clear(){spoken.clear();interrupts.clear();headers.clear();}
// Runs the hooks, then the worker; returns what it spoke.
std::vector<std::wstring> run(std::initializer_list<std::pair<Ffx2Only,uintptr_t>> calls){
    clear();for(const auto& [name,argument]:calls) invoke(name,argument);
    drain();
    for(const auto& header:headers) if(live(header)) ffx::speechq::acknowledgeDelivery(header);
    return spoken;
}
std::vector<std::wstring> open(){return run({{Ffx2Only::FieldTextOpen,0},{Ffx2Only::FieldTextPage,Window}});}
std::vector<std::wstring> ready(){return run({{Ffx2Only::FieldTextPage,Window}});}
std::vector<std::wstring> choice(){return run({{Ffx2Only::FieldTextChoice,0}});}
std::vector<std::wstring> number(){return run({{Ffx2Only::FieldNumberInput,0}});}
std::vector<std::wstring> repeat(){
    clear();if(repeatAvailable&&repeatAvailable())repeatKey(false);
    drain();return spoken;
}
using Lines=std::vector<std::wstring>;
}

namespace ffx {
uintptr_t address(unsigned rva){return rva?Base+rva:Base;}
unsigned generation(){return epoch;}
bool nativeGameThread(){return nativeOwner;}
bool nativeReaderResourcesReady() noexcept {return true;}
unsigned byteCopies=0; // Single-byte copies of page text or the charset.
bool copy(uintptr_t source,void* out,size_t size){
    check(nativeOwner,"game memory is only copied on native hook owner");
    if(size==1 && ((source>=Text && source<Text+0x1000) || (source>=Charset && source<Charset+0x1000))) ++byteCopies;
    for(const auto& [start,bytes]:memory)if(source>=start&&source-start<=bytes.size()&&size<=bytes.size()-(source-start)){
        std::memcpy(out,bytes.data()+(source-start),size);return true;}
    return false;
}
uintptr_t refuseHook=0;
bool hookAddress(uintptr_t target,unsigned id,Handler before,Handler after){
    check(target==address(id&0x00ffffffu),"hook target follows relocated module base");
    if(target==refuseHook) return false;
    hooks[target]={before,after};return true;
}
bool attachHook(const HookRequest& request,HookListener& added){
    if(!hookAddress(request.target,request.id,request.enter,request.leave)) return false;
    added={request.target,0};return true;
}
bool withdrawHook(HookListener listener){return hooks.erase(listener.target)!=0;}
void hotkeyChordWhen(unsigned key,bool shift,void(*action)(bool),bool(*available)(),bool exclusive){
    check(key=='T' && !shift && !exclusive,"plain T repeats dialogue");repeatKey=action;repeatAvailable=available;
}
void navAudioTimingBeep(float frequency,unsigned capturedEpoch,Setting gate) {
    check(!nativeOwner && capturedEpoch==epoch && gate==Setting::MissionCues,"mission cue uses the preparation owner and current epoch");
    if(setting(gate)) tones.push_back(frequency);
}
void navAudioCancelGagazetBeep() {}
void formatLogCapture(LogCapture&,char*,size_t){}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){
    check(domain==Ffx2DialogueDomain || domain==Ffx2MissionDomain,"readers register their own worker domains");
    (domain==Ffx2MissionDomain?missionReceiver:receiver)=fn;
}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t* extra,unsigned length,unsigned current){
    check(nativeOwner,"snapshot queued on native owner");check(domain==Ffx2DialogueDomain || domain==Ffx2MissionDomain,"snapshot uses a registered domain");
    if(!queueAccepted)return false;
    Pending p;p.handler=domain==Ffx2MissionDomain?missionReceiver:receiver;
    p.header.generation=current;p.header.queuedAt=GetTickCount64();p.data.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));
    if(length) p.data.append(extra,length);
    pending.push_back(std::move(p));return true;
}
bool emitOwned(std::wstring text,const Header& header,const char*,bool,bool interrupt){
    check(!nativeOwner,"dialogue text assembled on preparation worker");
    if(text.empty())return false;
    spoken.push_back(std::move(text));interrupts.push_back(interrupt);headers.push_back(header);return true;
}
}
}

namespace {
using namespace ffx;
void useSlot(unsigned slot){poke(at(Ffx2Only::FieldTextWindows)+4*slot,static_cast<std::uint32_t>(Window));poke(Window+1,static_cast<std::uint8_t>(slot));}
void room(unsigned value){poke(at(Ffx2Only::FieldSave),static_cast<std::uint16_t>(value));}
void pageChecks(){
    check(open()==Lines{L"Hello"} && !interrupts[0],"a new page speaks once without interrupting");
    check(ready().empty(),"the same page prepared again stays silent");
    check(repeat()==Lines{L"Hello"} && interrupts[0],"T repeats the open page and interrupts");
    poke(Window+0x146,std::uint8_t{1});check(repeat().empty(),"T is withdrawn while the window has a cursor");
    poke(Window+0x146,std::uint8_t{0});
    run({{Ffx2Only::FieldTextOpen,0}});check(repeat().empty(),"a new window lifetime retires the repeat");
    page(pageBytes({{0x13,0x30},{0x03},"Hello there"}));
    check(open()==Lines{L"Yuna: Hello there"},"a leading speaker name gets a colon");
    check(repeat()==Lines{L"Yuna: Hello there"},"T repeats the spoken page with its speaker");
    page(pageBytes({{0x09,0x30},{0x13,0x31},{0x03},"Rest?"}));
    check(open()==Lines{L"Rikku: Rest?"},"layout tokens before the speaker keep the colon");
    page(pageBytes({"I saw ",{0x13,0x30},{0x03},"there"}));
    check(open()==Lines{L"I saw Yuna there"},"a name inside a line is not a speaker");
    glyph(71,"&");
    page(pageBytes({{0x13,0x31}," ",{0x77}," ",{0x13,0x30},{0x03},"Go!"}));
    check(open()==Lines{L"Rikku & Yuna: Go!"},"a joint speaker line gets one colon after both names");
    page(pageBytes({{0x13,0x31},", I saw ",{0x13,0x30},{0x03},"there"}));
    check(open()==Lines{L"Rikku, I saw Yuna there"},"a name after a long run is not a joint speaker");
    resetCharset();
    ++epoch;check(repeat().empty(),"a load retires the repeat");
}
// Readable whole pages are copied in page-sized chunks, not byte by byte.
void chunkChecks(){
    auto text=pageBytes({"Hello"});text.resize(0x1000);page(text);
    auto charset=memory[Charset];charset.resize(0x1000);region(Charset,charset);
    byteCopies=0;check(open()==Lines{L"Hello"} && !byteCopies,"page text and charset copy in page-sized chunks");
    page(pageBytes({"Hello"}));resetCharset();
    byteCopies=0;check(open()==Lines{L"Hello"} && byteCopies,"a short readable source keeps the bytewise bounds");
}
void choiceChecks(){
    page(pageBytes({{0x13,0x31},{0x03},"Pick",{0x03},{0x10,0x30},"Yes",{0x03},{0x10,0x31},{0x03},{0x10,0x32},"No"}));
    check(open()==Lines{L"Rikku: Pick"},"a choice page speaks its prompt");
    check(repeat().empty(),"a choice page is not repeated");
    focus(0);check(choice()==Lines{L"Yes"} && !interrupts[0],"the first focused choice follows its prompt");
    check(choice().empty(),"an unchanged choice stays silent");
    focus(1);check(choice()==Lines{L"Empty"} && interrupts[0],"a blank row is Empty and a move interrupts");
    focus(2);check(choice()==Lines{L"No"} && interrupts[0],"each move speaks the focused row");
    unfocus();check(choice().empty(),"losing focus is silent");
    run({{Ffx2Only::FieldTextOpen,0}});focus(1);
    check(ready()==Lines{L"Rikku: Pick",L"Empty"} && !interrupts[0] && !interrupts[1],"a page that opens focused speaks prompt then choice");
    {const auto prompt=headers[0],first=headers[1];
    focus(2);check(choice()==Lines{L"No"} && live(prompt) && !live(first),"a row move keeps the prompt and retires the earlier row at delivery");
    run({{Ffx2Only::FieldTextOpen,0}});check(!live(prompt),"a new window lifetime retires the old prompt at delivery");}
    clear();invoke(Ffx2Only::FieldTextOpen,0);focus(0);invoke(Ffx2Only::FieldTextPage,Window);
    unfocus();invoke(Ffx2Only::FieldTextChoice,0);drain();
    check(spoken==Lines{L"Rikku: Pick"},"focus loss before preparation keeps only the opening prompt");
    focus(0);check(choice()==Lines{L"Yes"},"focus returns without repeating the prompt");

    clear();invoke(Ffx2Only::FieldTextOpen,0);focus(0);invoke(Ffx2Only::FieldTextPage,Window);
    focus(2);queueAccepted=false;invoke(Ffx2Only::FieldTextChoice,0);queueAccepted=true;drain();
    check(spoken==Lines{L"Rikku: Pick"},"a rejected replacement capture keeps only the opening prompt");
    check(choice()==Lines{L"No"},"a replacement retry does not repeat the prompt");

    focus(40);check(choice().empty(),"a row past the choice limit is refused");
    unfocus();poke(Window+0x148,std::uint8_t{0});
}
void tokenChecks(){
    page(pageBytes({"Got ",{0x12,0x31}," and ",{0x12,0x30}," gil, ",{0x12,0x32}," left"}));
    check(open()==Lines{L"Got Potion and 21 gil, 0 left"},"token 12 resolves item and number value records");
    page(pageBytes({"Off to ",{0x1e,0x31}}));check(open()==Lines{L"Off to Luca"},"location bank names resolve");
    page(pageBytes({"Press ",{0x12,0x50}}));check(open()==Lines{L"Press Start"},"button text resolves");
    page(pageBytes({"Press ",{0x12,0x51}}));check(open().empty(),"a device placeholder keeps the page silent");
    page(pageBytes({"Time ",{0x12,0xe2}}));check(open()==Lines{L"Time 01:01:30"},"field time reads the save clock");
    poke(at(Ffx2Only::FieldTimeMode),std::uint8_t{2});check(open().empty(),"an unknown time mode keeps the page silent");
    poke(at(Ffx2Only::FieldTimeMode),std::uint8_t{0});
    page(pageBytes({"Sign ",{0x2c,0x99}}));check(open()==Lines{L"Sign #"},"field charset extends past the menu table");
    page(pageBytes({{0x13,0x47}}));check(open().empty(),"an unresolved name token keeps the page silent");
}
void iconChecks(){
    page(pageBytes({"Push ",{0x0b,0x33}}));
    check(open().empty(),"an unbound icon keeps the page silent");
    bindConfirm(false,"Enter");check(open()==Lines{L"Push Enter"},"icon 33 reads the bound key label");
    bindConfirm(true,"Cross");check(open()==Lines{L"Push Cross"},"the pad device reads the pad label");
    bindConfirm(false,"D");
    glyph(10," ");glyph(0x69-0x30,"Z");glyph(0x7e-0x30,"o");glyph(0x7c-0x30,"m");
    useSlot(5);room(206);page({0x09,0x30,0x03,0x0b,0x33,0x3a,0x69,0x7e,0x7e,0x7c,0});
    check(run({{Ffx2Only::FieldTextOpen,5},{Ffx2Only::FieldTextPage,Window}})==Lines{L"Zoom. Press D."},"Deck legend names the action first");
    resetCharset();useSlot(0);room(50);
}
void storyChecks(){
    glyph(10," ");useSlot(1);room(121);
    auto cipher=encode("Cipher record status",false);
    for(auto byte:{0x4a,0x3a,0x31,0x44,0x33,0x44,0}) cipher.push_back(static_cast<std::uint8_t>(byte));
    page(cipher);
    check(run({{Ffx2Only::FieldTextOpen,1},{Ffx2Only::FieldTextPage,Window}})==Lines{L"Collected ciphers. 1, missing, 3, missing."},
        "cipher page speaks each slot");
    resetCharset();glyph(97,"\xe2\x98\x85");glyph(208,"S");useSlot(0);room(245);
    page(pageBytes({{0x2c,0x30},"A",{0x91}," to BC",{0x91}}));
    check(open()==Lines{L"high SA to high BC"},"room 245 speaks stars as high");
    resetCharset();room(50);
}
void numberChecks(){
    page(pageBytes({"Code?",{0x10,0x53}}));check(open()==Lines{L"Code?"},"number prompt speaks");
    poke(Window+0x130,static_cast<std::uint32_t>(at(Ffx2Only::FieldNumberInput)));
    poke(Window+0x14a,std::uint8_t{4});poke(Window+0x150,std::uint32_t{125});
    check(repeat().empty(),"T is withdrawn during number entry");
    check(number()==Lines{L"0125"} && !interrupts[0],"number entry speaks the shown digits");
    check(number().empty(),"an unchanged number stays silent");
    poke(Window+0x148,std::uint8_t{2});check(number()==Lines{L"2"} && interrupts[0],"a cursor move speaks the focused digit");
    poke(Window+0x150,std::uint32_t{135});check(number()==Lines{L"0135"} && interrupts[0],"a changed value speaks again");
    {const auto digit=headers[0];check(live(digit),"a digit is delivered while its entry is open");
    poke(Window+0x144,std::uint16_t{2});poke(Window+0x150,std::uint32_t{136});check(number().empty(),"a closing entry is silent");
    check(!live(digit),"completing the entry retires a digit still waiting for speech");}
    poke(Window+0x144,std::uint16_t{0});poke(Window+0x148,std::uint8_t{4});check(number().empty(),"a cursor past the digits is refused");
    run({{Ffx2Only::FieldTextOpen,3}});useSlot(3);room(121);poke(Window+0x148,std::uint8_t{0});
    check(run({{Ffx2Only::FieldNumberInput,3}})==Lines{L"0 1 3 6. Digit 1 of 4. 0."},"place entry speaks each digit and the cursor place");
    check(run({{Ffx2Only::FieldNumberInput,3}}).empty(),"place speech is queued once");
    poke(Window+0x148,std::uint8_t{1});check(run({{Ffx2Only::FieldNumberInput,3}})==Lines{L"Digit 2 of 4. 1."},"place speech names the moved digit");
    clear();invoke(Ffx2Only::FieldTextOpen,3);
    poke(Window+0x148,std::uint8_t{0});invoke(Ffx2Only::FieldNumberInput,3);
    poke(Window+0x148,std::uint8_t{1});invoke(Ffx2Only::FieldNumberInput,3);
    poke(Window+0x148,std::uint8_t{2});invoke(Ffx2Only::FieldNumberInput,3);
    drain();
    check(spoken==Lines{L"0 1 3 6. Digit 3 of 4. 3."},"rapid cursor updates prepare only the latest digit and keep the opening value");

    clear();invoke(Ffx2Only::FieldTextOpen,3);
    poke(Window+0x148,std::uint8_t{0});invoke(Ffx2Only::FieldNumberInput,3);drain();
    check(headers.size()==1,"initial numeric value is queued for delivery");
    poke(Window+0x148,std::uint8_t{1});invoke(Ffx2Only::FieldNumberInput,3);drain();
    check(headers.size()==2,"first move supersedes the queued entry");
    poke(Window+0x148,std::uint8_t{2});invoke(Ffx2Only::FieldNumberInput,3);drain();
    check(headers.size()==3 && !live(headers[0]) && !live(headers[1]) && live(headers[2]) &&
        spoken.back()==L"0 1 3 6. Digit 3 of 4. 3.","only the latest prepared digit and its unheard value reach delivery");

    clear();
    poke(Window+0x150,std::uint32_t{1136});invoke(Ffx2Only::FieldNumberInput,3);
    poke(Window+0x150,std::uint32_t{2136});invoke(Ffx2Only::FieldNumberInput,3);
    drain();check(spoken==Lines{L"2 1 3 6. Digit 3 of 4. 3."},"rapid edits prepare only the latest value");
    queueAccepted=false;poke(Window+0x148,std::uint8_t{3});invoke(Ffx2Only::FieldNumberInput,3);queueAccepted=true;
    check(headers.size()==1 && !live(headers[0]),"a rejected capture still retires an older prepared digit");
    check(run({{Ffx2Only::FieldNumberInput,3}})==Lines{L"2 1 3 6. Digit 4 of 4. 6."},
        "the current digit and unheard value retry after queue pressure");

    poke(Window+0x130,std::uint32_t{0});poke(Window+0x14a,std::uint8_t{0});useSlot(0);room(50);
}
void guardChecks(){
    page(pageBytes({"Guard"}));
    memory[Charset].back()='_';check(open().empty(),"an unterminated field charset keeps the page silent");resetCharset();
    queueAccepted=false;check(open().empty(),"queue pressure drops the page");queueAccepted=true;
    clear();invoke(Ffx2Only::FieldTextOpen,0);invoke(Ffx2Only::FieldTextPage,Window);
    check(pending.size()==1,"stale-generation check starts with a queued page");
    ++epoch;drain();check(spoken.empty(),"a generation change drops the stale page");
    put(at(Ffx2Only::StoryMode),std::uint32_t{1});check(open().empty(),"other story modes stay silent");
    put(at(Ffx2Only::StoryMode),std::uint32_t{0});put(at(Ffx2Only::LastMissionFlag),std::uint8_t{1});
    check(open()==Lines{L"Guard"},"Last Mission admits revealed field dialogue");
    put(at(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    poke(at(Ffx2Only::BattlePhase),std::uint8_t{1});check(open()==Lines{L"Guard"} && repeat().empty(),"T is withdrawn in battle");
    poke(at(Ffx2Only::BattlePhase),std::uint8_t{0});
    poke(at(Ffx2Only::FieldTextWindows),std::uint32_t{0});check(open().empty(),"an unregistered window is ignored");
}
constexpr auto Open=Ffx2Only::FieldTextOpen,Ready=Ffx2Only::FieldTextPage;
constexpr auto Number=Ffx2Only::FieldNumberInput,Choice=Ffx2Only::FieldTextChoice;
constexpr uintptr_t Windows=0x18ceb20,IconName=Labels;
template<class T> void put(uintptr_t base,unsigned offset,T value) {poke(base+offset,value);}

void missionImage() {
    const auto listener=receiver;
    const auto key=repeatKey;
    const auto available=repeatAvailable;
    auto previousHooks=std::move(hooks);
    setup();
    hooks=std::move(previousHooks);receiver=listener;repeatKey=key;repeatAvailable=available;
    tones.clear();
    memory[Charset].assign(0x80,'x');
    memory[Charset][0]=' ';memory[Charset][1]='A';memory[Charset][2]='B';memory[Charset].push_back(0);
}
void iconBindings(bool pad,bool alternate,unsigned action,unsigned nativeIndex,const char* label) {
    put(at(Ffx2Only::IconDevice),pad?1u:0u);
    put(at(Ffx2Only::BindingLayout),static_cast<uint8_t>(alternate));
    poke(IconConfig+(alternate?0x2e8:0x1a4)+4*(action+(pad?14u:0u)),nativeIndex);
    region(IconName,std::vector<uint8_t>(label,label+std::strlen(label)+1));
    poke(at(pad?Ffx2Only::PadNames:Ffx2Only::KeyNames)+4*nativeIndex,static_cast<uint32_t>(IconName));
}

void numberImage(uint32_t value,uint8_t cursor) {
    poke(Window+0x130,static_cast<uint32_t>(at(Number)));poke(Window+0x14a,uint8_t{4});
    poke(Window+0x148,cursor);poke(Window+0x150,value);
}

#include "ffx2_gagazet_fixture.inc"
#include "ffx2_duty_calls_fixture.inc"
#include "ffx2_story_fixture.inc"
#include "ffx2_optional_fixture.inc"
void missions() {
    nativeProfile=NativeProfile::Ffx2;setup();
    check(installFfx2Dialogue() && x2gagazet::install() && missionReceiver,"mission observer shares the installed dialogue reader");
    if(!missionReceiver) return;
    gagazetChecks();dutyChecks();missionStoryChecks();optionalChecks();
}

void lastMissionDialogueChecks() {
    constexpr uintptr_t ItemsWindow=0x3300000,PriceWindow=0x3301000,ItemsPage=0x3302000,PricePage=0x3303000;
    ++epoch;region(Window,std::vector<uint8_t>(0x5a0));poke(Window,uint8_t{1});poke(Window+0xf4,static_cast<uint32_t>(Text));
    put(at(Ffx2Only::LastMissionFlag),uint8_t{1});put(at(Ffx2Only::StoryMode),1u);
    page(pageBytes({"Tutorial"}));
    check(open()==Lines{L"Tutorial"},"Last Mission tutorial speaks with nonzero story mode");
    check(ready().empty(),"redrawing the same Last Mission lifetime stays quiet");
    check(repeat()==Lines{L"Tutorial"},"T still reviews an open Last Mission tutorial");
    const auto frames=[](unsigned count){while(count--) ffx::ffx2DialogueFrame();};
    frames(10);
    check(ready().empty(),"a late redraw without a new lifetime stays quiet");
    frames(8);
    check(open().empty(),"a reset within 9 input updates of the last capture stays quiet");
    frames(9);
    check(open()==Lines{L"Tutorial"},"an identical message in a new lifetime speaks in the reused window");
    check(ready().empty(),"redrawing the new Last Mission lifetime stays quiet");
    // Live 2027-01-01: each frame reopens and re-sets the window while it is
    // marked hidden, then prepares the page once it is shown again.
    bool quiet=true;
    for(unsigned frame=0;frame<30;++frame) {
        frames(1);poke(Window,uint8_t{0});
        clear();invoke(Ffx2Only::FieldTextOpen,0);invoke(Ffx2Only::FieldTextSet,0);
        poke(Window,uint8_t{1});invoke(Ffx2Only::FieldTextPage,Window);drain();
        quiet=quiet && spoken.empty();
    }
    check(quiet,"a message re-set every frame while hidden speaks once");
    page(pageBytes({"Use ", {0x31}," now"}));
    check(open().size()==1,"different content in the same Last Mission window is spoken");
    {
        // Live 2027-01-01: the battle log is group 3 in slots 1-4, newest
        // line lowest (slot 1), and every shown line is redrawn per entry.
        constexpr uintptr_t LogPages=0x3310000;
        const auto logWindow=[](unsigned slot){return uintptr_t{0x3308000}+slot*0x1000;};
        const auto line=[&](unsigned slot,const char* text) {
            region(logWindow(slot),std::vector<uint8_t>(0x5a0));
            poke(logWindow(slot),uint8_t{1});poke(logWindow(slot)+1,static_cast<uint8_t>(slot));
            poke(logWindow(slot)+0x0a,uint16_t{3});poke(logWindow(slot)+0x18,368.8f-20.f*slot);
            poke(logWindow(slot)+0xf4,static_cast<uint32_t>(LogPages+slot*0x1000));
            poke(at(Ffx2Only::FieldTextWindows)+4*slot,static_cast<uint32_t>(logWindow(slot)));
            region(LogPages+slot*0x1000,pageBytes({text}));
        };
        const auto redraw=[&](unsigned shown) {
            frames(20);clear();
            for(unsigned slot=1;slot<=shown;++slot) {
                invoke(Ffx2Only::FieldTextOpen,slot);invoke(Ffx2Only::FieldTextSet,slot);
                invoke(Ffx2Only::FieldTextPage,logWindow(slot));
            }
            drain();
            for(const auto& header:headers) if(live(header)) ffx::speechq::acknowledgeDelivery(header);
            return spoken;
        };
        const char* texts[]={"Attack","Miss","Heal","Guard","Steal"};
        const wchar_t* spokenTexts[]={L"Attack",L"Miss",L"Heal",L"Guard",L"Steal"};
        // After entry n, slot s shows entry n-s+1.
        const auto entry=[&](unsigned n) {
            const unsigned shown=n<4?n:4;
            for(unsigned slot=1;slot<=shown;++slot) line(slot,texts[n-slot]);
            return redraw(shown);
        };
        bool growth=true;
        for(unsigned n=1;n<=4;++n) growth=growth && entry(n)==Lines{spokenTexts[n-1]};
        check(growth,"each new battle log line speaks only itself");
        check(entry(5)==Lines{L"Steal"},"a scrolled battle log speaks only the new bottom line");
        check(redraw(4)==Lines{L"Steal"},"a repeated bottom line in a full battle log still speaks");
        for(unsigned slot=1;slot<=4;++slot) poke(at(Ffx2Only::FieldTextWindows)+4*slot,uint32_t{0});
    }
    focus(0);page(pageBytes({{0x10,0x30,0x03,0x10,0x31}}));
    const auto column=[&](unsigned slot,uintptr_t window,uintptr_t source,const std::vector<uint8_t>& contents) {
        region(window,std::vector<uint8_t>(0x5a0));
        poke(window,uint8_t{1});poke(window+1,static_cast<uint8_t>(slot));poke(window+0xa,uint16_t{2});
        poke(window+0x18,18.f);poke(window+0xf4,static_cast<uint32_t>(source));
        poke(at(Ffx2Only::FieldTextWindows)+4*slot,static_cast<uint32_t>(window));region(source,contents);
    };
    column(1,ItemsWindow,ItemsPage,pageBytes({"Potion"}));
    column(2,PriceWindow,PricePage,pageBytes({"25"}));
    clear();invoke(Ffx2Only::FieldTextOpen,1);invoke(Ffx2Only::FieldTextPage,ItemsWindow);drain();
    check(spoken.empty(),"visible shop columns stay silent outside selector focus");
    check(open()==Lines{L"Empty"},"a blank Last Mission shop row says Empty");
    focus(1);
    check(choice()==Lines{L"Potion, 25"} && interrupts.back(),"shop speaks the matching item and price");
    put(at(Ffx2Only::LastMissionFlag),uint8_t{0});put(at(Ffx2Only::StoryMode),0u);
}
void tests(){
    nativeProfile=NativeProfile::Reference;hooks.clear();
    check(!installFfx2Dialogue()&&hooks.empty()&&!receiver&&!repeatKey,"FFX profile installs no dialogue reader");
    nativeProfile=NativeProfile::Ffx2;setup();
    check(installFfx2Dialogue()&&hooks.size()==5&&receiver&&repeatKey,"verified profile and all prologues install hooks, worker and T");
    pageChecks();chunkChecks();choiceChecks();tokenChecks();iconChecks();storyChecks();numberChecks();lastMissionDialogueChecks();
    storyFixture::checkpoint();guardChecks();
    Base=0x500000;setup();memory[at(Ffx2Only::FieldNumberInput)][3]=0;
    check(!installFfx2Dialogue()&&hooks.empty()&&!receiver,"one mismatched prologue installs nothing");
    setup();refuseHook=at(Ffx2Only::FieldNumberInput);
    check(!installFfx2Dialogue()&&hooks.empty()&&!receiver&&!repeatKey,"a failed attach withdraws the group and binds no worker or T");
    refuseHook=0;
    Base=0x600000;setup();check(installFfx2Dialogue()&&hooks.size()==5,"relocated module prologues install against the relocated base");
    page(pageBytes({"Moved"}));check(open()==Lines{L"Moved"},"relocated tables speak");
}
}
int main(int argc,char** argv) {
    if(argc==2 && !std::strcmp(argv[1],"--missions")) missions();
    else tests();
    std::printf("FFX-2 %s fixture: %d checks, %d failures.\n",argc==2?"mission":"dialogue",checks,failures);
    return failures?1:0;
}
