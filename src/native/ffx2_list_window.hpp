#pragma once
// Shared by the FFX-2 menu list readers: the focused row of a list window,
// the last row spoken for one window, and all-or-nothing hook installation.
// Native owner only.
#if FFX2_SUPPORT
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include "speech_domains.hpp"
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace ffx::ffx2menu {
// List windows: phase +0x28, columns +0x45, signed focus +0x48, row word
// +0x4c, column base indexes +0x5c, row count +0x98.
constexpr std::size_t ListWindowBytes=0x9c;

inline std::uint32_t windowDword(const std::uint8_t* bytes,std::size_t at) {
    std::uint32_t value=0;std::memcpy(&value,bytes+at,sizeof value);return value;
}

// The game forwards help only for focus >= 0 (0x37ebec), then clamps it to
// the column count. Each column has its own base index at +0x5c.
inline bool listRowIndex(const std::uint8_t* window,unsigned limit,unsigned& index) {
    const auto focus=static_cast<std::int8_t>(window[0x48]);
    const unsigned columns=window[0x45];
    std::int16_t row=0;std::memcpy(&row,window+0x4c,sizeof row);
    const auto count=windowDword(window,0x98);
    if(focus<0 || columns<1 || columns>2 || row<0 || !count) return false;
    const unsigned column=std::min<unsigned>(static_cast<unsigned>(focus),columns-1);
    index=windowDword(window,0x5c+4*column)+2u*static_cast<unsigned>(row);
    return index<count && index<limit;
}

// The last row spoken for one window. The window is an identity only. A new
// epoch, a new window or the first live observation speaks again.
struct ListVisit {
    uintptr_t window=0;
    unsigned epoch=0,row=0,id=0;
    std::uint64_t state=0;
    bool same(uintptr_t w,unsigned e,bool arrival,unsigned r,unsigned i,std::uint64_t s) const {
        return !arrival && window && window==w && epoch==e && row==r && id==i && state==s;
    }
};

struct InputHook {Ffx2Only name;const std::uint8_t* prologue;std::size_t bytes;Handler before,after;};
constexpr std::size_t MaxPrologueBytes=16;

// Checks every prologue before installing any hook, so a changed executable
// installs none of the group, and a failed attach withdraws the earlier ones.
// `refused` is a log format taking the RVA.
template<std::size_t N>
bool attachInputHooks(const InputHook (&hooks)[N],const char* refused) {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    for(const auto& hook:hooks) {
        std::uint8_t actual[MaxPrologueBytes]{};
        if(hook.bytes>sizeof actual || !copy(address(0)+ffx2Rva(hook.name),actual,hook.bytes) ||
           std::memcmp(actual,hook.prologue,hook.bytes)) {
            if(refused) recordLog(refused,ffx2Rva(hook.name));
            return false;
        }
    }
    std::array<HookRequest,N> group{};
    for(std::size_t i=0;i<N;++i) {
        const auto rva=ffx2Rva(hooks[i].name);
        group[i]={address(0)+rva,ffx2HookId(rva),hooks[i].before,hooks[i].after};
    }
    return hookGroup(group);
}

template<std::size_t N>
bool installInputHooks(const InputHook (&hooks)[N],unsigned domain,speechq::DomainHandler prepare,const char* refused) {
    // The worker starts only for a complete group, so no partial set of
    // callbacks feeds it.
    if(!attachInputHooks(hooks,refused)) return false;
    speechq::registerDomain(domain,prepare,nullptr);
    return true;
}
}
#endif
