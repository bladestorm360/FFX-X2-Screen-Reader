#pragma once

namespace ffx::keyboardScan {
// DirectInput and Win32 spell these Japanese-106 keys differently.
// The window fallback and mod hotkey observer use opposite directions.
inline constexpr struct {unsigned direct,physical;} japanese106[]={
    {DIK_CIRCUMFLEX,0x0d}, {DIK_AT,0x1a}, {DIK_LBRACKET,0x1b}, {DIK_COLON,0x28},
    {DIK_KANJI,0x29}, {DIK_RBRACKET,0x2b}, {DIK_BACKSLASH,0x73}
};
inline unsigned physical(unsigned direct,bool japanese) {
    if(japanese) for(const auto& key:japanese106) if(key.direct==direct) return key.physical;
    return direct;
}
inline unsigned direct(unsigned physical,bool japanese) {
    if(japanese) for(const auto& key:japanese106) if(key.physical==physical) return key.direct;
    return physical;
}
}
