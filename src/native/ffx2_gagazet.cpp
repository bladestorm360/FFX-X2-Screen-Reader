#include "ffx2_gagazet.hpp"

#if FFX2_SUPPORT
#include "events.hpp"
#include "mod_state.hpp"
#include "profile.hpp"
#include "speech_domains.hpp"
#include "ffx2_duty_calls.hpp"
#include "ffx2_story.hpp"
#include "ffx2_optional_speech.hpp"
#include "nav_audio.hpp"
#include "settings.hpp"
#include <atomic>
#include <cstring>

namespace ffx::x2gagazet {
namespace {
uintptr_t target(Ffx2Only key) {return address(0)+ffx2Rva(key);}
constexpr unsigned TimerSlot=3,PageOffset=0xf4;
enum class Scene { None, Ruins, Interior, Summit, Chateau, Story };
enum class Kind { None, Start, Time, Complete, Duty, Story, Activity };
struct Notice {
    Kind kind=Kind::None;
    unsigned seconds=0,serial=0;
    bool fraction=false,requested=false;
    duty::Update duty{};
    story::Frame story{},previous{};
    activity::Frame activity{},before{};
    unsigned revision=0;
    Scene scene=Scene::None;
};
struct State {
    Scene scene=Scene::None;
    Kind kind=Kind::None;
    unsigned epoch=0,seconds=0;
    bool fraction=false;
    duty::Frame duty{};
    story::Frame story{};
    activity::Frame activity{};
    unsigned slots=0;
    uintptr_t chunk=0; // Compared on the native owner only.
};
State last; // Native input owner only.
bool installed=false;
std::atomic<unsigned> serial{};
std::atomic<unsigned> focusSerial{};

// The first local of each of these scripts is an actor. Verify the
// worker back-reference as well as the script extents before using the HUD.
Scene scene(uintptr_t* owner=nullptr,const story::Binding* id=nullptr) {
    const auto controller=target(Ffx2Only::FieldController);
    const auto worker=read<uintptr_t>(controller+0x1c);
    if(!worker || worker>UINTPTR_MAX-0x30 || read<uint16_t>(worker+0x2e,0xffff)!=0) return Scene::None;
    const auto chunk=read<uintptr_t>(worker+4),header=read<uintptr_t>(worker);
    constexpr unsigned Limit=0x800000;
    if(!chunk || chunk>UINTPTR_MAX-Limit || header<chunk || header-chunk>Limit-0x34 ||
       read<unsigned>(chunk+0x38,~0u)!=header-chunk || read<uint16_t>(header)!=1) return Scene::None;
    const auto count=read<uint16_t>(chunk+0x34);
    const auto length=read<unsigned>(chunk),offset=read<unsigned>(chunk+0xc);
    char name[9]{};
    if(!offset || offset>Limit-sizeof name || !copy(chunk+offset,name,sizeof name)) return Scene::None;
    if(id && owner && count==id->workers && length==id->length && !std::memcmp(name,id->script,sizeof name) &&
       read<unsigned>(header+0x14)==id->table && read<unsigned>(chunk+0x20)==id->data) {
        *owner=chunk;
        return Scene::Story;
    }
    if(count==107 && length==96297 && !std::memcmp(name,"mtgz1200",9)) return Scene::Ruins;
    if(count==50 && length==11916 && !std::memcmp(name,"mtgz1400",9)) return Scene::Interior;
    if(count==18 && length==9507 && !std::memcmp(name,"mtgz1500",9)) return Scene::Summit;
    if(count==20 && length==49853 && header-chunk==0x88 && !std::memcmp(name,"guad0700",9)) {
        if(owner) *owner=chunk;
        return Scene::Chateau;
    }
    return Scene::None;
}
bool clockText(uintptr_t source) {
    constexpr uint8_t marker[]={3,9,0x30,3,0x0a,0x88,0x12,0xe2,0};
    uint8_t bytes[sizeof marker];
    return source && source<=UINTPTR_MAX-sizeof bytes && copy(source,bytes,sizeof bytes) &&
        !std::memcmp(bytes,marker,sizeof marker);
}
bool field() {
    return installed && modEnabled.load() && nativeGameThread() && nativeReaderResourcesReady() &&
        ffx2MainStory() && read<uint8_t>(target(Ffx2Only::BattlePhase),0xff)==0;
}
uintptr_t activePage(unsigned slot) {
    const auto window=read<uintptr_t>(target(Ffx2Only::FieldTextWindows)+slot*4);
    if(!window || window>UINTPTR_MAX-PageOffset-4 || read<uint8_t>(window)!=1 ||
       read<uint8_t>(window+1)!=slot) return 0;
    return read<uintptr_t>(window+PageOffset);
}
bool hud(State& s,bool observing=false) {
    const auto room=read<uint16_t>(target(Ffx2Only::FieldSave));
    if(const auto* id=activity::binding(room)) {
        uintptr_t chunk=0;
        if(scene(&chunk,id)!=Scene::Story ||
           !activity::capture({chunk,*id},activePage,s.activity,s.slots)) return false;
        s.chunk=chunk;
        s.scene=Scene::Story;s.kind=Kind::Activity;
        return true;
    }
    if(const auto* id=story::binding(room)) {
        if(scene(&s.chunk,id)!=Scene::Story) return false;
        const story::Script script{s.chunk,*id};
        const bool same=observing && last.kind==Kind::Story && s.chunk==last.chunk && s.epoch==last.epoch;
        if(!story::capture(script,activePage,s.story,same?&last.story:nullptr)) {
            if(!same) return false;
            if(last.story.result()) s.story=last.story;
            else if(!story::finished(script,last.story,s.story)) return false;
        }
        s.scene=Scene::Story;s.kind=Kind::Story;
        return observing || s.story.queryable();
    }
    if(room==duty::Room) {
        if(!duty::scorePage(activePage(duty::ScoreSlot)) || !duty::controls(activePage(duty::ControlSlot))) return false;
        uintptr_t chunk=0;
        s.scene=scene(&chunk);
        if(s.scene!=Scene::Chateau || !duty::capture(chunk,s.duty)) return false;
        s.kind=Kind::Duty;
        return true;
    }
    // CALL 0262 initializes this clock. CALL 0264(4) sets countdown mode 6.
    struct Clock {int32_t seconds,frames,mode;} value;
    if(!copy(target(Ffx2Only::FieldSave)+0x12c,&value,sizeof value) ||
       value.seconds<0 || value.seconds>360 || value.frames<0 || value.frames>=90) return false;
    if(value.mode!=6 && last.kind!=Kind::Time) return false;
    const bool visible=clockText(activePage(TimerSlot));
    if(!visible) return false;
    s.scene=scene();
    if(s.scene!=Scene::Ruins && s.scene!=Scene::Interior) return false;
    // 0x3272df clears mode on the final frame. Only the same visible
    // countdown may become a stopped zero. A cold zero is not a timer.
    if(value.mode!=6 && (value.mode!=0 || value.seconds || value.frames ||
       last.kind!=Kind::Time || last.scene!=s.scene || last.epoch!=generation())) return false;
    s.kind=Kind::Time;s.seconds=static_cast<unsigned>(value.seconds);s.fraction=value.frames>0;
    return true;
}
bool banner(State& s) {
    // Effect 718 shares an atlas across several results. Bit 8 starts
    // dismissal. Neither the loaded effect nor an ATEL request alone suffices.
    const auto effect=target(Ffx2Only::FieldEffect);
    if(read<int>(effect)!=718 || read<int>(effect+4,-1)==-1) return false;
    const auto flags=read<unsigned>(target(Ffx2Only::FieldEffectFlags),~0u)&0x1ff;
    s.scene=scene();
    if(s.scene==Scene::Ruins && flags==0x40) s.kind=Kind::Start;
    if(s.scene==Scene::Summit && flags==0x20) s.kind=Kind::Complete;
    return s.kind!=Kind::None;
}
bool crossed(const State& s) {
    return activity::urgent(s.seconds,s.fraction,last.seconds,last.fraction);
}
bool submit(const State& s,bool requested,bool opening=false) {
    Notice n{s.kind,s.seconds,serial.load(),s.fraction,requested};
    n.scene=s.scene;
    if(s.kind==Kind::Activity) {
        if(!requested && !activity::changed(s.activity,last.activity,opening)) return true;
        n.activity=s.activity;
        // The Sky Slots panel returns as the bottom row stops; keep the reels.
        if(!opening || (s.activity.mode==activity::Mode::Slots && last.activity.mode==activity::Mode::Reels))
            n.before=last.activity;
        n.revision=requested?focusSerial.load():++focusSerial;
    }
    if(s.kind==Kind::Story) {
        n.story=s.story;
        if(!opening) n.previous=last.story;
        if(!requested && !story::changed(n.story,n.previous,opening)) return true;
        if(!requested && (s.story.queryable() || s.story.mode==story::Mode::Beat || s.story.result())) n.revision=++focusSerial;
    }
    if(s.kind==Kind::Duty) {
        auto& update=n.duty;
        update.frame=s.duty;
        update.opening=opening;
        update.scored=!opening && s.duty.round!=last.duty.round;
        update.previous=s.duty.round==last.duty.round+1?last.duty.score:~0u;
        update.moved=s.duty.spot!=last.duty.spot;
        if(!requested && !opening && !update.scored && !update.moved) return true;
        if(opening) duty::captureButton(update);
        if(!requested) update.focusSerial=++focusSerial;
    }
    return speechq::captureDomain(speechq::Ffx2MissionDomain,n,s.epoch);
}
}
bool reviewAvailable() {
    State s;
    return field() && hud(s);
}
bool reviewHud() {
    State s;s.epoch=generation();
    if(!field() || !hud(s)) return false;
    submit(s,true);return true;
}
bool ownsHud(unsigned slot,uintptr_t source) {
    if(slot>=8 || !field()) return false;
    const auto room=read<uint16_t>(target(Ffx2Only::FieldSave));
    if(activity::binding(room)) {
        State s;
        return source && hud(s) && (s.slots&(1u<<slot)) && source==activePage(slot);
    }
    if(slot!=TimerSlot) return false;
    if(room==duty::Room)
        return duty::scorePage(source) && scene()==Scene::Chateau;
    if(!clockText(source)) return false;
    const auto id=scene();
    return id==Scene::Ruins || id==Scene::Interior;
}
bool jumpPrompt(unsigned slot,uintptr_t source) {
    return slot==4 && source && source<=UINTPTR_MAX-11 && field() &&
        read<uint16_t>(source+3)==0x360b && read<uint8_t>(source+10,1)==0 && scene()==Scene::Ruins;
}
void timingCue(float hz,unsigned epoch,ULONGLONG queuedAt) {
    if(installed && hz && GetTickCount64()-queuedAt<=100) navAudioTimingBeep(hz,epoch,Setting::MissionCues);
}
void observe(bool active) {
    if(!installed || !nativeGameThread()) return;
    State now;now.epoch=generation();
    if(active && field() && !banner(now) && !hud(now,true) && last.kind==Kind::Duty &&
       last.epoch==now.epoch && read<uint16_t>(target(Ffx2Only::FieldSave))==duty::Room) {
        uintptr_t chunk=0;
        if(scene(&chunk)==Scene::Chateau && duty::finished(chunk,last.duty,now.duty)) {
            if(last.duty.round<15) {
                ++serial;
                now.kind=Kind::Duty;
                if(!submit(now,false)) return;
            }
            // Keep the final receipt valid until the next presentation.
            last={};last.epoch=now.epoch;
            return;
        }
    }
    const bool changed=now.epoch!=last.epoch || now.kind!=last.kind || now.scene!=last.scene || now.chunk!=last.chunk ||
        (now.kind==Kind::Activity && now.activity.mode!=last.activity.mode) ||
        (now.kind==Kind::Duty && now.duty.round<last.duty.round);
    if(changed) {
        ++serial;
        if(last.kind==Kind::Story || last.kind==Kind::Activity) ++focusSerial;
        navAudioCancelGagazetBeep();
    }
    if(now.kind!=Kind::None && (changed || now.kind==Kind::Duty || now.kind==Kind::Story || now.kind==Kind::Activity || (now.kind==Kind::Time && crossed(now))) &&
       !submit(now,false,changed)) return;
    last=now;
}
void prepare(const speechq::Header& header,const std::wstring& owned) {
    Notice n;
    if(!speechq::ownedSnapshot(header,owned,n) || n.serial!=serial.load()) return;
    std::wstring text;
    float tone=0;
    bool interrupt=n.requested;
    // The map request can announce the frozen value before the new room
    // restores it. Remember only accepted automatic speech on this worker.
    static struct {Scene scene;unsigned epoch,seconds;bool fraction;} timer{};
    switch(n.kind) {
    case Kind::Activity:
        if(n.revision!=focusSerial.load()) return;
        if((n.activity.mode==activity::Mode::Board || n.activity.mode==activity::Mode::Chase ||
           n.activity.mode==activity::Mode::Tower) && GetTickCount64()-header.queuedAt>100) return;
        text=activity::describe(n.activity,n.before,n.requested,tone);
        interrupt=interrupt || n.before.mode==n.activity.mode;
        break;
    case Kind::Story:
        if(n.revision && n.revision!=focusSerial.load()) return;
        if(n.story.mode==story::Mode::Gate && GetTickCount64()-header.queuedAt>100) return;
        text=story::describe(n.story,n.previous,n.requested,tone);
        interrupt=interrupt || (n.story.queryable() && n.story.mode==n.previous.mode && !n.story.played);
        break;
    case Kind::Start:timer={};text=L"Mission time.";break;
    case Kind::Complete:text=L"Mission complete.";break;
    case Kind::Time:
        if(!n.requested && timer.scene!=Scene::None && timer.scene!=n.scene &&
           timer.epoch+1==header.generation && timer.seconds==n.seconds &&
           (n.seconds || timer.fraction==n.fraction)) return;
        // Rooms and battles restore the expired clock. Expiry speaks once
        // per mission; T still repeats it.
        if(!n.requested && timer.scene!=Scene::None && !timer.seconds && !timer.fraction &&
           !n.seconds && !n.fraction) return;
        text=L"Mission timer. "+activity::remaining(n.seconds,n.fraction);
        tone=activity::urgency(n.seconds,n.fraction);
        break;
    case Kind::Duty:
        if(!n.requested && !n.duty.opening && !n.duty.scored && n.duty.focusSerial!=focusSerial.load()) return;
        text=duty::describe(n.duty,n.requested,tone);
        break;
    default:return;
    }
    if(!n.requested) timingCue(tone,header.generation,header.queuedAt);
    const auto producer=n.kind==Kind::Activity?"ffx2-activity":
        n.kind==Kind::Story?"ffx2-story":n.kind==Kind::Duty?"ffx2-duty-calls":"ffx2-gagazet";
    auto output=header;
    output.ticketSource=&serial;output.ticket=n.serial;
    if(n.revision) {output.ticketSource=&focusSerial;output.ticket=n.revision;}
    if(n.kind==Kind::Duty && !n.requested && !n.duty.opening && !n.duty.scored) {
        output.ticketSource=&focusSerial;output.ticket=n.duty.focusSerial;
    }
    if(!text.empty() && speechq::emitOwned(std::move(text),output,producer,false,interrupt) &&
       n.kind==Kind::Time && !n.requested) timer={n.scene,header.generation,n.seconds,n.fraction};
}
bool install() {
    // Existing PInput and field dialogue hooks own all native entry points.
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    speechq::registerDomain(speechq::Ffx2MissionDomain,prepare,nullptr);
    installed=true;
    return true;
}
}
#endif
