// FFX-2 Save/Load reader fixture, main story and Last Mission. Synthetic memory only; no game
// or save data is opened.
#include "../x2_boot.hpp"
#include "../events.hpp"
#include "../profile.hpp"
#include "../speech_domains.hpp"
#include "../log_capture.hpp"
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {
using namespace ffx;
uintptr_t fixtureImageBase=0x500000;
int checks=0,failures=0;
bool nativeOwner=true;
bool queueAccepted=true,interrupted=false;
unsigned epoch=7,hooks=0;
using HookPair=std::pair<ffx::Handler,ffx::Handler>;
std::map<uintptr_t,HookPair> installed;
ffx::speechq::DomainHandler receiver=nullptr;
ffx::speechq::Header anchor{};
std::wstring packet,spoken;
std::map<uintptr_t,std::vector<unsigned char>> memory;
void check(bool ok,const char* name) {++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
template<class T> void put(uintptr_t at,T value) {
    auto& bytes=memory[at];bytes.resize(sizeof value);std::memcpy(bytes.data(),&value,sizeof value);
}
void bytes(uintptr_t at,const char* value) {
    auto& out=memory[at];const auto n=std::strlen(value)+1;
    out.assign(value,value+n);
}
}

namespace ffx {
uintptr_t address(unsigned rva) {check(rva==0,"FFX-2 addresses use the image base explicitly");return fixtureImageBase;}
unsigned generation(){return epoch;}
bool copy(uintptr_t source,void* out,size_t count) {
    check(nativeOwner,"game memory is read only on native owner");
    for(const auto& entry:memory) if(source>=entry.first && source-entry.first<=entry.second.size() &&
        count<=entry.second.size()-(source-entry.first)) {
        std::memcpy(out,entry.second.data()+source-entry.first,count);return true;
    }
    return false;
}
bool hookAddress(uintptr_t target,unsigned,Handler before,Handler after) {
    ++hooks;installed[target]={before,after};return true;
}
bool nativeGameThread(){return nativeOwner;}
bool outputAt(const std::wstring&,bool,const char*,unsigned){return true;}
void formatLogCapture(LogCapture&,char*,size_t){}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset) {
    check(domain==Ffx2SaveDomain,"save reader uses its assigned domain");receiver=fn;
}
bool captureDomain(unsigned domain,const void* data,unsigned size,const wchar_t*,unsigned,unsigned current) {
    check(nativeOwner,"native hook submits an owned snapshot");
    check(domain==Ffx2SaveDomain,"save snapshot domain");
    if(!queueAccepted)return false;
    packet.assign(static_cast<const wchar_t*>(data),size/sizeof(wchar_t));
    anchor.generation=current;return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool interrupt) {
    interrupted=interrupt;
    check(!nativeOwner,"save speech prepared away from native hook");spoken=std::move(text);return true;
}
}
}

