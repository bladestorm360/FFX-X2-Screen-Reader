#include "ffx2_location.hpp"
#include "ffx2_nav.hpp"
#include "ffx2_table_text.hpp"
#include "x2_boot.hpp"
#include "events.hpp"
#include "speech_domains.hpp"
#include "runtime.hpp"
#include "profile.hpp"
#include <array>
#include <atomic>
#include <cstring>

namespace ffx {
#if FFX2_SUPPORT
namespace {
constexpr unsigned EncodedCapacity=256;
constexpr unsigned NoArea=0xffffffffu;

struct LocationSnapshot {
    std::array<std::uint8_t,EncodedCapacity> text{};
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    bool island=false;
    unsigned textBytes=0,charsetBytes=0,epoch=0,room=0,area=NoArea,serial=0;
};
struct Observation {
    unsigned epoch=0,room=0,area=NoArea,serial=0;
    bool set=false;
};
Observation latest;
Observation submitted;
std::atomic<unsigned> latestSerial{0};
std::atomic<unsigned> spokenSerial{0};

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}

unsigned currentArea() {
    const auto save=ffx2Address(Ffx2Only::FieldSave);
    std::uint8_t alternate=0;
    if(!copy(save+0xd6,&alternate,sizeof alternate)) return 0xffffu;
    std::uint16_t area=0xffffu;
    const auto offset=alternate?0xd4u:0x0eu;
    return copy(save+offset,&area,sizeof area)?area:0xffffu;
}

bool captureLocation(LocationSnapshot& snapshot,unsigned epoch,unsigned room,unsigned area,bool island) {
    snapshot={};
    snapshot.epoch=epoch;snapshot.room=room;snapshot.area=area;snapshot.island=island;
    if(island) return true;
    snapshot.textBytes=captureFfx2AreaText(area,snapshot.text.data(),static_cast<unsigned>(snapshot.text.size()));
    if(!snapshot.textBytes) return false;
    snapshot.charsetBytes=captureFfx2Charset(snapshot.charset);
    return snapshot.charsetBytes!=0;
}

void prepareLocation(const speechq::Header& header,const std::wstring& owned) {
    LocationSnapshot snapshot;
    if(!speechq::ownedSnapshot(header,owned,snapshot)) return;
    if(snapshot.textBytes>snapshot.text.size() || snapshot.charsetBytes>snapshot.charset.size() ||
        snapshot.serial!=latestSerial.load(std::memory_order_acquire)) return;
    ffx2text::Charset charset;
    if(!snapshot.island && !parseFfx2Charset(snapshot.charset,snapshot.charsetBytes,charset)) return;
    const auto area=snapshot.island?L"Iutycyr Tower":
        ffx2text::menuLine(ffx2text::decode(snapshot.text.data(),snapshot.textBytes,charset));
    if(!area.empty() && header.generation==generation() &&
        snapshot.serial==latestSerial.load(std::memory_order_acquire) &&
        speechq::emitOwned(area,header,"ffx2-location",false,false))
        spokenSerial.store(snapshot.serial,std::memory_order_release);
}
}

void installFfx2Location() {
    if(nativeProfile==NativeProfile::Ffx2)
        speechq::registerDomain(speechq::Ffx2LocationDomain,prepareLocation,nullptr);
}
void suspendFfx2Location() {
    if(!nativeGameThread() || !submitted.set || submitted.serial!=latest.serial ||
       spokenSerial.load(std::memory_order_acquire)==latest.serial) return;
    latest.serial=latestSerial.fetch_add(1,std::memory_order_acq_rel)+1;
    submitted.set=false;
}

void observeFfx2Location(unsigned epoch,unsigned room,bool repeat,bool island) {
    if(nativeProfile!=NativeProfile::Ffx2 || !nativeGameThread() || epoch!=generation() ||
       !(island?ffx2LastMission():ffx2MainStory())) return;
    const auto area=island?0u:currentArea();
    if(repeat || !latest.set || latest.epoch!=epoch || latest.room!=room || latest.area!=area) {
        latest={epoch,room,area,latestSerial.fetch_add(1,std::memory_order_acq_rel)+1,true};
    }
    if(area==0xffffu) return;
    if(!repeat && submitted.set && submitted.epoch==epoch && submitted.room==room && submitted.area==area &&
        submitted.serial==latest.serial) return;
    LocationSnapshot snapshot;
    if(!captureLocation(snapshot,epoch,room,area,island)) {
        if(repeat && submitted.set && submitted.epoch==epoch && submitted.room==room && submitted.area==area)
            submitted.set=false;
        return;
    }
    snapshot.serial=latest.serial;
    if(speechq::captureDomain(speechq::Ffx2LocationDomain,snapshot,epoch))
        submitted={epoch,room,area,latest.serial,true};
    else if(repeat && submitted.set && submitted.epoch==epoch && submitted.room==room && submitted.area==area)
        submitted.set=false;
}
#else
void installFfx2Location() {}
void suspendFfx2Location() {}
void observeFfx2Location(unsigned,unsigned,bool,bool) {}
#endif
}
