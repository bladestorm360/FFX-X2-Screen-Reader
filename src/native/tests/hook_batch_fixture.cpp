#include "../events.hpp"
#include "../hook_calls.hpp"
#include "../log_capture.hpp"
#include "../resource_reset.hpp"
#include <MinHook.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ffx {
uintptr_t address(unsigned rva) { return rva; }
bool copy(uintptr_t p,void* out,size_t length) {
    __try { memcpy(out,reinterpret_cast<void*>(p),length); return true; }
    __except(1) { return false; }
}
unsigned generation() { return 1; }
void log(const char*,...) {}
}
namespace {
// 0x46fed0 is a resource-loading call. Readers rely on it to pause during
// loads, so the batch must still refuse to run without it.
constexpr unsigned ResourceRva=0x46fed0,OrdinaryRva=20,BadRva=21;
unsigned entered=0;
bool applyFailedLogged=false;
unsigned withdrawalLogs=0;
void captureLog(const ffx::LogCapture& packet) noexcept {
    if(std::strstr(packet.format.data(),"batch apply failed")) applyFailedLogged=true;
    if(std::strstr(packet.format.data(),"hook withdrawal")) ++withdrawalLogs;
}
void check(bool ok,const char* why) {
    if(!ok) { std::fprintf(stderr,"FAIL: %s\n",why); std::exit(1); }
}
// Distinct bodies keep the linker from folding the listeners into one.
template<unsigned N> void listener(ffx::Event&) { entered|=1u<<N; }
__declspec(noinline) int __cdecl ping(int value) { volatile int result=value; return result+1; }
uintptr_t uncommitted() {
    // Reserved but never committed: the same check a stale or wrong address fails.
    return reinterpret_cast<uintptr_t>(VirtualAlloc(nullptr,0x1000,MEM_RESERVE,PAGE_NOACCESS));
}
void* codePage() {
    // push ebp; mov ebp,esp; mov eax,[ebp+8]; inc eax; pop ebp; ret
    static const unsigned char body[]={0x55,0x8b,0xec,0x8b,0x45,0x08,0x40,0x5d,0xc3};
    void* page=VirtualAlloc(nullptr,0x1000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);
    if(page) memcpy(page,body,sizeof(body));
    return page;
}
void withdrawalFailures() {
    using Body=int(__cdecl*)(int);
    check(MH_Initialize()==MH_OK,"initialize withdrawal recovery batch");
    void* target=codePage();
    ffx::HookListener added;
    check(target && ffx::attachHook({reinterpret_cast<uintptr_t>(target),OrdinaryRva,listener<0>,nullptr},added),
        "register a removable target");
    ffx::logCaptureHandler.store(&captureLog);
    check(MH_EnableHook(target)==MH_OK,"patch the target before simulating the removal failure");
    unsigned char patched[9]{};
    std::memcpy(patched,target,sizeof patched);
    check(VirtualFree(target,0x1000,MEM_DECOMMIT)!=0,"decommit the patched target to make removal fail");
    check(ffx::withdrawHook(added) && withdrawalLogs==1,
        "withdrawal recovers by queuing a disable and logs it once");
    check(VirtualAlloc(target,0x1000,MEM_COMMIT,PAGE_EXECUTE_READWRITE)==target,"restore the target before apply");
    std::memcpy(target,patched,sizeof patched);
    check(ffx::enableHooks(),"a recoverable removal failure leaves the rest of the batch usable");
    check(static_cast<unsigned char*>(target)[0]==0x55 && reinterpret_cast<Body>(target)(1)==2,
        "batch apply restores the refused target's unpatched code");
    ffx::discardHooks();
    check(VirtualFree(target,0,MEM_RELEASE)!=0,"release the restored fixture page");

    check(MH_Initialize()==MH_OK,"initialize unrecoverable withdrawal batch");
    target=codePage();
    check(target && ffx::attachHook({reinterpret_cast<uintptr_t>(target),OrdinaryRva,listener<0>,nullptr},added),
        "register a target before losing its MinHook record");
    check(MH_RemoveHook(target)==MH_OK,"remove the record outside the hook registry");
    check(!ffx::withdrawHook(added) && withdrawalLogs==2,
        "withdrawal reports once when both MinHook operations fail");
    check(!ffx::applyAddedHooks() && !ffx::enableHooks(),"batch refuses to apply after a failed withdrawal");
    ffx::logCaptureHandler.store(nullptr);
    check(VirtualFree(target,0,MEM_RELEASE)!=0,"release the missing target's fixture page");
}
}
int main() {
    if(!ffx::observeGameThread()) return 1;
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    withdrawalFailures();
    check(MH_Initialize()==MH_OK,"initialize hooks");
    check(ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<0>,nullptr),"ordinary hook");
    check(!ffx::hookAddress(uncommitted(),BadRva,listener<1>,nullptr),"an unavailable hook target is reported");
    check(ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<1>,nullptr) &&
        ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<2>,nullptr) &&
        ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<3>,nullptr) &&
        ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<4>,nullptr) &&
        ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<5>,nullptr) &&
        ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<6>,nullptr) &&
        ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<7>,nullptr),"listeners fill one target");
    check(ffx::enableHooks(),"one bad target does not discard the batch");
    check(ping(1)==2 && entered==(1u<<ffx::NativeListenerLimit)-1,"the remaining hooks and listeners run");
    ffx::discardHooks();

    check(MH_Initialize()==MH_OK,"initialize second batch");
    check(!ffx::hookAddress(uncommitted(),ResourceRva,listener<0>,nullptr),"an unavailable resource scope target is reported");
    check(!ffx::enableHooks(),"a batch without its resource scope hook is refused");
    ffx::discardHooks();

    // A ninth listener on one target is a code error and still refuses the batch.
    check(MH_Initialize()==MH_OK,"initialize third batch");
    bool registered=true;
    for(unsigned i=0;i<ffx::NativeListenerLimit;++i) {
        static ffx::Handler const handlers[]={listener<0>,listener<1>,listener<2>,listener<3>,listener<4>,listener<5>,listener<6>,listener<7>};
        registered=registered && ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,handlers[i],nullptr);
    }
    check(registered && !ffx::hookAddress(reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<8>,nullptr),"a listener past the limit is reported");
    check(!ffx::enableHooks(),"a listener past the limit refuses the batch");

    // A reader group that fails part way withdraws its queued listeners: a
    // shared target keeps its other listeners and an emptied target leaves
    // the batch. Enabled listeners cannot be withdrawn.
    check(MH_Initialize()==MH_OK,"initialize group batch");
    entered=0;
    const auto shared=reinterpret_cast<uintptr_t>(ping);
    void* page=codePage();
    const auto emptied=reinterpret_cast<uintptr_t>(page);
    ffx::HookListener original;
    check(page && ffx::attachHook({shared,OrdinaryRva,listener<0>,nullptr},original),
        "register a listener outside the reader group");
    const auto refused=uncommitted();
    const std::array<ffx::HookRequest,5> group{{
        {shared,OrdinaryRva,listener<0>,nullptr},
        {shared,OrdinaryRva,listener<1>,nullptr},
        {emptied,BadRva,listener<2>,nullptr},
        {emptied,BadRva,listener<2>,nullptr},
        {refused,BadRva,listener<3>,nullptr},
    }};
    check(refused && !ffx::hookGroup(group),"a later failure refuses the whole reader group");
    check(static_cast<unsigned char*>(page)[0]==0x55,"the new target stays unpatched after group withdrawal");
    check(ffx::enableHooks(),"the batch enables without the withdrawn group");
    using Body=int(__cdecl*)(int);
    check(ping(1)==2 && reinterpret_cast<Body>(page)(1)==2 && entered==1u,"only the kept listener runs");
    check(static_cast<unsigned char*>(page)[0]==0x55,"the batch enables no detour for the withdrawn target");
    check(!ffx::withdrawHook(original),"an enabled listener is never withdrawn");
    check(VirtualFree(page,0,MEM_RELEASE)!=0,"release the withdrawn target");
    check(VirtualFree(reinterpret_cast<void*>(refused),0,MEM_RELEASE)!=0,"release the refused target");
    ffx::discardHooks();

    // MH_ApplyQueued fails part way when a queued target is released after it
    // was registered: MinHook patches ping first, then cannot unprotect the
    // released page. The live part of the batch must be disabled again, and
    // MinHook must stay initialized so no trampoline is freed under a bridge.
    check(MH_Initialize()==MH_OK,"initialize fourth batch");
    entered=0;
    void* released=codePage();
    check(released!=nullptr,"allocate a code page");
    check(ffx::attachHook({reinterpret_cast<uintptr_t>(ping),OrdinaryRva,listener<0>,nullptr},original) &&
        ffx::hookAddress(reinterpret_cast<uintptr_t>(released),BadRva,listener<1>,nullptr),"register a live and a doomed target");
    check(VirtualFree(released,0,MEM_RELEASE)!=0,"release the doomed target");
    ffx::logCaptureHandler.store(&captureLog);
    check(!ffx::enableHooks() && applyFailedLogged,"a failed batch apply is reported");
    ffx::logCaptureHandler.store(nullptr);
    check(ping(1)==2 && entered==0,"the part of the batch that went live is disabled again");
    check(MH_Initialize()==MH_ERROR_ALREADY_INITIALIZED,"MinHook stays initialized after a failed apply");
    ffx::discardHooks();
    check(MH_Initialize()==MH_ERROR_ALREADY_INITIALIZED,"startup cleanup leaves a partially active batch's storage resident");
    check(!ffx::withdrawHook(original),"a retained partial batch never frees a stub");
    std::puts("PASS: hook batch, group ownership, and withdrawal failure recovery.");
}
