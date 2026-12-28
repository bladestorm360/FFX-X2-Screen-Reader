#include "../ffx2_focus_image.hpp"
// Synthetic module memory; exercise the production dispatcher observer and worker.
#include "../events.hpp"
#include "../profile.hpp"
#include "../speech_domains.hpp"
#include "../log_capture.hpp"
#include <cstdio>
#include <cstring>
#include <map>

namespace {
using ffx::ffx2menu::FocusCode;
constexpr uintptr_t Exe=0x400000,Module=0x20000000,Table=Module+0xc248,Mission=0x30000000,MissionTable=Mission+0x9200;
int checks=0,failures=0;
unsigned epoch=7,emissions=0,refusals=0,imageQueries=0,captures=0;
bool nativeOwner=true,accept=true,emitAccepted=true;
void (*beforeEmit)()=nullptr;
ffx::Handler enter=nullptr,leave=nullptr;
ffx::speechq::DomainHandler receiver=nullptr;
ffx::speechq::Header capturedHeader{};
std::wstring capturedPacket,spoken;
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
SIZE_T WINAPI fixtureVirtualQuery(LPCVOID at,PMEMORY_BASIC_INFORMATION info,SIZE_T) {
    ++imageQueries;check(nativeOwner,"module query stays on native owner");
    const auto query=reinterpret_cast<uintptr_t>(at);
    if(query!=Table && query!=MissionTable) return 0;
    info->State=MEM_COMMIT;info->Type=MEM_IMAGE;info->AllocationBase=reinterpret_cast<void*>(query==Table?Module:Mission);
    return sizeof(*info);
}
void drain() {
    nativeOwner=false;
    auto packetToDrain=std::move(capturedPacket);capturedPacket.clear();
    const auto headerToDrain=capturedHeader;
    if(receiver && !packetToDrain.empty()) receiver(headerToDrain,packetToDrain);
    nativeOwner=true;
}
void tick(unsigned cursor,unsigned mode=1) {
    ffx::Event e;e.epoch=epoch;e.args[0]=mode;
    if(enter) enter(e);
    put(Module+0xc504,cursor);
    if(leave) leave(e);
}
void expect(const wchar_t* text,const char* name) {
    spoken.clear();drain();check(spoken==text,name);
}
}
namespace ffx {
uintptr_t address(unsigned rva) {return Exe+rva;}
unsigned generation(){return epoch;}
bool copy(uintptr_t source,void* out,size_t count) {
    check(nativeOwner,"worker never reads native memory");
    for(const auto& entry:memory) if(source>=entry.first && source-entry.first<=entry.second.size() &&
        count<=entry.second.size()-(source-entry.first)) {
        std::memcpy(out,entry.second.data()+source-entry.first,count);return true;
    }
    return false;
}
bool hookAddress(uintptr_t target,unsigned id,Handler before,Handler after) {
    check(target==Exe+0x2214e0 && id==ffx2HookId(0x2214e0),"hook uses verified executable dispatcher");
    enter=before;leave=after;return true;
}
void formatLogCapture(LogCapture&,char*,size_t){}
namespace speechq {
void registerDomain(unsigned,DomainHandler fn,DomainReset){receiver=fn;}
bool captureDomain(unsigned,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned current) {
    check(nativeOwner,"native observer captures owned POD");
    ++captures;
    if(!accept)return false;
    capturedPacket.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));capturedHeader.generation=current;return true;
}
bool emitOwned(std::wstring text,const Header& anchor,const char*,bool,bool) {
    check(!nativeOwner,"only preparation emits speech");
    if(beforeEmit) {const auto callback=beforeEmit;beforeEmit=nullptr;callback();}
    if(!emitAccepted) return false;
    if(anchor.generation!=epoch || (anchor.ticketSource && anchor.ticketSource->load()!=anchor.ticket)) return false;
    spoken=std::move(text);++emissions;return true;
}
}
}
#define VirtualQuery fixtureVirtualQuery
#include "../ffx2_title_reader.cpp"
#undef VirtualQuery

