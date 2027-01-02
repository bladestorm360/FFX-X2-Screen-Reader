#pragma once
#if FFX2_SUPPORT
#include "airship_destinations_data.hpp"
#include "profile.hpp"
#include "runtime.hpp"

namespace ffx::celsius {
constexpr unsigned LayerSize=0xc0,LayerLimit=128;
// Same table used by show (0x3ce450), set variant (0x3ce580) and
// apply variant (0x3cdb40). A failed flag read is never an absent hotspot.
struct Layers {
    uintptr_t base=0;
    bool ready(unsigned minimum=52) {
        const auto root=read<uintptr_t>(address(0)+ffx2Rva(Ffx2Only::FieldGraphics));
        if(!root) return false;
        const auto graphic=read<uintptr_t>(root);
        if(!graphic || graphic>UINTPTR_MAX-12) return false;
        const auto table=read<uintptr_t>(graphic+8);
        if(!table || table>UINTPTR_MAX-12) return false;
        const auto count=read<unsigned>(table+4);
        if(count<minimum || count>LayerLimit) return false;
        base=read<uintptr_t>(table+8);
        return base && base<=UINTPTR_MAX-count*LayerSize;
    }
    uintptr_t layer(unsigned id) const {return base+id*LayerSize;}
    bool shown(unsigned id) const {return !(read<unsigned>(layer(id),1)&1);}
    unsigned variant(unsigned id) const {return read<uint16_t>(layer(id)+0x96,0xffff);}
    unsigned y(unsigned id) const {return read<unsigned>(layer(id)+0x10,~0u);}
};

// English hiku21 layer 11+i, variant i. Reuse identical FFX English rows.
using airshipLabels::map22;
inline constexpr const wchar_t* Names[]={
    map22[2],L"Kilika Island",map22[4],map22[5],L"Mushroom Rock Road",
    L"Djose Temple",map22[7],map22[8],map22[9],L"Macalania Woods",
    L"Bikanel Desert",L"Bevelle",map22[13],map22[14],map22[15],
};

}
#endif
