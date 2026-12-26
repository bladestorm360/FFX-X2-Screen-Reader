// FFX-2 title screen reader: speaks New Game and Load Game as the cursor moves.
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "native_image.hpp"
#include "speech_domains.hpp"
#include "log_capture.hpp"
#include <cstring>
#include <atomic>

namespace ffx {
namespace {
// Rows are sprites, not encoded strings.
// magic_0353.dll (main story): d6e0566b07f80290a627a5c1706662150a23d3f4b41e944795931976bc21948c.
// magic_0354.dll (Last Mission): 2689e44ae91c8868e0a2163e067f23dad2a3c45c8ba8f06ff64c416e5d8e5e40.
struct Layout {unsigned table,update,cursor,image;bool(*writers)(uintptr_t);bool(*ready)(uintptr_t);};
enum class TitleReport : unsigned { Focus, ImageMismatch, UnknownSprite };
struct TitleSnapshot { unsigned cursor=0,count=0,ticket=0; TitleReport report=TitleReport::Focus; };
uintptr_t observedTable=0,module=0;
const Layout* layout=nullptr;
unsigned lastCursor=~0u,nextTicket=0,pendingTicket=0,pendingEpoch=0;
bool qualified=false,refusalLogged=false,unknownRowLogged=false;
// Native owns focus history. Preparation returns only a lock-free receipt.
std::atomic<unsigned> activeTicket{0},completion{0};
static_assert(std::atomic<unsigned>::is_always_lock_free);

void suspendTitle() {
    activeTicket.store(0,std::memory_order_release);pendingTicket=0;
    lastCursor=~0u;
}
void settlePending(unsigned currentEpoch) {
    if(!pendingTicket) return;
    const auto receipt=completion.load(std::memory_order_acquire);
    if(receipt!=pendingTicket && pendingEpoch==currentEpoch) return;
    if(receipt!=pendingTicket) lastCursor=~0u;
    pendingTicket=0;
}

template<size_t N> bool bytesMatch(uintptr_t at,const unsigned char (&expected)[N]) {
    unsigned char actual[N]{};
    return copy(at,actual,N) && !std::memcmp(actual,expected,N);
}
bool mainWriters(uintptr_t base) {
    const unsigned char store[]={0x89,0x0d},call[]={0xff,0xd0};
    for(const auto offset:{0x8473u,0x84f9u})
        if(!bytesMatch(base+offset,store) || read<uintptr_t>(base+offset+2)!=base+0xc504 ||
            !bytesMatch(base+offset+6,call)) return false;
    const unsigned char route[]={0x83,0xfb,0x02,0x75,0x05,0xe8,0x0b,0x10,0x00,0x00};
    return bytesMatch(base+0x6c7b,route);
}
bool mainReady(uintptr_t base) {
    // 0x8165/0x826a: row phase; 0x7ae8: rows drawn; 0x8401: fade/input gate.
    // 0x7fa0..0x8000: pending transition must have reached its final phase.
    return read<unsigned>(base+0x170640)==1 && read<unsigned>(base+0x170608)==1 &&
        read<int>(base+0xc664,0)==-1 &&
        (read<unsigned>(base+0x170634,~0u)==0 ||
            (read<unsigned>(base+0x970690,~0u)==0 && read<unsigned>(base+0x17062c,~0u)==2));
}
// Up (0x6921..0x6932) and Down (0x6959..0x696e) store the cursor with
// mov [cursor],eax; both run only while the action state +0x9248 is -1.
bool missionWriters(uintptr_t base) {
    for(const auto offset:{0x6932u,0x696eu})
        if(read<uint8_t>(base+offset)!=0xa3 || read<uintptr_t>(base+offset+1)!=base+0x9270) return false;
    const unsigned char gate[]={0x83,0x3d};
    return bytesMatch(base+0x68f2,gate) && read<uintptr_t>(base+0x68f4)==base+0x9248;
}
bool missionReady(uintptr_t base) {return read<int>(base+0x9248,0)==-1;}
constexpr Layout Layouts[]={{0xc248,0x6800,0xc504,0xb81000,mainWriters,mainReady},
    {0x9200,0x6270,0x9270,0x86e000,missionWriters,missionReady}};
bool imageMatches(uintptr_t base,const Layout& l) {
    if(read<std::uint16_t>(base)!=0x5a4d) return false;
    const auto nt=read<unsigned>(base+0x3c,~0u);
    return nt>=0x40 && nt<=0x1000 && read<unsigned>(base+nt)==0x4550 &&
        read<std::uint16_t>(base+nt+4)==0x14c && read<unsigned>(base+nt+0x50)==l.image && l.writers(base);
}
void reportOnce(TitleReport report,bool& submitted) {
    if(submitted) return;
    TitleSnapshot snapshot;
    snapshot.report=report;
    submitted=speechq::captureDomain(speechq::Ffx2TitleDomain,snapshot,generation());
}
void refuse() {
    qualified=false;
    reportOnce(TitleReport::ImageMismatch,refusalLogged);
}
uintptr_t titleModule() {
    const auto table=read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::MagicDispatchTable));
    if(table!=observedTable) {
        suspendTitle();
        observedTable=table;qualified=false;layout=nullptr;
        if(!table) return 0;
        const auto base=loadedImageBase(table);
        // Resolve the native callback's owner, as the existing magic readers do.
        // Other magic overlays are ordinary dispatch traffic, not failures.
        if(!base) return 0;
        for(const auto& l:Layouts)
            if(base<=UINTPTR_MAX-l.image && table==base+l.table && read<uintptr_t>(table+0x10)==base+l.update) layout=&l;
        if(!layout) return 0;
        module=base;
        if(!imageMatches(base,*layout)) {refuse();return 0;}
        qualified=true;
    }
    if(!qualified) return 0;
    // Bounded checks also reject a changed image at the same address.
    if(read<uintptr_t>(table+0x10)!=module+layout->update || !layout->writers(module)) {refuse();return 0;}
    return module;
}
bool dispatchActive() {
    const auto phase=read<unsigned>(address(0)+ffx2Rva(Ffx2Only::MagicDispatchPhase),~0u);
    return (phase==5 || phase==6) && (ffx2MainStory() || ffx2LastMission());
}
bool interactive(uintptr_t base) {return layout && layout->ready(base);}
void titleBefore(Event& e) {
    e.before[0]=0;
    if(e.args[0]!=1) return;
    const auto base=titleModule();
    if(!base) return;
    // Entering Load ends this visit, even if the same DLL and cursor return.
    if(!dispatchActive()) {suspendTitle();return;}
    if(!interactive(base)) suspendTitle();
    e.before[0]=static_cast<intptr_t>(base);
}
void titleAfter(Event& e) {
    const auto base=static_cast<uintptr_t>(e.before[0]);
    const auto currentBase=titleModule();
    if(!base || currentBase!=base) return;
    if(!dispatchActive() || !interactive(base)) {
        suspendTitle();return;
    }
    if(e.epoch!=generation()) return;
    settlePending(e.epoch);
    TitleSnapshot snapshot;
    const auto extra=layout==&Layouts[0]?read<unsigned>(base+0x1705f0,~0u):0u;
    if(extra>1) return;
    snapshot.count=extra?4u:2u;
    snapshot.cursor=read<unsigned>(base+layout->cursor,~0u);
    // Native input and drawing skip row 2 even in the four-record layout.
    if(snapshot.cursor>=snapshot.count || snapshot.cursor==2 || snapshot.cursor==lastCursor) return;
    if(snapshot.cursor==3) {
        suspendTitle();lastCursor=3;
        reportOnce(TitleReport::UnknownSprite,unknownRowLogged);
        return;
    }
    nextTicket=(nextTicket+1)&0x7fffffffu;
    if(!nextTicket) ++nextTicket;
    snapshot.ticket=nextTicket;
    activeTicket.store(snapshot.ticket,std::memory_order_release);
    if(speechq::captureDomain(speechq::Ffx2TitleDomain,snapshot,e.epoch)) {
        lastCursor=snapshot.cursor;pendingTicket=snapshot.ticket;pendingEpoch=e.epoch;
    } else suspendTitle();
}
void prepareTitle(const speechq::Header& header,const std::wstring& owned) {
    TitleSnapshot snapshot;
    if(!speechq::ownedSnapshot(header,owned,snapshot)) return;
    if(snapshot.report==TitleReport::ImageMismatch) {
        recordLog("FFX-2 title reader refused: title overlay image/signature mismatch");
        return;
    }
    if(snapshot.report==TitleReport::UnknownSprite) {
        recordLog("FFX-2 title row 3 silent: unresolved sprite label");
        return;
    }
    if((snapshot.count!=2 && snapshot.count!=4) || snapshot.cursor>1 ||
        snapshot.ticket!=activeTicket.load(std::memory_order_acquire)) return;
    // Two labels were confirmed in the live cursor receipt. The optional third
    // selectable sprite has no recovered text; do not invent its action name.
    const wchar_t* label=snapshot.cursor==0?L"New Game":L"Load Game";
    auto anchor=header;anchor.ticketSource=&activeTicket;anchor.ticket=snapshot.ticket;
    (void)speechq::emitOwned(label,anchor,"ffx2-title",false,true);
    // An attempted emission is settled even when speech is disabled or modal.
    // Only a packet dropped before this attempt may rearm unchanged focus.
    completion.store(snapshot.ticket,std::memory_order_release);
}
}
bool installFfx2Title() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    const auto rva=ffx2Rva(Ffx2Only::MagicDispatch),target=address(0)+rva;
    const unsigned char entry[]={0x55,0x8b,0xec,0xa1};
    const unsigned char dispatch[]={0x8b,0x46,0x10,0x6a,0x00,0xff,0xd0};
    if(!bytesMatch(target,entry) || read<uintptr_t>(target+4)!=address(0)+ffx2Rva(Ffx2Only::MagicDispatchPhase) ||
        !bytesMatch(target+0x58,dispatch)) {
        recordLog("FFX-2 title dispatcher refused: executable signature mismatch");return false;
    }
    speechq::registerDomain(speechq::Ffx2TitleDomain,prepareTitle,nullptr);
    return hookAddress(target,ffx2HookId(rva),titleBefore,titleAfter);
}
}
#endif