int main(int argc,char** argv) {
    using namespace ffx;
    nativeProfile=NativeProfile::Reference;
    check(!installFfx2Title() && !enter && !receiver,"FFX never installs the title observer");
    nativeProfile=NativeProfile::Ffx2;
    // Relocated instruction operands, not preferred-base addresses.
    putSignature(Exe+0x2214e0,FocusCode::TitleEntry);put(Exe+0x2214e4,Exe+0xa11f5c);
    putSignature(Exe+0x221538,FocusCode::TitleDispatch);
    put(Exe+0xa11f5c,5u);put(Exe+0xa11f58,Table);put(Table+0x10,Module+0x6800);
    put(Exe+ffx2Rva(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    put(Exe+ffx2Rva(Ffx2Only::StoryMode),0u);
    put(Module,std::uint16_t{0x5a4d});put(Module+0x3c,0x100u);
    put(Module+0x100,0x4550u);put(Module+0x104,std::uint16_t{0x14c});
    put(Module+0x150,0xb81000u);
    for(auto rva:{0x8473u,0x84f9u}) {
        putSignature(Module+rva,FocusCode::MainStore);put(Module+rva+2,Module+0xc504);
        putSignature(Module+rva+6,FocusCode::MainCall);
    }
    putSignature(Module+0x6c7b,FocusCode::MainChoice);
    put(Module+0x1705f0,0u);put(Module+0x170640,0u);put(Module+0x170608,0u);
    put(Module+0xc664,-1);put(Module+0x170634,0u);put(Module+0x970690,0u);
    logCaptureHandler=[](const LogCapture& value) noexcept {
        if(std::strstr(value.format.data(),"refused")) ++refusals;
        if(std::strstr(value.format.data(),"image/signature"))
            check(!nativeOwner,"title diagnostics run on the worker");
    };
    if(argc==2) {
        if(!std::strcmp(argv[1],"dispatcher")) {
            memory[Exe+0x221538][0]=0x90;
            check(!installFfx2Title() && !enter,"bad dispatcher never hooks");
        } else {
            if(!std::strcmp(argv[1],"image")) put(Module+0x150,0xb82000u);
            if(!std::strcmp(argv[1],"writer")) memory[Module+0x84f9][0]=0x90;
            if(!std::strcmp(argv[1],"operand")) put(Module+0x8475,Module+0xc508);
            check(installFfx2Title(),"dispatcher can precede late DLL qualification");
            put(Module+0x170640,1u);put(Module+0x170608,1u);
            tick(0);tick(1);expect(L"","mismatched DLL never speaks");
        }
        check(refusals==1,"identity mismatch logs once");
        std::printf("FFX-2 title identity %s: %d checks, %d failures.\n",argv[1],checks,failures);
        return failures?1:0;
    }
    check(installFfx2Title() && enter && leave && receiver,"title observer installs");
    if(!enter || !leave || !receiver) return 1;
    tick(1);expect(L"","initial animation stays silent");
    put(Module+0x170640,1u);put(Module+0x170608,1u);
    tick(1);expect(L"Load Game","first interactive focus is spoken");
    tick(1);expect(L"","idle focus does not repeat");
    tick(0);expect(L"New Game","Down wraps to New Game");
    tick(1);expect(L"Load Game","Up wraps to Load Game");
    ++epoch;tick(1);expect(L"","completed focus survives an unrelated epoch change");
    put(Module+0xc664,0);tick(1);expect(L"","Load transition stays silent");
    put(Exe+0xa11f5c,0u);tick(0);expect(L"","inactive dispatcher stays silent");
    put(Exe+0xa11f5c,5u);put(Module+0xc664,-1);
    ++epoch;tick(1);expect(L"Load Game","Load return announces restored focus across epochs");
    tick(1);expect(L"","idle after Load return does not repeat");
    tick(0);expect(L"New Game","movement after Load return speaks");
    tick(1,0);expect(L"","non-update dispatch stays silent");
    tick(1);put(Module+0xc504,0u);expect(L"Load Game","queued row survives native memory reuse");
    accept=false;tick(0);expect(L"","queue pressure has no speech fallback");
    accept=true;tick(0);expect(L"New Game","queue pressure retries next update without waiting");
    tick(1);++epoch;expect(L"","retired capturedPacket never speaks");
    tick(1);expect(L"Load Game","retired pending row retries without another cursor move");
    emitAccepted=false;tick(0);expect(L"","worker refusal produces no speech");
    const auto refusedCaptures=captures;
    for(unsigned idle=0;idle<8;++idle) {tick(0);expect(L"","refused focus stays silent while idle");}
    check(captures==refusedCaptures,"emitOwned refusal does not recapture unchanged focus");
    emitAccepted=true;tick(0);expect(L"","settled refusal stays silent when speech resumes");
    check(captures==refusedCaptures,"resuming speech does not recapture settled focus");
    tick(1);
    beforeEmit=[] {nativeOwner=true;tick(0);nativeOwner=false;};
    expect(L"","ticket swap after preparation check rejects superseded output");
    expect(L"New Game","replacement ticket still emits after old completion receipt");
    tick(0);expect(L"","replacement completion stays settled");
    tick(1);put(Module+0xc664,0);tick(1);++epoch;
    expect(L"","Load departure cancels pending title output");
    put(Module+0xc664,-1);tick(1);expect(L"Load Game","return announces fresh focus after a retired pending row");
    tick(0);expect(L"New Game","changed focus after pending Load return speaks");
    put(Module+0xc664,0);tick(0);++epoch;
    put(Module+0xc664,-1);tick(1);expect(L"Load Game","changed cursor on Load return speaks");
    tick(0);expect(L"New Game","focus before restart");
    tick(1);accept=false;tick(0);accept=true;
    expect(L"","failed replacement cancels older pending focus");
    tick(1);expect(L"Load Game","return to canceled pending focus rearms after queue pressure");
    tick(0);expect(L"New Game","restore focus before same-base restart");
    // Confirm Load: native +0x85ee starts a 14-frame fade to +0x7a90,
    // which requests overlay teardown. Cancel can then reload the same DLL.
    tick(1);expect(L"Load Game","focus Load before confirmed departure");
    Event load;load.epoch=epoch;load.args[0]=1;enter(load);
    put(Module+0x97294c,0x20u);put(Module+0x9706a8,0xeu);
    put(Module+0x9729ac,Module+0x7a90);put(Module+0xc664,0);leave(load);
    put(Exe+0xa11f58,uintptr_t{0});tick(1);++epoch;
    put(Exe+0xa11f58,Table);put(Module+0x170640,0u);tick(1);
    put(Module+0x170640,1u);put(Module+0xc664,-1);put(Module+0x97294c,0u);
    tick(1);expect(L"Load Game","confirmed Load cancel restores focus across DLL teardown and restart");
    tick(1);expect(L"","restored focus speaks once");
    put(Module+0x170640,0u);tick(1);put(Module+0x170640,1u);
    tick(1);expect(L"Load Game","movie restart still announces the focused row");
    const auto reloadLoad=[&](unsigned restored) {
        tick(0);drain();tick(1); // Leave Load output pending when confirmed.
        Event confirm;confirm.epoch=epoch;confirm.args[0]=1;enter(confirm);
        put(Module+0x97294c,0x20u);put(Module+0xc664,0);leave(confirm);
        expect(L"","confirmed departure drops pending Load speech");
        put(Exe+0xa11f58,uintptr_t{0});tick(1);++epoch;
        put(Exe+0xa11f58,Table);put(Module+0x170640,0u);tick(restored);
        put(Module+0x170640,1u);put(Module+0xc664,-1);put(Module+0x97294c,0u);
        tick(restored);
    };
    reloadLoad(0);expect(L"New Game","changed cursor on reloaded Load return speaks");
    reloadLoad(1);expect(L"Load Game","unchanged cursor on reloaded Load return speaks");
    tick(0);expect(L"New Game","movement after reloaded Load return speaks");
    put(Module+0x170640,0u);tick(0);expect(L"","reloaded title waits for native start");
    put(Module+0x170640,1u);tick(0);expect(L"New Game","same-base restart announces unchanged focus");
    // The native start can finish inside the observed callback.
    put(Module+0x170640,0u);
    Event restart;restart.epoch=epoch;restart.args[0]=1;enter(restart);
    put(Module+0x170640,1u);leave(restart);
    expect(L"New Game","before/after native start announces unchanged focus");
    put(Exe+0xa11f58,uintptr_t{0});tick(0);expect(L"","null dispatch table invalidates title visit");
    put(Exe+0xa11f58,Table);tick(0);expect(L"New Game","same table address reload announces focus");
    put(Exe+0xa11f58,Table+0x100);tick(0);expect(L"","other overlay stays silent");
    put(Exe+0xa11f58,Table);tick(0);expect(L"New Game","return from other overlay announces focus");
    tick(99);expect(L"","out-of-range cursor stays silent");
    tick(2);expect(L"","native skipped spacer stays silent");
    tick(3);expect(L"","extra row absent in two-row mode");
    put(Module+0x1705f0,1u);tick(3);expect(L"New Game Plus","cleared-save row speaks New Game Plus");
    tick(3);expect(L"","held New Game Plus row does not repeat");
    put(Module+0x970690,1u);tick(0);expect(L"New Game","ordinary input ignores transition-only busy flag");
    put(Module+0x170634,1u);put(Module+0x17062c,2u);
    tick(1);expect(L"","transition branch requires busy flag clear even at final stage");
    put(Module+0x170634,0u);
    put(Module+0x970690,0u);put(Module+0xc664,1);tick(0);expect(L"","fade-in stays silent");
    put(Module+0xc664,-1);put(Exe+ffx2Rva(Ffx2Only::LastMissionFlag),std::uint8_t{1});
    tick(1);expect(L"Load Game","Last Mission title speaks its cursor");
    put(Exe+ffx2Rva(Ffx2Only::LastMissionFlag),std::uint8_t{0});
    tick(0);expect(L"New Game","main story title still speaks after Last Mission");
    put(Module+0x170634,1u);put(Module+0x17062c,1u);
    tick(0);expect(L"","pending transition stays silent");
    put(Module+0x17062c,2u);tick(1);expect(L"Load Game","completed transition becomes interactive");
    tick(0);expect(L"New Game","transition completion permits movement");
    for(unsigned i=0;i<20;++i) {
        tick((i+1)%2);expect(i%2?L"New Game":L"Load Game","rapid alternating actions each publish focus");
    }
    put(Module+0x1705f0,~0u);tick(1);expect(L"","malformed row mode stays silent");
    put(Module+0x1705f0,0u);
    memory[Module+0x8473][0]=0x90;tick(0);expect(L"","changed writer fails closed");
    tick(1);check(refusals==1,"changed image reports only once");
    check(imageQueries==7,"module resolution occurs only on table changes");
    // Last Mission title: magic_0354 (table +9200, update +6270, cursor +9270).
    put(Mission,std::uint16_t{0x5a4d});put(Mission+0x3c,0x100u);
    put(Mission+0x100,0x4550u);put(Mission+0x104,std::uint16_t{0x14c});put(Mission+0x150,0x86e000u);
    for(auto rva:{0x6932u,0x696eu}) {putSignature(Mission+rva,FocusCode::MissionStore);put(Mission+rva+1,Mission+0x9270);}
    putSignature(Mission+0x68f2,FocusCode::MissionGate);put(Mission+0x68f4,Mission+0x9248);
    put(Mission+0x9248,-1);put(Mission+0x9270,1u);
    put(Exe+0xa11f58,MissionTable);put(MissionTable+0x10,Mission+0x6270);
    put(Exe+ffx2Rva(Ffx2Only::LastMissionFlag),std::uint8_t{1});
    const auto mission=[&](unsigned cursor) {
        ffx::Event e;e.epoch=epoch;e.args[0]=1;if(enter) enter(e);put(Mission+0x9270,cursor);if(leave) leave(e);
    };
    mission(1);expect(L"Load Game","Last Mission overlay speaks its cursor");
    mission(0);expect(L"New Game","Last Mission Up reaches New Game");
    mission(0);expect(L"","unchanged Last Mission cursor stays silent");
    put(Mission+0x9248,0);mission(1);expect(L"","a chosen Last Mission action is not focus");
    put(Mission+0x9248,-1);mission(1);expect(L"Load Game","returning to input speaks again");
    memory[Mission+0x6932][0]=0x90;mission(0);expect(L"","changed Last Mission writer fails closed");
    std::printf("FFX-2 title reader fixture: %d checks, %d failures.\n",checks,failures);
    return failures?1:0;
}
