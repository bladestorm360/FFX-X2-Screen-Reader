#include "../events.hpp"
#include "../copied_text.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <vector>

namespace ffx {
std::atomic<int> scene{11};
std::vector<uint8_t> memory(0xd2ca90+0x1000);
std::map<unsigned,std::pair<Handler,Handler>> hooks;
std::vector<CopiedTextPacket> accepted;
bool rejectNext=false;
uintptr_t address(unsigned rva) {return reinterpret_cast<uintptr_t>(memory.data()+rva);}
bool copy(uintptr_t source,void* destination,size_t length) {
    if(!source) return false;
    std::memcpy(destination,reinterpret_cast<const void*>(source),length);return true;
}
unsigned generation() {return 1;}
bool nativeGameThread() {return true;}
bool hook(unsigned rva,Handler enter,Handler leave) {hooks[rva]={enter,leave};return true;}
void resetSelectionDetail() {}
void retireArenaSpeech() {}
void prepareCopiedText(CopiedTextPacket& packet) {packet.epoch=generation();}
bool commitCopiedText(const CopiedTextPacket& packet) {
    if(rejectNext) {rejectNext=false;return false;}
    accepted.push_back(packet);return true;
}
void installMonsterArena();
}

namespace {
using namespace ffx;
void check(bool condition,const char* why) {
    if(!condition) {std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}
}
template<class T> void set(unsigned rva,T value) {std::memcpy(reinterpret_cast<void*>(address(rva)),&value,sizeof(value));}
struct Entry {uint8_t bytes[0x138]{};};
Entry focus,title;
uint8_t buffer[4096]{};
void call(unsigned rva,Event& event) {
    const auto listener=hooks.at(rva);
    if(listener.first) listener.first(event);
    if(listener.second) listener.second(event);
}
void font(Entry& entry,int id,const char* text) {
    std::memset(&entry,0,sizeof(entry));
    const auto shortId=static_cast<int16_t>(id);
    std::memcpy(entry.bytes+0x16,&shortId,sizeof(shortId));
    std::memset(buffer,0,sizeof(buffer));
    std::memcpy(buffer,text,std::strlen(text));
    Event e;e.rva=0x4e52b0;e.parentRva=0x36f960;e.epoch=generation();
    e.edi=reinterpret_cast<uintptr_t>(&entry);
    e.args[2]=reinterpret_cast<uintptr_t>(buffer);e.args[3]=100;e.args[4]=80;
    call(e.rva,e);
}
void draw(const std::function<void()>& parts) {
    Event e;e.rva=0x36f960;e.epoch=generation();
    const auto listener=hooks.at(e.rva);
    listener.first(e);parts();listener.second(e);
}
void initialize() {Event e;e.epoch=generation();call(0x375df0,e);}
void input(int result) {
    Event e;e.epoch=generation();e.args[0]=reinterpret_cast<uintptr_t>(&result);
    call(0x376220,e);
}
void titleOnly() {draw([] {font(title,12,"Monster Arena");});}
void rowOnly() {draw([] {font(focus,8,"Besaid");});}
void titleAndRow() {draw([] {font(title,12,"Monster Arena");font(focus,8,"Besaid");});}
}

int main() {
    using namespace ffx;
    installMonsterArena();
    set<int>(0x8416b0,8);set<uint16_t>(0xd2ca90+0xba,307);
    set<uintptr_t>(0xd2a084,reinterpret_cast<uintptr_t>(&focus));
    set<int>(0xd2a088,0);

    initialize();titleOnly();
    check(accepted.size()==1 && accepted.back().length[0] && accepted.back().interrupt,
        "title-only packet interrupts older speech");
    rowOnly();
    check(accepted.size()==2 && accepted.back().length[1] && !accepted.back().interrupt,
        "first row in a later frame queues behind the title");
    input(1);rowOnly();
    check(accepted.size()==3 && accepted.back().interrupt,"later navigation interrupts obsolete row speech");

    input(2);initialize();titleAndRow();
    check(accepted.size()==4 && accepted.back().length[0] && accepted.back().length[1] && accepted.back().interrupt,
        "title and row in one frame form one interrupting packet");
    input(1);rowOnly();
    check(accepted.size()==5 && accepted.back().interrupt,"same-frame opening does not queue later navigation");

    input(2);initialize();titleOnly();
    check(accepted.size()==6 && accepted.back().interrupt,"reopened title interrupts older speech");
    input(2);rowOnly();
    check(accepted.size()==6,"closing before first row discards pending speech");
    initialize();titleOnly();
    check(accepted.size()==7 && accepted.back().interrupt,"new title after close interrupts older speech");
    rejectNext=true;rowOnly();
    check(accepted.size()==7,"rejected row is not submitted");
    rowOnly();
    check(accepted.size()==8 && !accepted.back().interrupt,
        "rejected first row keeps queued continuation for retry");
    input(1);rowOnly();
    check(accepted.size()==9 && accepted.back().interrupt,"accepted first row consumes queued continuation");
    std::puts("PASS: Arena title and first-row interruption across frames, same frame, reopen, close, rejection and navigation.");
}
