#pragma once
#if FFX2_SUPPORT
#include "runtime.hpp"
#include <array>

namespace ffx::ffx2menu {
enum class FocusCode {
    MainStore, MainCall, MainChoice, MissionGate, TitleEntry, TitleDispatch, MissionStore, SystemHelp, SystemVisibility, TopMenuUpdate
};
struct FocusSignature {unsigned size;uint64_t digest;};
// Compact identities for the already qualified executable or overlay.
// Relocated operands are checked independently against their owning image.
inline constexpr FocusSignature FocusSignatures[]={
    {2,0x09fd5707b671430bull}, // MainStore
    {2,0x0a99f607b6f693daull}, // MainCall
    {10,0x9d5f723cceb3e964ull}, // MainChoice
    {2,0x09e90b07b66018ddull}, // MissionGate
    {4,0xe1e4ccf38b754702ull}, // TitleEntry
    {7,0xffbd35915784abf1ull}, // TitleDispatch
    {1,0xaf641e4c86025cb2ull}, // MissionStore
    {7,0xafef0121bb94318dull}, // SystemHelp
    {9,0x43bd03301bc89dafull}, // SystemVisibility
    {6,0x1a547c9048cb1741ull}, // TopMenuUpdate
};
constexpr FocusSignature focusSignature(FocusCode code) {
    return FocusSignatures[static_cast<unsigned>(code)];
}
#ifdef FFX2_SYNTHETIC_FOCUS_IMAGE
constexpr uint8_t fixtureCodeByte(FocusCode code,unsigned offset) {
    return static_cast<uint8_t>(0x20+static_cast<unsigned>(code)*11+offset);
}
#endif
inline bool focusCodeMatches(uintptr_t target,FocusCode code) {
    const auto signature=focusSignature(code);
    std::array<uint8_t,10> bytes{};
    if(!copy(target,bytes.data(),signature.size)) return false;
    uint64_t actual=14695981039346656037ull;
    auto expected=signature.digest;
#ifdef FFX2_SYNTHETIC_FOCUS_IMAGE
    expected=14695981039346656037ull;
    for(unsigned i=0;i<signature.size;++i) expected=(expected^fixtureCodeByte(code,i))*1099511628211ull;
#endif
    for(unsigned i=0;i<signature.size;++i) actual=(actual^bytes[i])*1099511628211ull;
    return actual==expected;
}
}
#endif
