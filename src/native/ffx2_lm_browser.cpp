#if FFX2_SUPPORT
#include "ffx2_lm.hpp"
#include "ffx2_lm_text.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "ffx2_lm_grid.hpp"
#include "process_storage.hpp"
#include "speech_domains.hpp"
#include "mod_menu.hpp"
#include "settings.hpp"
#include "log_capture.hpp"
#include <algorithm>
#include <cstring>

namespace ffx {
namespace {
using namespace lm;
constexpr unsigned Terrain=0xe0,Discovery=0x72e0,MapObjects=0x7770,ObjectStride=0x40,PositionOffset=0x20;
bool copyObject(uintptr_t position,MapObject& object) {
    // One bounded read from +0x20 through the map switch at +0x36.
    // Retain only coordinates, ID, rotation and map state.
    uint8_t bytes[0x17];
    if(!copy(position,bytes,sizeof bytes)) return false;
    std::memcpy(&object,bytes,offsetof(MapObject,mapOn));
    object.mapOn=bytes[0x16];
    return true;
}
bool copyObjects(uintptr_t root,MapObject (&slots)[SlotCount]) {
    if(!root || root>UINTPTR_MAX-MapObjects-SlotCount*ObjectStride) return false;
    std::array<uint8_t,SlotCount*ObjectStride> raw;
    if(!copy(root+MapObjects,raw.data(),raw.size())) return false;
    for(unsigned i=0;i<SlotCount;++i) {
        const auto* position=raw.data()+i*ObjectStride+PositionOffset;
        std::memcpy(&slots[i],position,offsetof(MapObject,mapOn));
        slots[i].mapOn=position[0x16];
    }
    return true;
}
struct MapSnapshot {
    Grid grid;
    bool adjacent;
    nav::BrowseAction action;
    unsigned serial,visit;
    ULONGLONG requestedAt;
};
struct NameSnapshot {unsigned serial,visit;MapObject player,object;LmText text;};
// The worker asks for one selected label. PInput copies it on the next native tick.
// A newer command supersedes an outstanding label without losing browser movement.
std::atomic<uint64_t> nameRequest{0};
std::atomic<unsigned> latestSerial{0};
unsigned latestEpoch=0,latestVisit=0; // Native owner only.
struct Selection : nav::DeferredBrowser {
    unsigned epoch=0,visit=0,serial=0;
    ULONGLONG requestedAt=0;
    speechq::Header anchor{};
};
ProcessStorage<Selection> selection;
void choose(const MapSnapshot& map,const speechq::Header& h) {
    auto& b=selection.get();
    if(b.epoch!=h.generation || b.visit!=map.visit) {
        b={};b.epoch=h.generation;b.visit=map.visit;
    }
    b.anchor=h;b.anchor.ticketSource=&latestSerial;b.anchor.ticket=map.serial;
    b.requestedAt=map.requestedAt;
    if(map.action==nav::BrowseAction::Position) {
        b.serial=0;
        if(map.serial==latestSerial.load()) {
            speechq::emitOwned(position(map.grid,map.adjacent),b.anchor,"ffx2-navigation",false,true);
            const auto now=GetTickCount64();
            recordLog("FFX-2 Last Mission position request-ms=%llu position-age-ms=%llu",now-map.requestedAt,now-h.queuedAt);
        }
        return;
    }
    unsigned withheld=0;
    auto rows=browserRows(map.grid,withheld);
    if(withheld && map.action==nav::BrowseAction::List)
        recordLog("FFX-2 Last Mission withheld %u objects without verified reveal or label",withheld);
    if(map.action==nav::BrowseAction::Route) {
        // Route speaks a walk to the row the browser last named; it never moves the selection.
        const auto key=std::make_pair(b.row.worker,b.row.id);
        const auto target=std::find_if(rows.begin(),rows.end(),
            [&](const Entity& e){return !b.row.name.empty() && std::make_pair(e.worker,e.id)==key;});
        std::wstring line;
        if(target==rows.end()) line=L"Select a destination first.";
        else {
            auto walk=route(map.grid,int(target->position.x),int(target->position.z));
            const auto& name=nav::label(b.row);
            line=walk.empty()?L"No known route to "+name+L".":L"Route to "+name+L": "+walk+L".";
        }
        if(map.serial==latestSerial.load()) speechq::emitOwned(std::move(line),b.anchor,"ffx2-navigation",false,true);
        return;
    }
    const bool found=b.select(map.action,std::move(rows),[&](std::wstring heading) {
        if(map.serial==latestSerial.load()) speechq::emitOwned(std::move(heading),b.anchor,"ffx2-navigation",false,true);
    });
    b.serial=found?map.serial:0;
    // An empty floor or category answers Next, Previous and Distance too.
    const bool step=map.action==nav::BrowseAction::Next || map.action==nav::BrowseAction::Previous ||
        map.action==nav::BrowseAction::Distance;
    if(!found && step && map.serial==latestSerial.load())
        speechq::emitOwned(b.category?L"No "+std::wstring(nav::categoryName(b.category))+L"s":L"No objects",
            b.anchor,"ffx2-navigation",false,true);
    if(map.serial!=latestSerial.load()) return;
    if(found && b.row.id==FrontierId) {
        // Frontier rows carry their own words; no native label read.
        nameRequest.store(0);
        MapObject at{};at.x=int16_t(b.row.position.x);at.z=int16_t(b.row.position.z);
        auto line=b.describe(FrontierName,b.row.position,offset(map.grid.slots[0],at));
        if(speechq::emitOwned(std::move(line),b.anchor,"ffx2-navigation",false,b.interrupt)) {
            const auto now=GetTickCount64();
            recordLog("FFX-2 Last Mission browser request-ms=%llu position-age-ms=%llu",now-b.requestedAt,now-h.queuedAt);
        }
        return;
    }
    nameRequest.store(found?(uint64_t{map.serial}<<32)|(unsigned(b.row.worker)<<16)|b.row.id:0);
}
void prepareBrowser(const speechq::Header& h,const std::wstring& data) {
    if(h.generation!=generation()) return;
    if(data.size()*sizeof(wchar_t)==sizeof(MapSnapshot)) {
        MapSnapshot map;std::memcpy(&map,data.data(),sizeof map);
        if(map.visit==lmFloorVisit()) choose(map,h);
    } else if(data.size()*sizeof(wchar_t)==sizeof(NameSnapshot)) {
        NameSnapshot p;std::memcpy(&p,data.data(),sizeof p);
        auto& b=selection.get();
        if(b.serial!=p.serial || b.epoch!=h.generation || b.visit!=p.visit || p.visit!=lmFloorVisit()) return;
        if(p.serial!=latestSerial.load()) return;
        // Only 0x8001 and 0x8002 have proven labels; other type 8 exits
        // (the island tower entrance) would read a floor name from table 8.
        const bool exit=(p.object.id>>12)==8 && labelId(p.object.id)==p.object.id;
        auto name=(p.object.id>>12)==7?std::wstring(L"Trap"):exit?std::wstring(L"Exit"):p.text.decode();
        auto line=b.describe(std::move(name),point(p.object),offset(p.player,p.object));
        if(line.empty()) {
            recordLog("FFX-2 Last Mission object name unavailable id=0x%04x",b.row.id);
            return;
        }
        if(speechq::emitOwned(std::move(line),b.anchor,"ffx2-navigation",false,b.interrupt)) {
            const auto now=GetTickCount64();
            recordLog("FFX-2 Last Mission browser request-ms=%llu position-age-ms=%llu",now-b.requestedAt,now-h.queuedAt);
        }
    }
}
}
void retireLmBrowser() {
    ++latestSerial;
    nameRequest.store(0);
}
void installLmBrowserWorker() {
    selection.prepare();
    speechq::registerDomain(speechq::Ffx2LmBrowserDomain,prepareBrowser,nullptr);
}
void submitLmBrowser(nav::BrowseAction action,bool adjacent) {
    if(!lmBrowserAvailable() || lmMenuAcceptsInput() || !gameFocused() || modMenuActive()) return;
    const auto root=lmDungeon();
    const auto requestedAt=GetTickCount64();
    MapSnapshot map{};
    map.requestedAt=requestedAt;
    map.adjacent=adjacent;
    map.serial=++latestSerial;
    if(!map.serial) map.serial=++latestSerial;
    auto& grid=map.grid;
    const bool compact=action==nav::BrowseAction::Position && !adjacent;
    const bool ready=compact?root && root<=UINTPTR_MAX-MapObjects-ObjectStride &&
        copyObject(root+MapObjects+PositionOffset,grid.slots[0]):
        copyObjects(root,grid.slots) && copy(root+Discovery,grid.explored,sizeof grid.explored) &&
        copy(root+Terrain,grid.rawTerrain,sizeof grid.rawTerrain);
    if(!ready || !hasPlayer(grid)) {
        output(nav::NoDestinations,false,"ffx2-navigation");return;
    }
    if(action==nav::BrowseAction::Position)
        grid.facing=rotation(grid.slots[0].angle);
    map.action=action;map.visit=lmFloorVisit();
    const auto epoch=generation();
    if(speechq::captureDomain(speechq::Ffx2LmBrowserDomain,map,epoch)) {
        latestVisit=map.visit;latestEpoch=epoch;
    } else output(nav::NavigationBusy,false,"ffx2-navigation");
}
void pumpLmBrowserName() {
    if(!nameRequest.load()) return;
    const auto request=nameRequest.exchange(0);
    if(!request || unsigned(request>>32)!=latestSerial.load() || latestEpoch!=generation() ||
        !lmBrowserAvailable() || lmMenuAcceptsInput() || latestVisit!=lmFloorVisit() || !gameFocused() || modMenuActive()) return;
    const auto slot=unsigned((request>>16)&0xffff);
    const auto id=static_cast<uint16_t>(request);
    const auto root=lmDungeon();
    if(!slot || slot>=SlotCount || !root || root>UINTPTR_MAX-MapObjects-SlotCount*ObjectStride) return;
    NameSnapshot p{unsigned(request>>32),latestVisit,{},{},{}};
    const auto first=root+MapObjects+PositionOffset;
    if(!copyObject(first,p.player) || !onGrid(p.player) || p.player.id>2 ||
        !copyObject(first+slot*ObjectStride,p.object) || p.object.id!=id || !category(p.object) || !onGrid(p.object) ||
        !(read<uint64_t>(root+Discovery+sizeof(uint64_t)*p.object.z)&(uint64_t{1}<<p.object.x))) return;
    if((id>>12)!=7 && ((id>>12)!=8 || labelId(id)!=id)) p.text.capture(labelId(id));
    if(!speechq::captureDomain(speechq::Ffx2LmBrowserDomain,p,latestEpoch)) {
        uint64_t empty=0;nameRequest.compare_exchange_strong(empty,request);
    }
}
}
#endif
