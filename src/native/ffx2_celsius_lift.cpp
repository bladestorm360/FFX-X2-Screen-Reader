#include "ffx2_celsius_lift.hpp"
#include "ffx2_atel.hpp"
#include "ffx2_nav.hpp"
#include "mod_state.hpp"
#include "ffx2_table_text.hpp"
#include "ffx2_top_menu.hpp"
#include "x2_boot.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "settings.hpp"
#include "speech_domains.hpp"
#include "log_capture.hpp"

namespace ffx::celsius {
#if FFX2_SUPPORT
namespace {
constexpr unsigned Limit=0x800000,Deck=210,Engine=213,Cancel=0;
struct Menu {
    uintptr_t worker=0,chunk=0;
    const Script* script=nullptr;
    unsigned epoch=0,count=0,last=~0u;
    bool logged=false;
};
Menu menu; // Native owner only.
struct Focus {
    std::array<uint8_t,128> label{};
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    unsigned bytes=0,charsetBytes=0,area=0,row=0,count=0,marker=0,room=0,script=0;
    uintptr_t worker=0,chunk=0,cursorAddress=0;
    unsigned cursor=~0u;
    bool logOpen=false,opening=false;
};
uintptr_t site(Ffx2Only id) {return address(0)+ffx2Rva(id);}

const Script* menuScript(uintptr_t worker,uintptr_t& chunk,uintptr_t& header) {
    if(!worker || worker>UINTPTR_MAX-0x30) return nullptr;
    chunk=read<uintptr_t>(worker+4);header=read<uintptr_t>(worker);
    if(!chunk || chunk>UINTPTR_MAX-Limit || header<chunk || header-chunk>Limit-0x34 ||
       read<uint16_t>(header)!=4) return nullptr;
    const unsigned name=read<unsigned>(chunk+0xc);
    char script[9]{};
    if(!name || name>Limit-sizeof script || !copy(chunk+name,script,sizeof script)) return nullptr;
    const auto* s=findScript(script,read<unsigned>(chunk),read<uint16_t>(chunk+0x34));
    if(!s || !s->menu || s->menu!=read<uint16_t>(worker+0x2e,0xffff) ||
       header-chunk!=read<unsigned>(chunk+0x38+4*s->menu,~0u)) return nullptr;
    return s;
}
// Diagnostic only. The location-3 private block can be overridden by the VM.
uintptr_t inferredCursorAddress(uintptr_t chunk,uintptr_t header) {
    const auto offset=read<unsigned>(header+0x2c);
    return offset && offset<=Limit-12?chunk+offset+8:0;
}
unsigned inferredRoomArea(unsigned room) {
    switch(room) {
    case 206:return Deck;
    case 259:case 242:case 251:case 241:case 211:case 182:return 211;
    case 243:case 193:return 212;
    case 194:return Engine;
    default:return 0;
    }
}
// Entry 5 returns cursor+1. Its destination order still needs live confirmation.
unsigned areaForRow(unsigned current,unsigned count,unsigned row) {
    for(unsigned area=count==3?Deck+1:Deck;area<=Engine;++area)
        if(area!=current && row--==0) return area;
    return Cancel;
}
unsigned rowForMarker(unsigned current,unsigned count,unsigned object) {
    // Entry 4/5 literal show calls use Deck=b, Bridge=e, Cabin=d, Engine=c.
    // The omitted current floor's marker is used for Cancel.
    constexpr unsigned markers[]={0x0b,0x0e,0x0d,0x0c};
    for(unsigned row=0;row<count;++row) {
        const auto area=areaForRow(current,count,row);
        if(markers[(area?area:current)-Deck]==object) return row;
    }
    return ~0u;
}
void show(Event& e) {
    if(!ffx2NavigationReady || !modEnabled.load() || e.epoch!=generation() || !nativeGameThread() ||
        !nativeReaderResourcesReady() || !ffx2MainStory() || !gameFocused()) return;
    const unsigned object=ffx2atel::integer(e.args[2]);
    if(object!=0 && (object<0x0b || object>0x0e)) return;
    uintptr_t chunk=0,header=0;
    const auto worker=e.args[0];
    const auto* s=menuScript(worker,chunk,header);
    if(!s) return;
    if(!object) {
        // Open entry 2 shows background object 0 before either input loop.
        menu={worker,chunk,s,e.epoch};
        return;
    }
    if(menu.script!=s || menu.worker!=worker || menu.chunk!=chunk || menu.epoch!=e.epoch) return;
    if(!menu.count) {
        const unsigned count=object==0x0b?4:3;
        if(rowForMarker(s->area,count,object)!=0) return;
        menu.count=count;
    }
    const unsigned row=rowForMarker(s->area,menu.count,object);
    if(row>=menu.count || row==menu.last) return;
    Focus p;
    p.row=row;p.count=menu.count;p.area=areaForRow(s->area,p.count,row);
    p.logOpen=!menu.logged;p.opening=menu.last==~0u;
    if(p.logOpen) {
        p.script=static_cast<unsigned>(s-scripts);p.worker=worker;p.chunk=chunk;p.marker=object;
        p.cursorAddress=inferredCursorAddress(chunk,header);
        if(p.cursorAddress) p.cursor=read<unsigned>(p.cursorAddress,~0u);
        p.room=read<uint16_t>(site(Ffx2Only::FieldSave),0xffff);
    }
    if(p.area) {
        p.bytes=captureFfx2AreaText(p.area,p.label.data(),static_cast<unsigned>(p.label.size()));
        p.charsetBytes=captureFfx2Charset(p.charset);
    }
    const bool ready=!p.area || (p.bytes && p.charsetBytes);
    if((ready || p.logOpen) && speechq::captureDomain(speechq::Ffx2LiftDomain,p,e.epoch)) {
        menu.logged=true;
        if(ready) menu.last=row;
    }
}
void prepare(const speechq::Header& header,const std::wstring& owned) {
    Focus p;
    if(!speechq::ownedSnapshot(header,owned,p)) return;
    if(p.logOpen) {
        const auto& s=scripts[p.script];
        recordLog("FFX-2 elevator open script=%s length=%u workers=%u local=%u worker=%x chunk=%x room=%u inferred-area=%u script-area=%u marker=%x row=%u count=%u cursor-address=%x pre-store=%u",
            s.name,s.length,s.workers,s.menu,p.worker,p.chunk,p.room,inferredRoomArea(p.room),s.area,p.marker,p.row,p.count,p.cursorAddress,p.cursor);
    }
    std::wstring label=L"Cancel";
    if(p.area) {
        ffx2text::Charset charset;
        if(!p.bytes || !parseFfx2Charset(p.charset,p.charsetBytes,charset)) return;
        label=ffx2text::menuLine(ffx2text::decode(p.label.data(),p.bytes,charset));
        const auto separator=label.find(L" - ");
        if(separator!=label.npos) label.erase(0,separator+3);
        if(label.empty()) return;
    }
    speechq::emitOwned(label+menuIndex(p.row,p.count),header,"ffx2-elevator",false,!p.opening);
}
}
#endif

#if FFX2_SUPPORT
bool readerMatches() {
    const auto target=site(Ffx2Only::FieldShowSprite);
    constexpr auto& signature=ffx2atel::ShowSpriteCode;
    uint8_t bytes[sizeof signature];
    return copy(target,bytes,sizeof bytes) && !std::memcmp(bytes,signature,sizeof bytes);
}
bool attachReader() {
    return hookAddress(site(Ffx2Only::FieldShowSprite),ffx2HookId(ffx2Rva(Ffx2Only::FieldShowSprite)),show,nullptr);
}
void registerReader() {speechq::registerDomain(speechq::Ffx2LiftDomain,prepare,nullptr);}
#endif
}