namespace {
using namespace ffx;
constexpr unsigned Populate=0x12b070,NewRow=0x12adb0,Open=0x12b380,Refresh=0x12ac40,Focus=0x12afa0;
constexpr unsigned Result=0x12b290,Question=0x12b2f0,Button=0x12ac20,PopupClose=0x12ac80,HideResult=0x12ac60,Destroy=0x12b440;
constexpr unsigned LmPopulate=0x12b190,LmNew=0x12aeb0,Counter=0x12aff0;
uintptr_t at(unsigned rva){return address(0)+rva;}
void relocate(unsigned site,unsigned offset,unsigned targetRva) {
    const std::uint32_t operand=static_cast<std::uint32_t>(at(targetRva));
    std::memcpy(memory[at(site)].data()+offset,&operand,sizeof operand);
}
template<class F> void invoke(unsigned rva,Event& e,const F& change) {
    auto found=installed.find(at(rva));check(found!=installed.end(),"fixture site installed");
    if(found==installed.end())return;
    if(found->second.first)found->second.first(e);
    change();
    if(found->second.second)found->second.second(e);
}
void drain() {
    nativeOwner=false;if(receiver&&!packet.empty())receiver(anchor,packet);packet.clear();nativeOwner=true;
}
std::wstring focus(unsigned index) {
    spoken.clear();Event e;e.epoch=epoch;e.args[0]=index;invoke(Focus,e,[]{});drain();return spoken;
}
std::wstring saveCounter(unsigned value) {
    spoken.clear();Event e;e.epoch=epoch;e.args[0]=value;invoke(Counter,e,[]{});drain();return spoken;
}
void populate(unsigned uiIndex,const char* displayed,const char* location,const char* playtime) {
    bytes(0x600000,displayed);bytes(0x601000,location);bytes(0x602000,playtime);
    Event e;e.epoch=epoch;e.args[0]=uiIndex;e.args[1]=0x600000;e.args[2]=0x601000;e.args[7]=0x602000;
    invoke(Populate,e,[]{});
}
void setup() {
    memory.clear();installed.clear();hooks=0;receiver=nullptr;queueAccepted=true;
    memory[at(Populate)]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68};
    memory[at(LmPopulate)]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68,0,0,0,0};
    memory[at(LmNew)]={0x6a,0x00,0x68,0,0,0,0};
    memory[at(Counter)]={0x55,0x8b,0xec,0x68,0,0,0,0};
    relocate(LmPopulate,7,0x9efa68);relocate(LmNew,3,0x9ef7c8);relocate(Counter,4,0x9ef5e0);
    memory[at(NewRow)]={0x6a,0x00,0x68,0x68,0xf6,0xde,0x00};
    memory[at(Open)]={0x55,0x8b,0xec,0x83,0xec,0x20,0x56};
    memory[at(Refresh)]={0x8b,0x0d,0x50,0xee,0xde,0x00};
    memory[at(Focus)]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68};
    memory[at(Result)]={0x55,0x8b,0xec,0x68,0x68,0xf0,0xde,0x00};
    memory[at(Question)]={0x55,0x8b,0xec,0x68,0xa8,0xf2,0xde,0x00};
    memory[at(Button)]={0x8b,0x0d,0x50,0xee,0xde,0x00,0x6a,0x01};
    memory[at(PopupClose)]={0x8b,0x0d,0x50,0xee,0xde,0x00,0x6a,0x01};
    memory[at(HideResult)]=memory[at(PopupClose)];memory[at(Destroy)]={0x56,0x8b,0x35,0x50,0xee,0xde,0x00};
    relocate(HideResult,2,0x9eee50);relocate(Destroy,3,0x9eee50);
    relocate(NewRow,3,0x9ef668);relocate(Refresh,2,0x9eee50);
    relocate(Result,4,0x9ef068);relocate(Question,4,0x9ef2a8);
    relocate(Button,2,0x9eee50);relocate(PopupClose,2,0x9eee50);
    put(at(ffx2Rva(Ffx2Only::StoryMode)),0u);
    put(at(ffx2Rva(Ffx2Only::LastMissionFlag)),std::uint8_t{0});
}

