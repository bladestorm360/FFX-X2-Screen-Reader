#pragma once
#if FFX2_SUPPORT
#include "nav_browser.hpp"

namespace ffx {
namespace lm {
inline constexpr uint8_t PopupCode[]={0x55,0x8b,0xec,0x83,0xec,0x14,0x53,0x56,0x57};

// Result printer 0x5f9a20. The probe of 2026-12-22 matched the value with the
// target's HP loss; misses (bits 17-18) never reach the HP writer.
struct Hit {int value;unsigned miss,kind;bool critical;uint32_t object;};
inline Hit unpackHit(uint32_t packed,uint32_t object) {
    const auto value=static_cast<int>(packed&0xffff)-static_cast<int>(packed&0x10000);
    return {value,(packed>>17)&3,(packed>>19)&7,(packed&(1u<<22))!=0,object};
}
}
// Table 8 floor label for a stored floor value (twice the shown floor), or 0.
inline unsigned lmFloorRecord(unsigned raw) {
    if(raw>=2 && raw<=160 && raw%2==0) return raw/2;
    if(raw>=3 && raw<=159 && raw%2) return 100+raw/2;
    return 0;
}
bool installFfx2LastMission();
unsigned lmFloorVisit();
void installLmBrowserWorker();
void retireLmBrowser();
uintptr_t lmDungeon();
void observeLmDungeon(); // Native input owner, before serving pending browser names.
bool lmBrowserAvailable();
bool lmMenuAcceptsInput();
void submitLmBrowser(nav::BrowseAction action,bool adjacent=false);
void pumpLmBrowserName();
}

#endif
