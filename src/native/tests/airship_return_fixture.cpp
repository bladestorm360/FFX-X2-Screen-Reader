// Asset-free return-path check. The original image/texture replay remains in
// airship_destinations_followups.inc; this host exercises the same owner code.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <vector>
#include "../airship_destinations.cpp"

namespace ffx {
namespace {
uint8_t* memory=nullptr;
constexpr size_t MemorySize=0x2600000;
struct Pending {speechq::Header header;std::wstring bytes;};
std::deque<Pending> pending;
speechq::DomainHandler domainReceiver=nullptr;
std::vector<std::pair<std::wstring,bool>> said;
}
std::atomic<int> scene{0};
uintptr_t address(unsigned rva) {return reinterpret_cast<uintptr_t>(memory+rva);}
bool copy(uintptr_t source,void* destination,size_t length) {
    const auto begin=reinterpret_cast<uintptr_t>(memory);
    if(!source || source<begin || length>MemorySize || source-begin>MemorySize-length) return false;
    std::memcpy(destination,reinterpret_cast<const void*>(source),length);return true;
}
unsigned generation() {return 1;}
bool nativeGameThread() {return true;}
bool gameFocused() {return true;}
bool inBattle() {return false;}
bool modMenuActive() {return false;}
bool utilityConsoleActive() {return false;}
bool hook(unsigned,Handler,Handler) {return true;}
bool readyAtelIdentity(uintptr_t,AtelIdentity&) {return false;}
bool readyAtelWorkerHeader(uintptr_t,unsigned,unsigned&) {return false;}
bool readyAtelDeclarationAt(uintptr_t,unsigned,unsigned,unsigned&,unsigned&) {return false;}
std::wstring menuIndex(unsigned,unsigned) {return {};}
namespace speechq {
void registerDomain(unsigned,DomainHandler receive,DomainReset) {domainReceiver=receive;}
bool captureDomain(unsigned,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned) {
    Header header{};header.generation=generation();header.context=SpeechEnabled;
    std::wstring owned(bytes/sizeof(wchar_t),L'\0');
    std::memcpy(owned.data(),data,bytes);pending.push_back({header,std::move(owned)});return true;
}
bool emitOwned(std::wstring text,const Header&,const char*,bool,bool interrupt) {
    said.emplace_back(std::move(text),interrupt);return true;
}
}
}
namespace {
void check(bool good,const char* reason) {
    if(!good) {std::fprintf(stderr,"FAIL: %s\n",reason);std::exit(1);}
}
template<class T> void set(unsigned rva,T value) {std::memcpy(reinterpret_cast<void*>(ffx::address(rva)),&value,sizeof(value));}
void event(void(*listener)(ffx::Event&),unsigned rva,unsigned layer) {
    ffx::Event e;e.rva=rva;e.epoch=ffx::generation();e.args[0]=layer;listener(e);
}
void drain() {
    while(!ffx::pending.empty()) {
        auto item=std::move(ffx::pending.front());ffx::pending.pop_front();
        ffx::domainReceiver(item.header,item.bytes);
    }
}
}
int main() {
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    ffx::memory=static_cast<uint8_t*>(VirtualAlloc(nullptr,ffx::MemorySize,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));
    check(ffx::memory!=nullptr,"fixture memory allocation");
    const uint8_t languageStub[]={0xb8,1,0,0,0,0xc3};
    std::memcpy(reinterpret_cast<void*>(ffx::address(0x241290)),languageStub,sizeof(languageStub));
    constexpr unsigned root=0x10000,graphic=0x10100,table=0x10200,layers=0x11000;
    constexpr unsigned promptWindow=0x12000,promptText=0x12100,otherText=0x12200;
    set<int>(0xf30804,382);
    set<uintptr_t>(0x153bf80,ffx::address(root));set<uintptr_t>(root,ffx::address(graphic));
    set<uintptr_t>(graphic+8,ffx::address(table));set<unsigned>(table+4,48);
    set<uintptr_t>(table+8,ffx::address(layers));
    set<uintptr_t>(0x14676b0+4,ffx::address(promptWindow));
    set<uintptr_t>(promptWindow+0x94,ffx::address(promptText));
    for(unsigned i=0;i<48;++i) set<unsigned>(layers+i*0xc0,1);
    set<unsigned>(layers+10*0xc0,0);set<unsigned>(layers+26*0xc0,0);
    set<unsigned>(layers+12*0xc0,0);set<int>(layers+26*0xc0+0x10,102);
    set<uint16_t>(layers+12*0xc0+0x96,3);
    ffx::installAirshipDestinations();
    event(ffx::observed,0x51a830,26);drain();
    check(ffx::said.size()==1 && ffx::said.back().first==L"Kilika Port" && !ffx::said.back().second,
          "initial focused destination queues after prompt");
    set<unsigned>(layers+29*0xc0,0);event(ffx::observed,0x51a830,29);
    set<uint16_t>(layers+29*0xc0+0x96,1);
    ffx::confirmation.option=1; // Accepted No texture; original setter is covered by the replay fixture.
    set<unsigned>(layers+29*0xc0,1);event(ffx::hidden,0x51a7c0,29);
    event(ffx::observed,0x51ab30,26);drain();
    check(ffx::said.size()==1,"cursor events before the returned prompt cannot speak early");
    set<uintptr_t>(promptWindow+0x94,ffx::address(otherText));
    ffx::airshipDestinationPromptAccepted(1);drain();
    check(ffx::said.size()==1,"another accepted slot-1 page cannot release the pending return");
    set<uintptr_t>(promptWindow+0x94,ffx::address(promptText));
    ffx::airshipDestinationPromptAccepted(1);drain();
    check(ffx::said.size()==2 && ffx::said.back().first==L"Kilika Port" && !ffx::said.back().second,
          "accepted return prompt queues one copy of the same focused destination");
    ffx::airshipDestinationPromptAccepted(1);event(ffx::hidden,0x51a7c0,29);drain();
    check(ffx::said.size()==2,"duplicate prompt and hide cannot repeat the row");
    set<int>(layers+26*0xc0+0x10,120);set<unsigned>(layers+13*0xc0,0);
    set<uint16_t>(layers+13*0xc0+0x96,4);event(ffx::observed,0x51ab30,26);drain();
    check(ffx::said.size()==3 && ffx::said.back().first==L"Luca" && ffx::said.back().second,
          "later destination movement interrupts normally");
    ffx::resetAirshipDestinations();
    set<int>(layers+26*0xc0+0x10,102);event(ffx::observed,0x51a830,26);drain();
    set<unsigned>(layers+26*0xc0,1);event(ffx::hidden,0x51a7c0,26);
    set<unsigned>(layers+10*0xc0,1);event(ffx::hidden,0x51a7c0,10);
    set<unsigned>(layers+12*0xc0,1);event(ffx::hidden,0x51a7c0,12);
    set<unsigned>(layers+29*0xc0,0);event(ffx::observed,0x51a830,29);
    set<uint16_t>(layers+29*0xc0+0x96,1);
    set<unsigned>(layers+29*0xc0,1);event(ffx::hidden,0x51a7c0,29);
    set<unsigned>(layers+10*0xc0,0);set<unsigned>(layers+12*0xc0,0);
    set<unsigned>(layers+26*0xc0,0);
    const auto hiddenListBefore=ffx::said.size();
    event(ffx::observed,0x51a830,26);drain();
    check(ffx::said.size()==hiddenListBefore,"returning old focus stays silent after native list hide");
    ffx::airshipDestinationPromptAccepted(1);drain();
    check(ffx::said.size()==hiddenListBefore+1 && ffx::said.back().first==L"Kilika Port" &&
          !ffx::said.back().second,"return prompt rereads focus after native list and cursor hide");
    ffx::resetAirshipDestinations();
    set<int>(layers+26*0xc0+0x10,102);event(ffx::observed,0x51a830,26);drain();
    set<unsigned>(layers+29*0xc0,0);event(ffx::observed,0x51a830,29);
    set<uint16_t>(layers+29*0xc0+0x96,1);
    set<unsigned>(layers+29*0xc0,1);event(ffx::hidden,0x51a7c0,29);
    const auto noPromptBefore=ffx::said.size();
    set<int>(layers+26*0xc0+0x10,120);event(ffx::observed,0x51ab30,26);drain();
    check(ffx::said.size()==noPromptBefore+1 && ffx::said.back().first==L"Luca" && ffx::said.back().second,
          "a different row speaks when the return prompt never commits");
    ffx::resetAirshipDestinations();
    set<int>(layers+26*0xc0+0x10,102);event(ffx::observed,0x51a830,26);drain();
    set<unsigned>(layers+29*0xc0,0);event(ffx::observed,0x51a830,29);
    const auto earlyPromptBefore=ffx::said.size();
    ffx::airshipDestinationPromptAccepted(1); // The TK page can commit before layer 29 hides.
    set<uint16_t>(layers+29*0xc0+0x96,1);
    set<unsigned>(layers+29*0xc0,1);event(ffx::hidden,0x51a7c0,29);
    drain();
    check(ffx::said.size()==earlyPromptBefore+1 && ffx::said.back().first==L"Kilika Port" && !ffx::said.back().second,
          "early return prompt survives confirmation hide for unchanged focus");
    set<int>(layers+26*0xc0+0x10,120);event(ffx::observed,0x51ab30,26);drain();
    check(ffx::said.size()==earlyPromptBefore+2 && ffx::said.back().first==L"Luca" && ffx::said.back().second,
          "a different row speaks when the prompt committed before hide");
    const auto before=ffx::said.size();
    ffx::resetAirshipDestinations();
    set<int>(layers+26*0xc0+0x10,102);event(ffx::observed,0x51a830,26);drain();
    set<unsigned>(layers+29*0xc0,0);event(ffx::observed,0x51a830,29);
    set<uint16_t>(layers+29*0xc0+0x96,0);
    ffx::confirmation.option=0;set<unsigned>(layers+29*0xc0,1);event(ffx::hidden,0x51a7c0,29);
    set<int>(0xf30804,381);ffx::airshipDestinationPromptAccepted(1);drain();
    check(ffx::said.size()==before+1,"Yes and map departure do not reenter the destination list");
    set<int>(0xf30804,382);
    ffx::resetAirshipDestinations();event(ffx::observed,0x51a830,26);drain();
    set<unsigned>(layers+29*0xc0,0);event(ffx::observed,0x51a830,29);
    set<uint16_t>(layers+29*0xc0+0x96,1);
    ffx::confirmation.option=1;set<unsigned>(layers+29*0xc0,1);event(ffx::hidden,0x51a7c0,29);
    const auto resetBefore=ffx::said.size();ffx::airshipDestinationPromptAccepted(0);drain();
    check(ffx::said.size()==resetBefore,"another TK slot cannot release the pending return");
    ffx::airshipDestinationPromptAccepted(1);ffx::resetAirshipDestinations();drain();
    check(ffx::said.size()==resetBefore,"reset retires a queued return row");
    event(ffx::observed,0x51a830,26);drain();
    set<unsigned>(layers+29*0xc0,0);event(ffx::observed,0x51a830,29);
    set<uint16_t>(layers+29*0xc0+0x96,1);
    ffx::confirmation.option=1;set<unsigned>(layers+29*0xc0,1);event(ffx::hidden,0x51a7c0,29);
    set<unsigned>(layers+26*0xc0,1);event(ffx::hidden,0x51a7c0,26);
    const auto closedBefore=ffx::said.size();ffx::airshipDestinationPromptAccepted(1);drain();
    check(ffx::said.size()==closedBefore,"closing the cursor rejects the pending return");
    set<unsigned>(layers+26*0xc0,0);ffx::resetAirshipDestinations();
    event(ffx::observed,0x51a830,26);drain();
    set<unsigned>(layers+29*0xc0,0);event(ffx::observed,0x51a830,29);
    set<uint16_t>(layers+29*0xc0+0x96,1);
    ffx::confirmation.option=0; // Last queued choice can lag the accepted native texture.
    set<unsigned>(layers+29*0xc0,1);event(ffx::hidden,0x51a7c0,29);
    const auto lateNoBefore=ffx::said.size();ffx::airshipDestinationPromptAccepted(1);drain();
    check(ffx::said.size()==lateNoBefore+1 && ffx::said.back().first==L"Kilika Port",
          "native No texture reenters even when queued choice speech is stale");
    ffx::resetAirshipDestinations();event(ffx::observed,0x51a830,26);drain();
    set<unsigned>(layers+29*0xc0,0);event(ffx::observed,0x51a830,29);
    set<uint16_t>(layers+29*0xc0+0x96,0);
    ffx::confirmation.option=1;
    set<unsigned>(layers+29*0xc0,1);event(ffx::hidden,0x51a7c0,29);
    const auto lateYesBefore=ffx::said.size();ffx::airshipDestinationPromptAccepted(1);drain();
    check(ffx::said.size()==lateYesBefore,"native Yes texture cannot reenter on stale queued No");
    VirtualFree(ffx::memory,0,MEM_RELEASE);
    std::puts("PASS: airship No return, duplicate events, movement, stale choice speech, Yes/map departure, reset and close retirement.");
}
