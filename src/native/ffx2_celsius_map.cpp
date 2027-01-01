// Mission Select is an ATEL sprite menu. The dialogue reader owns its text pages.
#include "ffx2_celsius_map.hpp"
#if FFX2_SUPPORT
#include "airship_destinations_data.hpp"
#include "events.hpp"
#include "ffx2_atel.hpp"
#include "mod_state.hpp"
#include "profile.hpp"
#include "settings.hpp"
#include "speech_domains.hpp"
#include <algorithm>

namespace ffx::celsius {
namespace {
uintptr_t site(Ffx2Only key) {return address(0)+ffx2Rva(key);}

constexpr unsigned LayerSize=0xc0,LayerLimit=128;
// Same table used by show (0x3ce450), set variant (0x3ce580) and
// apply variant (0x3cdb40). A failed flag read is never an absent hotspot.
struct Layers {
    uintptr_t base=0;
    bool ready(unsigned minimum=52) {
        const auto root=read<uintptr_t>(site(Ffx2Only::FieldGraphics));
        if(!root) return false;
        const auto graphic=read<uintptr_t>(root);
        if(!graphic || graphic>UINTPTR_MAX-12) return false;
        const auto table=read<uintptr_t>(graphic+8);
        if(!table || table>UINTPTR_MAX-12) return false;
        const auto count=read<unsigned>(table+4);
        if(count<minimum || count>LayerLimit) return false;
        base=read<uintptr_t>(table+8);
        return base && base<=UINTPTR_MAX-count*LayerSize;
    }
    uintptr_t layer(unsigned id) const {return base+id*LayerSize;}
    bool shown(unsigned id) const {return !(read<unsigned>(layer(id),1)&1);}
    unsigned variant(unsigned id) const {return read<uint16_t>(layer(id)+0x96,0xffff);}
    unsigned y(unsigned id) const {return read<unsigned>(layer(id)+0x10,~0u);}
};

// English hiku21 layer 11+i, variant i. Reuse identical FFX English rows.
using airshipLabels::map22;
inline constexpr const wchar_t* Names[]={
    map22[2],L"Kilika Island",map22[4],map22[5],L"Mushroom Rock Road",
    L"Djose Temple",map22[7],map22[8],map22[9],L"Macalania Woods",
    L"Bikanel Desert",L"Bevelle",map22[13],map22[14],map22[15],
};

struct FieldMenuVisit {
    uintptr_t window=0;
    unsigned epoch=0;
    bool current(uintptr_t object,unsigned generation,bool arrival) const {
        return !arrival && window==object && epoch==generation;
    }
};

// The native owner tracks the last successfully submitted row. A changed
// identity retires the previous row even if the next snapshot is not ready.
// Only the revision is read by the preparation and output workers.
struct FieldMenuFocus {
    FieldMenuVisit visit;
    unsigned row=0,id=0;
    std::uint64_t state=0;
    std::atomic<unsigned> revision{1};

