#pragma once
#if FFX2_SUPPORT
#include "profile.hpp"
#include <cstdint>

namespace ffx::lm {
// Visits Last Mission rules nodes (+0 next, +4 uid, +8 id) until visit
// returns false. Native owner only.
template<class Visit> void walkNodes(Visit visit) {
    auto node=read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::LmNodeHead));
    for(unsigned i=0;i<128 && node && node<=UINTPTR_MAX-0x30;++i) {
        uint32_t links[3]{};
        if(!copy(node,links,sizeof links) || !visit(node,links[1],links[2]&0xffff) || node==links[0]) return;
        node=links[0];
    }
}
// Finds the node with this UID, as 0x600690 does.
inline uintptr_t findNode(uint32_t uid,uint32_t& id) {
    uintptr_t found=0;
    walkNodes([&](uintptr_t node,uint32_t at,uint32_t kind) {
        if(at!=uid) return true;
        found=node;id=kind;
        return false;
    });
    return found;
}
}

#endif
