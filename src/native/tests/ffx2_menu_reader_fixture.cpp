#include "../ffx2_focus_image.hpp"
// Synthetic memory boundary: exercise the actual hook and preparation receiver.
#include "../x2_boot.hpp"
#include "../events.hpp"
#include "../profile.hpp"
#include "../speech_domains.hpp"
#include "../settings.hpp"
#include "ffx2_focus_output.hpp"
#include <cstdio>
#include <cstring>
#include <map>

namespace {
using ffx::ffx2menu::FocusCode;
int checks=0,failures=0;
bool nativeOwner=true,queueAccepted=true;
unsigned nativeOutputs=0,epoch=7;
ffx::Handler enter=nullptr,leave=nullptr,help=nullptr,visibility=nullptr;
ffx::speechq::DomainHandler receiver=nullptr;
ffx::speechq::Header anchor{};
std::wstring packet,spoken;
std::map<uintptr_t,std::vector<unsigned char>> memory;
void putSignature(uintptr_t at,FocusCode code) {
    auto& bytes=memory[at];
    bytes.resize(ffx::ffx2menu::focusSignature(code).size);
    for(unsigned i=0;i<bytes.size();++i) bytes[i]=ffx::ffx2menu::fixtureCodeByte(code,i);
}
void check(bool ok,const char* name) {++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}}
template<class T> void put(uintptr_t at,T value) {
    auto& bytes=memory[at];bytes.resize(sizeof value);std::memcpy(bytes.data(),&value,sizeof value);
}
void global(ffx::Ffx2Only key,unsigned value) {put(0x400000+ffx::ffx2Rva(key),value);}
void move(unsigned from,unsigned to) {
    ffx::Event e;e.epoch=epoch;e.args[0]=0x500000;
    global(ffx::Ffx2Only::TopMenuCursor,from);enter(e);
    global(ffx::Ffx2Only::TopMenuCursor,to);leave(e);
}
void drain() {
    nativeOwner=false;
    if(receiver && !packet.empty()) receiver(anchor,packet);
    packet.clear();nativeOwner=true;
}
void overlayChecks() {
    using namespace ffx;
    constexpr uintptr_t menu=0x810000,home=0xd2a408,alternate=0xd2a520;
    check(help && visibility,"Escape help and visibility use verified X-2 callbacks");
    if(!help || !visibility) return;
    put(0xdd10d0,menu);
    Event e;e.epoch=epoch;e.ecx=menu;
    const auto show=[&](bool visible) {
        put(menu+0x70,static_cast<uint8_t>(visible));
        e.rva=ffx2HookId(0x52aa00);e.args[0]=visible;spoken.clear();visibility(e);
    };
    const auto focus=[&](uintptr_t entry) {
        e.rva=ffx2HookId(0xa5270);spoken.clear();e.args[0]=entry;help(e);
    };
    for(unsigned i=0;i<5;++i) {
        const uint32_t row[]={0x4fc+2*i,1+(i<<16)};
        put(home+8*i,row[0]);put(home+8*i+4,row[1]);
        put(alternate+8*i,row[0]);put(alternate+8*i+4,row[1]);
    }
    show(false);focus(home);drain();check(spoken.empty(),"hidden Escape help stays silent");
    show(true);focus(home);drain();check(spoken==L"Resume","first confirmed Escape row");
    focus(home);drain();check(spoken.empty(),"duplicate help refresh is silent");
    focus(home+8);drain();check(spoken==L"System settings","Down follows native selection");
    focus(home);drain();check(spoken==L"Resume","Up returns to Resume");
    focus(home+16);focus(home+24);drain();check(spoken==L"Change parameters","rapid focus retains latest selection");
    focus(home+40);drain();check(spoken.empty(),"subpage entry cannot alias a home item");
    focus(alternate+16);drain();check(spoken==L"Special features","second home table retains focus");
    focus(alternate+32);drain();check(spoken==L"Quit","Quit focus alone never selects it");
    put(home,0x501u);focus(home);drain();check(spoken.empty(),"wrong help id is not a valid row");
    put(home,0x4fcu);queueAccepted=false;focus(home);queueAccepted=true;focus(home);drain();
    check(spoken==L"Resume","rejected capture does not consume the next help event");
    focus(home+8);const auto pending=packet;
    show(false);drain();check(spoken==L"System menu closed","Resume and Escape close on native hide");
    spoken.clear();packet=pending;drain();check(spoken.empty(),"closed overlay retires a pending row");
    show(false);drain();check(spoken.empty(),"no second close line");
    show(true);focus(home);drain();check(spoken==L"Resume","reopen on the same row");
    show(false);drain();
    global(Ffx2Only::LastMissionFlag,1);
    show(true);focus(home+8);drain();check(spoken==L"System settings","Last Mission Escape menu reads its rows");
    show(false);drain();check(spoken==L"System menu closed","Last Mission Escape menu close");
    global(Ffx2Only::LastMissionFlag,0);global(Ffx2Only::StoryMode,1);
    show(true);focus(home);drain();check(spoken.empty(),"non-story, non-Last Mission Escape stays silent");
    show(false);drain();global(Ffx2Only::StoryMode,0);
}
}
namespace ffx {
uintptr_t address(unsigned rva) {return 0x400000+rva;}
unsigned generation(){return epoch;}
bool copy(uintptr_t source,void* out,size_t count) {
    check(nativeOwner,"worker never reads game memory");
    for(const auto& entry:memory) if(source>=entry.first && source-entry.first<=entry.second.size() &&
        count<=entry.second.size()-(source-entry.first)) {
        std::memcpy(out,entry.second.data()+source-entry.first,count);return true;
    }
    return false;
}
bool nativeGameThread(){return nativeOwner;}
bool hookAddress(uintptr_t target,unsigned,Handler before,Handler after) {
    if(target==address(0xa5270)) help=after;
    else if(target==address(0x52aa00)) visibility=after;
    else {enter=before;leave=after;}
    return true;
}
bool outputAt(const std::wstring&,bool,const char*,unsigned){++nativeOutputs;return true;}
void formatLogCapture(LogCapture&,char*,size_t){}
namespace speechq {
void registerDomain(unsigned,DomainHandler fn,DomainReset){receiver=fn;}
bool captureDomain(unsigned,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current) {
    check(nativeOwner,"snapshot enqueued by native owner");
    if(!queueAccepted)return false;
    packet.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));anchor.generation=current;return true;
}
bool emitOwned(std::wstring text,const Header& header,const char*,bool,bool) {
    if(header.ticketSource && header.ticketSource->load()!=header.ticket) return false;
    check(!nativeOwner,"speech assembled on preparation worker");spoken=std::move(text);return true;
}
}
}
int main() {
    using namespace ffx;
    nativeProfile=NativeProfile::Reference;
    check(!installFfx2TopMenu() && !enter && !receiver,"FFX profile installs no FFX-2 reader or worker");
    nativeProfile=NativeProfile::Ffx2;
    putSignature(address(ffx2Rva(Ffx2Only::TopMenuUpdate)),FocusCode::TopMenuUpdate);
    global(Ffx2Only::TopMenuCount,2);global(Ffx2Only::StoryMode,0);
    global(Ffx2Only::LastMissionFlag,0);
    std::vector<unsigned> entries(24);entries[2]=9;
    auto& rows=memory[address(ffx2Rva(Ffx2Only::TopMenuItems))];rows.resize(entries.size()*4);
    std::memcpy(rows.data(),entries.data(),rows.size());put(0x50001c,5u);
    global(Ffx2Only::Charset,0x600000);global(Ffx2Only::HelpText,0x610000);
    // The pinned archive's English table is exactly 310 bytes. A capture may
    // not rely on adjacent mapped storage beyond that file's known extent.
    // Synthetic 74 ASCII plus 118 two-byte glyphs: 192 code points in 310
    // bytes, matching the measured shape without retaining the game's table.
    memory[0x600000]=std::vector<unsigned char>(74,'x');
    for(unsigned i=0;i<118;++i) {memory[0x600000].push_back(0xc3);memory[0x600000].push_back(0xa9);}
    memory[0x600000][0]='A';
    memory[0x610000]={0x30,0};
    putSignature(address(0xa5270),FocusCode::SystemHelp);
    putSignature(address(0x52aa00),FocusCode::SystemVisibility);
    check(installFfx2TopMenu(),"verified prologue installs hook");
    check(receiver!=nullptr,"bootstrap registers preparation receiver");
    check(!setting(Setting::AutoDetail),"shared Autodetail defaults to Off");
    move(0,0);setSetting(Setting::AutoDetail,1);drain();
    check(spoken==L"Items" && speechq::repeatLine==L"Items. A","first focus keeps the captured preference and full repeat");
    spoken.clear();move(0,0);drain();check(spoken.empty(),"steady focus is not repeated");
    {
        Event e;e.epoch=epoch;e.args[0]=0x500000;
        global(Ffx2Only::TopMenuCursor,0);put(0x50001c,4u);enter(e);
        put(0x50001c,5u);leave(e);drain();
        check(spoken==L"Items. A","opening top menu reads unchanged first focus");
        spoken.clear();e.arrival=true;enter(e);leave(e);drain();
        check(spoken==L"Items. A","resume reads the active top row once");
        spoken.clear();move(0,0);drain();check(spoken.empty(),"idle after resume stays silent");
    }
    {
        Event e;e.epoch=epoch;e.args[0]=0x500000;
        enter(e);put(0x50001c,6u);leave(e);drain();
        check(spoken.empty(),"entering character selection does not close the menu");
        put(0x50001c,5u);move(0,0);drain();spoken.clear();
        enter(e);put(0x50001c,0x16u);leave(e);drain();
        check(spoken==L"Main menu closed","native top-level cancel announces close");
        spoken.clear();enter(e);put(0x50001c,0x17u);leave(e);drain();
        check(spoken.empty(),"close animation never repeats the announcement");
        put(0x50001c,5u);move(0,0);drain();
        check(spoken==L"Items. A","opening after cancel reads the unchanged row");
    }
    move(0,1);
    check(nativeOutputs==0,"hook does not decode or emit speech");
    check(!packet.empty(),"hook captures owned charset and help");
    // Releasing/reusing both source buffers cannot change a queued observation.
    memory[0x600000][0]='B';memory[0x610000][0]=0x31;
    drain();check(spoken==L"Config. A","worker uses original snapshot after native memory changes");
    memory[0x610000][0]=0x30;move(1,0);drain();
    check(spoken==L"Items. B","same-address table reload does not reuse a stale charset cache");
    memory[0x610000]={0x06,0,0x30,0};move(0,1);drain();
    check(spoken==L"Config. B","NUL control parameter does not terminate the help snapshot");
    memory[0x610000]={0xef,0};move(1,0);drain();
    check(spoken==L"Items. \x00e9","last multibyte glyph fits the exact charset extent");
    memory[0x610000].assign(256,0x30);move(0,1);drain();
    check(spoken==L"Config","unterminated help is not spoken as a truncated string");
    memory[0x610000]={0x30,0};
    spoken.clear();move(1,1);drain();check(spoken.empty(),"idle cursor stays silent");
    move(1,0);
    const auto stale=packet;
    move(0,1);drain();check(spoken==L"Config. B","later main-menu focus wins");
    spoken.clear();packet=stale;drain();check(spoken.empty(),"superseded main-menu focus stays silent");
    global(Ffx2Only::LastMissionFlag,1);move(0,1);drain();
    check(spoken.empty(),"Last Mission with story mode zero cannot announce the main menu");
    global(Ffx2Only::LastMissionFlag,0);
    global(Ffx2Only::StoryMode,1);move(0,1);drain();check(spoken.empty(),"non-story mode stays silent");
    global(Ffx2Only::StoryMode,0);put(0x50001c,6u);move(0,1);drain();
    check(spoken.empty(),"other module phases stay silent");put(0x50001c,5u);
    global(Ffx2Only::Charset,0);move(0,1);drain();check(spoken==L"Config","missing charset retains label only");
    global(Ffx2Only::Charset,0x600000);memory[0x600000].assign(1024,0);
    move(1,0);drain();check(spoken==L"Items","malformed or unloaded table retains label only");
    memory[0x600000].assign(310,'x');memory[0x600000][96]=0xff;
    move(0,1);drain();check(spoken==L"Config","malformed file after a valid prefix is not mistaken for loader padding");
    spoken.clear();queueAccepted=false;move(1,0);drain();check(spoken.empty(),"queue pressure drops without native fallback");
    queueAccepted=true;move(0,0);drain();check(spoken==L"Items","unchanged focus retries after rejected capture");
    spoken.clear();move(0,1);++epoch;drain();check(spoken.empty(),"retired observation stays silent");
    move(1,1);drain();check(spoken==L"Config","new generation reads unchanged top row");
    overlayChecks();
    std::printf("FFX-2 reader fixture: %d checks, %d failures.\n",checks,failures);
    return failures?1:0;
}
