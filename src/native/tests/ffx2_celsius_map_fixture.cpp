// Replay the pinned Mission Select event against synthetic native layer state.
#include "../events.hpp"
#include "../ffx2_celsius_map.hpp"
#include "../mod_state.hpp"
#include "../ffx2_dialogue_text.hpp"
#include "../ffx2_table_text.hpp"
#include "../profile.hpp"
#include "../settings.hpp"
#include "../speech_domains.hpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <map>

namespace {
using namespace ffx;
using ffx2menu::EnglishCharsetBytes;
std::map<uintptr_t,std::vector<uint8_t>> memory;
std::map<uintptr_t,std::pair<Handler,Handler>> installed;
speechq::DomainHandler prepare=nullptr;
struct Packet {speechq::Header header{};std::wstring data;};
Packet packet;
std::wstring spoken;
unsigned epoch=1,checks=0,failures=0,reject=0,attaches=0;
bool native=true,indexed=false,interrupted=false;

void check(bool condition,const char* description) {
    ++checks;
    if(!condition) {++failures;std::fprintf(stderr,"FAIL: %s\n",description);}
}
uintptr_t at(Ffx2Only key) {return address(ffx2Rva(key));}
template<class T> void put(uintptr_t where,T value) {
    auto& bytes=memory[where];bytes.resize(sizeof value);
    std::memcpy(bytes.data(),&value,sizeof value);
}
void drain() {
    native=false;
    if(prepare && !packet.data.empty()) prepare(packet.header,packet.data);
    packet={};
    native=true;
}
#include "ffx2_celsius_map_checks.inc"

void signatures() {
    for(const auto rva:{0x335340u,0x3350a0u,0x313a30u,0x32a970u}) {
        auto& bytes=memory[address(rva)];
        bytes[0]^=1;
        check(!celsius::installMap() && installed.empty() && !prepare,"all signatures are checked before attaching");
        bytes[0]^=1;
    }
    reject=3;
    check(!celsius::installMap() && installed.empty() && !prepare,"failed attachment withdraws the group");
    reject=0;
    check(celsius::installMap() && installed.size()==4 && prepare,"map hook group installed");
}
}

namespace ffx {
uintptr_t address(unsigned rva){return 0x400000+(rva==0x46fed0?0x32a970:rva);}
unsigned generation(){return epoch;}
bool nativeGameThread(){return native;}
bool nativeReaderResourcesReady() noexcept{return true;}
bool gameFocused(){return true;}
bool copy(uintptr_t from,void* out,std::size_t size) {
    if(!native) {check(false,"preparation cannot read native memory");return false;}
    auto upper=memory.upper_bound(from);
    while(upper!=memory.begin()) {
        const auto& [base,bytes]=*--upper;
        if(from-base<=bytes.size() && size<=bytes.size()-(from-base)) {
            std::memcpy(out,bytes.data()+(from-base),size);return true;
        }
    }
    return false;
}
void setSetting(Setting, int value){indexed=value!=0;}
std::wstring menuIndex(unsigned row,unsigned count) {
    return indexed?L", "+std::to_wstring(row+1)+L" of "+std::to_wstring(count):L"";
}
bool attachHook(const HookRequest& hook,HookListener& listener) {
    if(reject && ++attaches==reject) return false;
    installed[hook.target]={hook.enter,hook.leave};listener.target=hook.target;
    return true;
}
bool withdrawHook(HookListener listener) {return installed.erase(listener.target)==1;}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset) {
    check(domain==28,"Mission Select uses its own domain");prepare=fn;
}
bool captureDomain(unsigned domain,const void* data,unsigned size,const wchar_t*,unsigned,unsigned generation) {
    check(native && domain==28,"capture belongs to the native owner");
    packet.header={};packet.header.generation=generation;
    packet.data.resize(size/sizeof(wchar_t));
    std::memcpy(packet.data.data(),data,size);
    return true;
}
bool emitOwned(std::wstring line,const Header&,const char*,bool,bool interrupt) {
    check(!native,"speech belongs to preparation");
    spoken=std::move(line);interrupted=interrupt;
    return true;
}
}
}

int main(int argc,char** argv) {
    ffx::nativeProfile=ffx::NativeProfile::Ffx2;
    put(at(ffx::Ffx2Only::LastMissionFlag),uint8_t{0});
    put(at(ffx::Ffx2Only::StoryMode),0u);
    if(!mapData(argc==2?argv[1]:nullptr)) {std::puts("Mission Select replay data unavailable");return 1;}
    signatures();
    if(!failures) mapChecks();
    std::printf("Mission Select fixture: %u checks, %u failures\n",checks,failures);
    return failures?1:0;
}