    void leave(uintptr_t window) {
        if(visit.window && visit.window==window) {
            visit={};
            ++revision;
        }
    }
    bool changed(uintptr_t window,unsigned epoch,bool arrival,unsigned nextRow,unsigned nextId,
                 std::uint64_t nextState=0) {
        if(visit.current(window,epoch,arrival) && row==nextRow && id==nextId && state==nextState) return false;
        leave(visit.window);
        row=nextRow;id=nextId;state=nextState;
        return true;
    }
};

constexpr unsigned Rows=15,Photo=10,FirstLabel=11,Cursor=26,Options=29,FirstMarker=30,Stars=45,Location=50;
enum class Kind : unsigned {Title,Marker,Row,Choice,Difficulty,Depart,Bridge,Location};
struct Notice {
    Kind kind;
    unsigned value=0,ticket=0;
    bool opening=false,hotspot=false;
};
FieldMenuFocus focus; // Native owner. Only its revision crosses threads.
FieldMenuVisit banner;
unsigned bannerRow=0;

struct Completion {
    std::int32_t points=0;
    std::uint16_t story=0;
    std::array<std::uint8_t,0x4000> bits{};
};

// 0x769370 derives the panel values from these three save fields. Copy the
// bit field once on the native owner and count it on the preparation worker.
void captureTitle(unsigned epoch) {
    static Completion packet; // Native owner only.
    const auto save=site(Ffx2Only::FieldSave);
    if(copy(save+0xbec,&packet.story,sizeof packet.story) &&
       copy(save+0x138,&packet.points,sizeof packet.points) &&
       copy(save+0x21ec,packet.bits.data(),packet.bits.size()) &&
       speechq::captureDomain(speechq::Ffx2CelsiusMapDomain,packet,epoch)) return;
    speechq::captureDomain(speechq::Ffx2CelsiusMapDomain,Notice{Kind::Title},epoch);
}

bool active(const Event& e) {
    return nativeGameThread() && modEnabled.load() && e.epoch==generation() &&
        nativeReaderResourcesReady() && gameFocused() && ffx2MainStory();
}

bool missionWorker(uintptr_t worker,unsigned local) {
    if(!worker || worker>UINTPTR_MAX-0x30 || read<uint16_t>(worker+0x2e,0xffff)!=local) return false;
    const auto chunk=read<uintptr_t>(worker+4);
    if(!chunk || chunk>UINTPTR_MAX-0xd84 || read<unsigned>(chunk)!=185430 ||
       read<uint16_t>(chunk+0x34)!=34 || read<unsigned>(chunk+0x30)!=0xd84) return false;
    const auto header=read<unsigned>(chunk+0x38+4*local);
    char name[sizeof("missionsel")]{};
    return header && header<=0xd84-0x34 && chunk+header==read<uintptr_t>(worker) &&
        read<uint16_t>(chunk+header)==(local?4:1) && read<unsigned>(chunk+0xc)==0x7d4 &&
        copy(chunk+0x7d4,name,sizeof name) && !std::memcmp(name,"missionsel",sizeof name);
}

bool send(Notice n,unsigned epoch) {
    return speechq::captureDomain(speechq::Ffx2CelsiusMapDomain,n,epoch);
}
void submit(const Layers& view,Notice n,const Event& e) {
    const auto pane=static_cast<unsigned>(n.kind);
    n.opening=!focus.visit.current(view.base,e.epoch,e.arrival) || focus.id!=pane;
    if(!focus.changed(view.base,e.epoch,e.arrival,n.value,pane,n.hotspot)) return;
    n.ticket=focus.revision.load();
    if(send(n,e.epoch)) focus.visit={view.base,e.epoch};
}
void destination(const Layers& view,const Event& e) {
    const unsigned row=view.variant(Photo);
    unsigned flags=0;
    if(row>=Rows || !view.shown(Photo) || !view.shown(Cursor) || view.y(Cursor)!=114+17*row ||
       !view.shown(FirstLabel+row) || view.variant(FirstLabel+row)!=row ||
       !copy(view.layer(FirstMarker+row),&flags,sizeof flags)) {
        focus.leave(focus.visit.window);return;
    }
    submit(view,{Kind::Row,row,0,false,!(flags&1)},e);
}

// 801d has already stored the variant when 801e consumes its layer ID.
// Only worker 30 takes list input. Worker 31 also draws a tutorial preview.
void apply(Event& e) {
    const unsigned id=ffx2atel::integer(e.args[2]);
    if(id!=4 && id!=Photo && id!=Options && id!=Stars && id!=Location) return;
    // Worker 29 shows the LOCATION label (variant = row) right after worker 22's title.
    const auto local=id==4?22u:id==Photo?30u:id==Stars?26u:id==Location?29u:28u;
    const auto worker=e.args[0];
    if(!active(e)) return;
    const bool forced=id==Options && missionWorker(worker,23);
    if(!forced && !missionWorker(worker,local)) return;
    Layers view;
    if(!view.ready() || !view.shown(id)) {
        if(id==Photo || id==Options) focus.leave(focus.visit.window);
        return;
    }
    if(id==4) {
        focus.leave(focus.visit.window);
        banner={};
        captureTitle(e.epoch);
    } else if(id==Location) {
        if(view.variant(id)<Rows) send({Kind::Location,view.variant(id)},e.epoch);
    } else if(id==Photo) destination(view,e);
    else if(id==Options) {
        const auto option=view.variant(id);
        if(option>7 || (option==4)!=forced) {focus.leave(focus.visit.window);return;}
        // Worker 23's single Go! and worker 30's fixed destination are
        // simultaneously visible. Neither supersedes the other's focus.
        if(forced) send({Kind::Choice,option,0,true},e.epoch);
        else submit(view,{Kind::Choice,option},e);
    } else if(focus.visit.current(view.base,e.epoch,false) && focus.id==static_cast<unsigned>(Kind::Row) &&
              view.shown(Photo) && view.shown(Cursor) && view.variant(Photo)==focus.row &&
              view.y(Cursor)==114+17*focus.row) {
        const unsigned stars=view.variant(Stars);
        if(stars<5) send({Kind::Difficulty,stars+1,focus.revision.load()},e.epoch);
    }
}

// Worker 27 slides one hotspot strip to X=0, then shows the Hotspot! banner.
// Worker 22 also restores older strips. Only the animation gets a separate line.
void markerBefore(Event& e) {
    const unsigned id=ffx2atel::integer(e.args[2]);
    e.before[0]=active(e) && id>=FirstMarker && id<FirstMarker+Rows && missionWorker(e.args[0],27)?id:0;
}
void markerAfter(Event& e) {
    const unsigned id=static_cast<unsigned>(e.before[0]);
    if(!id || !active(e)) return;
    Layers view;
    if(!view.ready() || !view.shown(id) || view.y(id)!=114+17*(id-FirstMarker) ||
       read<int>(view.layer(id)+0xc,-1)!=0 || (banner.current(view.base,e.epoch,false) && id==bannerRow)) return;
    if(send({Kind::Marker,id-FirstMarker},e.epoch)) {banner={view.base,e.epoch};bannerRow=id;}
}

// The field reader owns all text, including the Yes/No prompt. Declining
// that prompt reopens page 177 without issuing a new sprite command.
void message(Event& e) {
    const auto page=ffx2atel::integer(e.args[2]);
    if((page!=163 && page!=164 && page!=177 && page!=265) || ffx2atel::integer(e.args[2],1)!=1) return;
    const auto worker=e.args[0];
    if(!active(e)) return;
    if(missionWorker(worker,30)) {
        if(page==265) focus.leave(focus.visit.window);
        if(page==177) {Layers view;if(view.ready()) destination(view,e);}
    } else if(missionWorker(worker,23)) {
        // Page 163 can also accompany a fixed row in this same update.
        if(page!=163 || focus.id!=static_cast<unsigned>(Kind::Row)) focus.leave(focus.visit.window);
    }
}

// Listener registered after the existing map-request generation boundary.
// Preserve only the source room across native processing. The old ATEL
// controller and layers must never be dereferenced on return.
void leaving(Event& e) {
    e.copied[0]=0;
    if(!nativeGameThread() || !modEnabled.load() || !gameFocused() || !ffx2MainStory() ||
       (e.caller!=site(Ffx2Only::MissionTravelReturn) && e.caller!=site(Ffx2Only::MissionBridgeReturn))) return;
    if(missionWorker(read<uintptr_t>(site(Ffx2Only::FieldController)+0x1c),0))
        e.copied[0]=read<uint16_t>(site(Ffx2Only::FieldSave),0);
}
void departed(Event& e) {
    const auto previous=e.copied[0];
    if(!previous || !nativeGameThread() || e.epoch!=generation()) return;
    const auto save=site(Ffx2Only::FieldSave);
    if(e.args[0]==previous || read<uint16_t>(save)!=e.args[0] ||
       read<uint16_t>(save+2)!=previous || read<uint8_t>(save+0xc,0xff)!=e.args[1]) return;
    const bool bridge=e.caller==site(Ffx2Only::MissionBridgeReturn);
    send({bridge?Kind::Bridge:Kind::Depart,e.args[0]},e.epoch);
}

static_assert(std::size(Names)==Rows);
struct Option {const wchar_t* text;unsigned index,count;};
constexpr Option Choices[]={
    {L"Go!",0,2},{L"Cancel",1,2},{L"Mission",0,2},{L"Cancel",1,2},
    {L"Go!",0,1},{L"Mission 1",0,3},{L"Mission 2",1,3},{L"Cancel",2,3},
};
// Worker 23's literal 010b targets, including forced routes and both factions.
const wchar_t* arrival(unsigned room) {
    switch(room) {
    case 126:return Names[0];
    case 74:case 180:return Names[1];
    case 169:case 275:case 296:return Names[2];
    case 33:case 35:return Names[3];
    case 42:case 44:return Names[4];
    case 48:return Names[5];
    case 57:case 58:case 60:return Names[6];
    case 81:return Names[7];
    case 96:return Names[8];
    case 106:case 141:return Names[9];
    case 234:return Names[10];
    case 170:case 171:case 181:return Names[11];
    case 100:case 102:case 105:return Names[12];
    case 89:case 179:case 225:case 228:return Names[13];
    case 145:return Names[14];
    default:return nullptr;
    }
}
}

static void prepareMap(const speechq::Header& source,const std::wstring& owned) {
    constexpr char Producer[]="ffx2-mission-select";
    if(owned.size()==sizeof(Completion)/sizeof(wchar_t)) {
        Completion completion;
        if(!speechq::ownedSnapshot(source,owned,completion)) return;
        std::wstring line=L"Mission Select Menu.";
        const unsigned chapter=completion.story<2000?1u:static_cast<unsigned>(completion.story)/1000;
        if(chapter<=9) {
            int cleared=0;
            for(const auto byte:completion.bits) for(unsigned bits=byte;bits;bits&=bits-1) ++cleared;
            const auto progress=(static_cast<std::int64_t>(completion.points)-cleared)*100/500;
            const auto percent=completion.points<=0?100:std::clamp<std::int64_t>(progress,0,100);
            line+=L" Chapter "+std::to_wstring(chapter)+L". Completed "+std::to_wstring(percent)+L" %.";
        }
        speechq::emitOwned(std::move(line),source,Producer);
        return;
    }
    Notice n;
    if(!speechq::ownedSnapshot(source,owned,n)) return;
    auto h=source;
    if(n.ticket) {
        if(n.ticket!=focus.revision.load()) return;
        h.ticketSource=&focus.revision;h.ticket=n.ticket;
    }
    std::wstring line;
    switch(n.kind) {
    case Kind::Title:
        line=L"Mission Select Menu.";
        break;
    case Kind::Location:
        if(n.value>=Rows) return;
        line=std::wstring(L"Location: ")+Names[n.value]+L".";break;
    case Kind::Marker:
        if(n.value>=Rows) return;
        line=std::wstring(Names[n.value])+L", Hotspot";break;
    case Kind::Row:
        if(n.value>=Rows) return;
        line=std::wstring(Names[n.value])+menuIndex(n.value,Rows);
        if(n.hotspot) line+=L", Hotspot";
        break;
    case Kind::Choice:
        if(n.value>=std::size(Choices)) return;
        {
            const auto& c=Choices[n.value];
            line=std::wstring(c.text)+menuIndex(c.index,c.count);
        }
        break;
    case Kind::Difficulty:
        line=L"Difficulty, "+std::to_wstring(n.value)+L" of 5";break;
    case Kind::Depart:
        if(const auto* name=arrival(n.value)) line=std::wstring(L"Traveling to ")+name+L".";
        else return;
        break;
    case Kind::Bridge:
        if(n.value!=182 && n.value!=211 && n.value!=241 && n.value!=251 && n.value!=259) return;
        line=L"Returning to the bridge.";break;
    default:return;
    }
    const bool moved=!n.opening && (n.kind==Kind::Row || n.kind==Kind::Choice);
    speechq::emitOwned(std::move(line),h,Producer,false,moved);
}

bool installMap() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    constexpr uint8_t ApplyCode[]={0x55,0x8b,0xec,0xff,0x75,0x10,0xff,0x75,0x08,0xe8,0x92,0x35,0xff,0xff};
    constexpr uint8_t MessageCode[]={0x55,0x8b,0xec,0x53,0x56,0xff,0x75,0x10,0x8b,0x75,0x08,0x56,0xe8,0x9f,0x4e,0x01};
    struct Site {Ffx2Only key;const uint8_t* code;unsigned bytes;Handler before,after;};
    const Site sites[]={
        {Ffx2Only::FieldApplySprite,ApplyCode,sizeof ApplyCode,apply,nullptr},
        {Ffx2Only::FieldShowSprite,ffx2atel::ShowSpriteCode,sizeof ffx2atel::ShowSpriteCode,markerBefore,markerAfter},
        {Ffx2Only::FieldSetMessage,MessageCode,sizeof MessageCode,message,nullptr},
    };
    std::array<HookRequest,4> group{};
    for(unsigned i=0;i<std::size(sites);++i) {
        const auto& s=sites[i];
        uint8_t actual[16]{};
        const auto target=site(s.key);
        if(!copy(target,actual,s.bytes) || std::memcmp(actual,s.code,s.bytes)) return false;
        group[i]={target,ffx2HookId(ffx2Rva(s.key)),s.before,s.after};
    }
    constexpr unsigned Request=0x46fed0; // Shared resource boundary, profile RVA 0x32a970.
    constexpr uint8_t RequestCode[]={0x55,0x8b,0xec,0xa1};
    constexpr uint8_t RequestTail[]={0xf6,0x00,0x80,0x75,0x0d};
    const auto request=address(Request);
    uint8_t code[13]{};
    // The absolute operand of MOV EAX can be relocated.
    if(!copy(request,code,sizeof code) || std::memcmp(code,RequestCode,sizeof RequestCode) ||
       std::memcmp(code+8,RequestTail,sizeof RequestTail)) return false;
    group.back()={request,Request,leaving,departed};
    if(!hookGroup(group)) return false;
    speechq::registerDomain(speechq::Ffx2CelsiusMapDomain,prepareMap,nullptr);
    return true;
}
}
#endif
