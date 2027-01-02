#pragma once
#if FFX2_SUPPORT
#include "events.hpp"
#include "speech_domains.hpp"

namespace ffx::lm {
inline constexpr uint8_t ObjectCode[]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57};
inline constexpr uint8_t LookupCode[]={0x55,0x8b,0xec,0xff,0x75,0x10,0x8b,0x45,0x08};
void messageSignature(uint8_t*);
void observe(Event&);
void beforePanel(Event&);
void afterPanel(Event&);
void retireMenu();
bool prepareMenu(const speechq::Header&,const std::wstring&);
}
#endif