void lastMissionRows(Event& open) {
    put(at(ffx2Rva(Ffx2Only::LastMissionFlag)),std::uint8_t{1});
    check(focus(5).empty(),"Last Mission cannot repeat a main-story row");
    check(saveCounter(37)==L"37/100" && !interrupted,"Last Mission counter speaks without cutting off its row");
    check(saveCounter(37).empty(),"repeated Last Mission counter value is suppressed");
    check(saveCounter(0)==L"0/100" && saveCounter(100)==L"100/100","Last Mission counter includes both valid bounds");
    check(saveCounter(101).empty(),"Last Mission counter rejects values above 100");
    Event pendingCounter{};pendingCounter.epoch=epoch;pendingCounter.args[0]=38;invoke(Counter,pendingCounter,[]{});
    check(!packet.empty(),"counter setter queues an owned worker snapshot");
    invoke(Open,open,[]{});spoken.clear();drain();
    check(spoken.empty(),"list invalidation cancels queued counter speech");
    check(saveCounter(38)==L"38/100","list invalidation resets counter duplicate suppression");
    invoke(Open,open,[]{});
    Event lm{};lm.epoch=epoch;
    bytes(at(0x9ef888),"New Last Mission save");invoke(LmNew,lm,[]{});
    check(focus(0)==L"New Last Mission save" && !interrupted,"first row after opening queues behind the counter");
    lm.args[0]=99;lm.args[1]=0x600000;lm.args[2]=0x601000;lm.args[5]=0x603000;lm.args[7]=0x602000;
    bytes(lm.args[1],"100");bytes(lm.args[2],"Tower 80F");bytes(lm.args[5],"Yuna Gunner Lv. 1");bytes(lm.args[7],"Play Time 000:41:33");
    invoke(LmPopulate,lm,[]{});
    check(focus(99)==L"Slot 100. Tower 80F. Yuna Gunner Lv. 1. Play Time 000:41:33" && interrupted,"later Last Mission row interrupts and speaks slot, floor, level and time");
    check(focus(99).empty(),"same Last Mission row is suppressed");
    lm.args[0]=1;bytes(lm.args[1],"0");bytes(lm.args[2],"Tower 4F");invoke(LmPopulate,lm,[]{});
    check(focus(1)==L"Autosave. Tower 4F. Yuna Gunner Lv. 1. Play Time 000:41:33","Last Mission file zero is the Autosave row");
    lm.args[0]=100;invoke(LmPopulate,lm,[]{});
    check(focus(100).empty(),"Last Mission rejects UI rows beyond its 100 slots");
    check(focus(199).empty(),"Last Mission rejects main-story-only rows");
    check(focus(0)==L"New Last Mission save","new-save label survives scrolling");
    populate(2,"3","Besaid","00:03:00");
    check(focus(2).empty(),"main-story population is ignored in Last Mission");
    memory.erase(at(ffx2Rva(Ffx2Only::LastMissionFlag)));
    check(focus(99).empty(),"unreadable Last Mission flag fails closed");
    put(at(ffx2Rva(Ffx2Only::LastMissionFlag)),std::uint8_t{0});
    check(focus(99).empty() && focus(198).empty() && focus(200).empty(),"leaving Last Mission retires its rows");
    check(saveCounter(38).empty(),"the main story has no slot counter speech");
    Event lmRow{};lmRow.epoch=epoch;lmRow.args[0]=3;lmRow.args[1]=0x600000;lmRow.args[2]=0x601000;lmRow.args[5]=0x603000;lmRow.args[7]=0x602000;
    invoke(LmPopulate,lmRow,[]{});
    check(focus(3).empty(),"Last Mission population is ignored in the main story");
}

