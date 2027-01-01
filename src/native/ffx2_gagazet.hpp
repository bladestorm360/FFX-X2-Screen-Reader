#pragma once
#if FFX2_SUPPORT
#include <cstdint>

namespace ffx::x2gagazet {
bool install();
void observe(bool active);
bool reviewAvailable();
bool reviewHud();
bool ownsHud(unsigned slot,std::uintptr_t source);
bool jumpPrompt(unsigned slot,std::uintptr_t source);
void timingCue(float frequency,unsigned epoch,std::uint64_t capturedAt);
}
#endif
