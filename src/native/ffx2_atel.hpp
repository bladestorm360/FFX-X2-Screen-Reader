#pragma once
#include "runtime.hpp"

namespace ffx::ffx2atel {
inline constexpr uint8_t ShowSpriteCode[]={0x55,0x8b,0xec,0xff,0x75,0x10,0xff,0x75,0x08,0xe8,0x32,0x38,0xff,0xff};
// Read the integer arm of the native argument pop at 0x3288e0 without consuming it.
inline unsigned integer(uintptr_t stack,unsigned depth=0) {
    if(!stack || stack>UINTPTR_MAX-0x68) return ~0u;
    const auto count=read<unsigned>(stack);
    if(count<=depth || count>20 || read<uint8_t>(stack+0x54+count-depth-1)!=1) return ~0u;
    return read<unsigned>(stack+4*(count-depth),~0u);
}
}