void hookChecks() {
    nativeProfile=NativeProfile::Ffx2;setup();
    auto& prologue=memory[at(Populate)];prologue[0]=0;
    check(!installFfx2SaveReader()&&!hooks&&!receiver,"prologue mismatch refuses reader as a unit");
    prologue[0]=0x55;
    const std::pair<unsigned,unsigned> relocations[]={{NewRow,3},{Refresh,2},{Result,4},{Question,4},{Button,2},{PopupClose,2},{Destroy,3},{HideResult,2}};
    for(const auto& relocation:relocations) {
        setup();memory[at(relocation.first)][relocation.second]^=0x01;
        check(!installFfx2SaveReader()&&!hooks&&!receiver,"relocated operand mismatch refuses reader");
    }
    const std::pair<unsigned,unsigned> lmRelocations[]={{LmPopulate,7},{LmNew,3},{Counter,4}};
    for(const auto& relocation:lmRelocations) {
        setup();memory[at(relocation.first)][relocation.second]^=0x01;
        check(installFfx2SaveReader() && hooks==11 && receiver && !installed.count(at(Counter)),
            "a bad Last Mission signature keeps the main-story reader");
        populate(0,"1","Kilika","00:09:01");
        check(focus(0)==L"Slot 1. Kilika. 00:09:01","main-story focus survives missing Last Mission hooks");
        put(at(ffx2Rva(Ffx2Only::LastMissionFlag)),std::uint8_t{1});
        check(focus(0).empty(),"Last Mission stays silent without its hooks");
        ++epoch;
    }
    setup();
    check(installFfx2SaveReader()&&hooks==14&&receiver,"all fourteen guarded sites install with worker");
    check(saveCounter(37).empty(),"the main story has no slot counter speech");

    // Same-generation reopen must invalidate cached slot facts.
    Event open{};open.epoch=epoch;invoke(Open,open,[]{});
    populate(0,"1","Zanarkand","Play time: 00:00:01");
    check(focus(0)==L"Slot 1. Zanarkand. Play time: 00:00:01","first populated UI index is accepted");
    populate(5,"17","Besaid","Play time: 01:23:45");
    queueAccepted=false;check(focus(5).empty(),"full capture queue leaves focus eligible for retry");queueAccepted=true;
    check(focus(5)==L"Slot 17. Besaid. Play time: 01:23:45","populated row speaks displayed slot and copied fields");
    check(focus(5).empty(),"same focused row is suppressed");
    populate(199,"200","Farplane","Play time: 99:59:59");
    check(focus(199)==L"Slot 200. Farplane. Play time: 99:59:59","last populated UI index is accepted with its separate displayed slot");
    populate(0,"0","Floating Ruins - Upper Tier","Play Time:  001:56:25");
    check(focus(0)==L"Autosave. Floating Ruins - Upper Tier. Play Time: 001:56:25",
        "Load row zero is the displayed Autosave row and repeated time spacing is collapsed");
    populate(6,"20","","Play time: 00:00:20");
    check(focus(6)==L"Slot 20. Play time: 00:00:20","valid empty location preserves slot and play time");
    put(at(ffx2Rva(Ffx2Only::StoryMode)),1u);
    check(focus(5).empty(),"other story mode stays silent");
    put(at(ffx2Rva(Ffx2Only::StoryMode)),0u);
    lastMissionRows(open);

    // Reopening/refreshing clears cached row metadata even when generation is unchanged.
    invoke(Open,open,[]{});check(focus(5).empty(),"reopened list cannot speak prior population");
    populate(5,"18","Kilika","Play time: 00:10:11");
    check(focus(5)==L"Slot 18. Kilika. Play time: 00:10:11","repopulated row speaks new copied fields");
    populate(199,"200","Farplane","Play time: 99:59:59");
    Event pendingFocus{};pendingFocus.epoch=epoch;pendingFocus.args[0]=199;invoke(Focus,pendingFocus,[]{});
    check(!packet.empty(),"pre-refresh row focus packet is actually queued");
    invoke(Refresh,open,[]{});spoken.clear();drain();
    check(spoken.empty()&&focus(5).empty(),"refresh cancels queued speech and clears populated metadata");

    const std::string malformed(128,'x');populate(5,"19",malformed.c_str(),"Play time: 00:00:19");
    check(focus(5).empty(),"unterminated replacement invalidates the previous row");
    const char invalidUtf8[]={'A',char(-61),0};populate(5,"19",invalidUtf8,"Play time: 00:00:19");
    check(focus(5).empty(),"invalid UTF-8 never degrades to a bare slot cue");
    populate(5,"19","Besaid","Play time: 00:00:19");
    check(focus(5)==L"Slot 19. Besaid. Play time: 00:00:19","row recovers after invalid replacements");

    // Native save mode's distinct UI row is not a file numbered zero.
    // The new row's UI-localized label must be spoken as supplied.
    bytes(at(0x9ef748),"New Save");
    Event newRow{};newRow.epoch=epoch;invoke(NewRow,newRow,[]{});
    check(focus(0)==L"New Save","new-save UI label is retained without fabricated slot/location/time");

    // Popup strings are copied from the verified static buffers and native choices.
    bytes(at(0x9eee68),"Save completed");
    bytes(at(0x9ef2a8),"Save the game?");
    bytes(at(0x9ef4a8),"Yes");bytes(at(0x9ef528),"No");
    Event result{};result.epoch=epoch;invoke(Result,result,[]{});drain();
    check(spoken.find(L"Save completed")!=std::wstring::npos,"result popup copies its UTF-8 buffer");
    check(focus(0)==L"New Save","same row reannounces after returning from a result popup");
    const std::string longResult(511,'s');bytes(at(0x9eee68),longResult.c_str());
    spoken.clear();invoke(Result,result,[]{});drain();
    check(spoken==std::wstring(511,L's'),"last terminated byte of the native result buffer is readable");
    spoken.clear();invoke(Result,result,[]{});check(!packet.empty(),"standard popup queued before hide");
    invoke(HideResult,result,[]{});drain();check(spoken.empty(),"dismissed standard popup cannot speak late");
    Event question{};question.epoch=epoch;question.args[0]=0x4d9;question.caller=at(0x11d806);invoke(Question,question,[]{});drain();
    check(spoken==L"Save the game? Yes. No. Selected: No",
        "question punctuation is preserved without inserting a second period before choices");
    check(spoken.find(L"Selected: No")!=std::wstring::npos,"overwrite question identifies its confirmed destructive-choice default");
    Event button{};button.epoch=epoch;
    spoken.clear();put(at(0x9eb3b8),1u);invoke(Button,button,[]{});drain();
    check(spoken==L"Yes","overwrite default is replaced by the verified selected label");
    spoken.clear();invoke(Button,button,[]{});drain();check(spoken.empty(),"duplicate button state is suppressed");
    put(at(0x9eb3b8),0u);invoke(Button,button,[]{});drain();
    check(spoken==L"No","moved native button cursor speaks its copied label");
    spoken.clear();invoke(Button,button,[]{});drain();check(spoken.empty(),"duplicate button state is suppressed");
    put(at(0x9eb3b8),1u);invoke(Button,button,[]{});drain();
    check(spoken==L"Yes","moving back to the other native choice speaks its copied label");
    Event close{};close.epoch=epoch;invoke(PopupClose,close,[]{});
    spoken.clear();put(at(0x9eb3b8),1u);invoke(Button,button,[]{});drain();
    check(spoken.empty(),"closed question ignores later button refresh callbacks");
    question.caller=at(0x11d829);spoken.clear();invoke(Question,question,[]{});drain();
    check(spoken.find(L"Selected: No")!=std::wstring::npos,"second confirmed overwrite return path defaults to No");
    invoke(PopupClose,close,[]{});
    question.caller=at(0x11d223);spoken.clear();invoke(Question,question,[]{});drain();
    check(spoken.find(L"Selected:")==std::wstring::npos,"same prompt ID from another caller has no assumed default");
    invoke(PopupClose,close,[]{});
    question.args[0]=0x4d8;spoken.clear();invoke(Question,question,[]{});drain();
    check(spoken.find(L"Selected:")==std::wstring::npos,"other questions do not assume a default choice");
    invoke(Question,question,[]{});invoke(PopupClose,close,[]{});spoken.clear();drain();
    check(spoken.empty(),"closed prompt cancels its queued question snapshot");
    populate(1,"2","Besaid","00:05:00");
    Event leaving{};leaving.epoch=epoch;leaving.args[0]=1;invoke(Focus,leaving,[]{});
    check(!packet.empty(),"focus queued before save frontend teardown");
    invoke(Destroy,leaving,[]{});spoken.clear();drain();
    check(spoken.empty()&&focus(1).empty(),"teardown cancels queued focus and retires slot metadata");
    populate(0,"3","Luca","00:06:00");
    ++epoch;check(focus(0).empty(),"retired generation cannot reannounce cached row");
}
}

int main() {
    check(fixtureImageBase!=0x400000,"relocation fixture uses a nonpreferred image base");
    using namespace ffx;
    nativeProfile=NativeProfile::Reference;
    check(!installFfx2SaveReader()&&!hooks&&!receiver,"reference profile installs no FFX-2 save reader");
    hookChecks();
    std::printf("FFX-2 Save/Load fixture: %d checks, %d failures.\n",checks,failures);
    return failures?1:0;
}
