// Owned FFX-2 area and elevator speech, with synthetic native memory.
#include "../events.hpp"
#include "../ffx2_atel.hpp"
#include "../ffx2_celsius_lift.hpp"
#include "../ffx2_location.hpp"
#include "../ffx2_nav.hpp"
#include "../profile.hpp"
#include "../settings.hpp"
#include "../speech_domains.hpp"
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using namespace ffx;
std::vector<uint8_t> image(0x1400000);
std::vector<std::wstring> spoken;
struct Packet {unsigned domain,epoch;std::wstring bytes;};
std::vector<Packet> pending;
std::array<speechq::DomainHandler,speechq::DomainLimit> receivers{};
unsigned epoch=1,checks=0;
bool native=true,indexed=true;
Handler sprite=nullptr;
constexpr unsigned Chunk=0x20000,Worker=0x24000,Stack=0x25000,Banks=0x26000,Text=0x27000;

uintptr_t at(unsigned offset) {return reinterpret_cast<uintptr_t>(image.data()+offset);}
template<class T> void put(unsigned offset,T value) {std::memcpy(image.data()+offset,&value,sizeof value);}
void expect(bool ok,const char* why) {
    ++checks;
    if(!ok) {std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}
}
void drain() {
    native=false;
    for(const auto& item:pending) {
        speechq::Header header{};header.generation=item.epoch;
        receivers[item.domain](header,item.bytes);
    }
    pending.clear();native=true;
}
void show(unsigned object) {
    put(Stack,1u);put(Stack+4,object);put(Stack+0x54,uint8_t{1});
    Event event{};event.epoch=epoch;event.args[0]=at(Worker);event.args[2]=at(Stack);
    sprite(event);
    expect(read<unsigned>(at(Stack))==1,"native argument is not consumed by the listener");
}
void setup() {
    using Key=Ffx2Only;
    nativeProfile=NativeProfile::Ffx2;
    put(Chunk,84310u);put(Chunk+0xc,0x100u);put(Chunk+0x34,uint16_t{56});
    std::memcpy(image.data()+Chunk+0x100,"hiku2900",9);
    put(Chunk+0x38+21*4,0x200u);put(Chunk+0x200,uint16_t{4});
    put(Worker,at(Chunk+0x200));put(Worker+4,at(Chunk));put(Worker+0x2e,uint16_t{21});
    put(ffx2Rva(Key::TextBanks),at(Banks));put(Banks+0x2c,at(Text));
    put(Text,uint16_t{214*4});
    const std::string glyphs=" .:,'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?-()/&";
    constexpr unsigned font=0x29000;
    put(ffx2Rva(Key::Charset),at(font));
    std::memcpy(image.data()+font,glyphs.data(),glyphs.size());
    for(unsigned i=0;i<118;++i) {image[font+glyphs.size()+2*i]=0xc3;image[font+glyphs.size()+2*i+1]=0xa9;}
    unsigned index=210,offset=214*4;
    for(const char* suffix:{"Deck","Bridge","Cabin","Engine Room"}) {
        const auto current=static_cast<uint16_t>(offset);
        put(Text+4*index,current);put(Text+4*index+2,current);++index;
        for(char c:std::string("Celsius - ")+suffix) image[Text+offset++]=static_cast<uint8_t>(0x30+glyphs.find(c));
        image[Text+offset++]=0;
    }
    put(ffx2Rva(Key::FieldSave)+0xe,uint16_t{211});
    const auto rva=ffx2Rva(Key::FieldShowSprite);
    std::memcpy(image.data()+rva,ffx2atel::ShowSpriteCode,sizeof ffx2atel::ShowSpriteCode);
}
}

namespace ffx {
uintptr_t address(unsigned rva){return at(rva);}
bool nativeGameThread(){return native;}
bool nativeReaderResourcesReady() noexcept{return true;}
bool gameFocused(){return true;}
unsigned generation(){return epoch;}
bool copy(uintptr_t from,void* out,std::size_t size) {
    expect(native,"preparation does not read native memory");
    if(from<at(0) || from-at(0)>image.size() || size>image.size()-(from-at(0))) return false;
    std::memcpy(out,reinterpret_cast<const void*>(from),size);
    return true;
}
std::wstring menuIndex(unsigned row,unsigned count) {
    return indexed?L", "+std::to_wstring(row+1)+L" of "+std::to_wstring(count):L"";
}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler fn,DomainReset){receivers[domain]=fn;}
bool captureDomain(unsigned domain,const void* data,unsigned size,const wchar_t*,unsigned,unsigned generation) {
    expect(native,"capture belongs to the native owner");
    const auto bytes=static_cast<const wchar_t*>(data);
    pending.push_back({domain,generation,{bytes,size/sizeof(wchar_t)}});
    return true;
}
bool emitOwned(std::wstring line,const Header&,const char*,bool,bool) {
    expect(!native,"speech belongs to preparation");
    spoken.push_back(std::move(line));
    return true;
}
}
}

int main() {
    using namespace ffx;
    setup();
    expect(celsius::readerMatches(),"verified sprite signature");
    const auto hook=celsius::readerHook();
    expect(hook.target==at(ffx2Rva(Ffx2Only::FieldShowSprite)) && hook.enter && !hook.leave,
        "the navigation group observes the sprite argument before native processing");
    sprite=hook.enter;
    celsius::registerReader();installFfx2Location();
    show(0);show(0x0b);drain();
    expect(spoken.empty(),"partially installed group stays inert");
    ffx2NavigationReady=true;
    show(0);show(0x0b);show(0x0b);show(0x0d);show(0x0c);show(0x0e);drain();
    expect(spoken==std::vector<std::wstring>{L"Deck, 1 of 4",L"Cabin, 2 of 4",L"Engine Room, 3 of 4",L"Cancel, 4 of 4"},
        "Bridge full menu and redraw");
    spoken.clear();indexed=false;
    show(0);show(0x0d);show(0x0c);show(0x0e);drain();
    expect(spoken==std::vector<std::wstring>{L"Cabin",L"Engine Room",L"Cancel"},"Bridge three-row menu");
    spoken.clear();
    show(0);show(0x0b);++epoch;drain();
    expect(spoken.empty(),"map invalidates queued elevator focus");
    put(Worker+0x2e,uint16_t{20});show(0);show(0x0b);drain();
    expect(spoken.empty(),"a different local does not own elevator focus");
    observeFfx2Location(epoch,182);observeFfx2Location(epoch,182);drain();
    expect(spoken==std::vector<std::wstring>{L"Celsius - Bridge"},"area name speaks once per observation");
    observeFfx2Location(epoch,182,true);drain();
    expect(spoken.size()==2 && spoken.back()==L"Celsius - Bridge","M repeats the current area");
    put(ffx2Rva(Ffx2Only::FieldSave)+0xd6,uint8_t{1});
    put(ffx2Rva(Ffx2Only::FieldSave)+0xd4,uint16_t{212});
    observeFfx2Location(epoch,193);suspendFfx2Location();drain();
    expect(spoken.size()==2,"withdrawal invalidates unspoken area");
    observeFfx2Location(epoch,193);drain();
    expect(spoken.size()==3 && spoken.back()==L"Celsius - Cabin","alternate area field reads after control returns");
    put(ffx2Rva(Ffx2Only::LastMissionFlag),uint8_t{1});
    put(Worker+0x2e,uint16_t{21});
    observeFfx2Location(epoch,193,true);show(0);show(0x0b);drain();
    expect(spoken.size()==3,"Last Mission keeps its own location and elevator ownership");
    std::printf("FFX-2 location and lift: %u checks passed\n",checks);
}
