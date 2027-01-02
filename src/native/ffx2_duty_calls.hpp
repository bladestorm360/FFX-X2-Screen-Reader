#pragma once
#if FFX2_SUPPORT
// Duty Calls uses ordinary field text for its objective and reactions.
// The persistent HUD updates the same two value records in place.
#include "ffx2_table_text.hpp"
#include "events.hpp"
#include "profile.hpp"

namespace ffx::duty {
constexpr unsigned Room=88,ScoreSlot=3,ControlSlot=2;
struct Frame {
    unsigned score=0,round=0,spot=0;
};
struct Update {
    Frame frame;
    ffx2text::FieldIconNames::value_type button{};
    unsigned previous=0,focusSerial=0;
    bool opening=false,moved=false,scored=false;
};
inline bool scorePage(uintptr_t source) {
    // US page 7 shows value 1 before value 0. Refuse a different layout.
    return source && source<=UINTPTR_MAX-110 &&
        read<uint16_t>(source+73)==0x3112 && read<uint16_t>(source+102)==0x3012 &&
        read<uint8_t>(source+109,1)==0;
}
inline bool controls(uintptr_t source) {
    return source && source<=UINTPTR_MAX-37 &&
        read<uint16_t>(source+3)==0x400b && read<uint16_t>(source+23)==0x350b &&
        read<uint8_t>(source+36,1)==0;
}
inline bool variable(uintptr_t chunk,unsigned index,unsigned offset) {
    const auto descriptor=chunk+0x4d0+index*8;
    return read<unsigned>(descriptor)==0x5c000000+offset && read<unsigned>(descriptor+4)==1;
}
inline bool capture(uintptr_t chunk,Frame& frame) {
    // Bank six, shared script data. Descriptor 17 drives the displayed
    // selection. Descriptor 16 is the hidden solution and is never sampled.
    if(read<unsigned>(chunk+0x20)!=0xd2d4 || read<unsigned>(chunk+0x30)!=0xb34 ||
       read<unsigned>(chunk+0x88+0x14)!=0x4d0 || !variable(chunk,17,0x30)) return false;
    frame.spot=read<unsigned>(chunk+0xd2d4+0x30,~0u);
    if(frame.spot>8) return false;
    const auto values=read<uintptr_t>((address(0)+ffx2Rva(Ffx2Only::ValueRecords))+ScoreSlot*4);
    if(!values || values>UINTPTR_MAX-32 || read<uint8_t>(values+1)!=0x2c ||
       read<uint8_t>(values+17)!=0x2c) return false;
    frame.score=read<unsigned>(values+4,~0u);
    frame.round=read<unsigned>(values+20,~0u);
    return frame.round<=15 && frame.score<=frame.round*5;
}
inline bool closed(unsigned slot) {
    uintptr_t window=0;
    if(!copy((address(0)+ffx2Rva(Ffx2Only::FieldTextWindows))+4*slot,&window,sizeof window)) return false;
    return !window || read<uint8_t>(window,0xff)==0;
}
// ATEL 8:7 can update the last two numbers and close both windows before
// the next input tick. Only the committed totals that feed those setters
// qualify on this edge. Never infer an outcome from disappearance alone.
inline bool finished(uintptr_t chunk,const Frame& previous,Frame& frame) {
    if(!closed(ControlSlot) || !closed(ScoreSlot) ||
       read<unsigned>(chunk+0x20)!=0xd2d4 || read<unsigned>(chunk+0x88+0x14)!=0x4d0 ||
       !variable(chunk,14,0x20) || !variable(chunk,15,0x24)) return false;
    frame.round=read<unsigned>(chunk+0xd2d4+0x20);
    frame.score=read<unsigned>(chunk+0xd2d4+0x24,~0u);
    frame.spot=previous.spot;
    return frame.round==15 && frame.score>=previous.score && frame.score-previous.score<=5*(15-previous.round);
}
inline void captureButton(Update& update) {
    ffx2text::FieldIconNames icons{};
    const auto action=ffx2text::fieldIconAction(0x35);
    if(action>=0 && captureFfx2Icon(0x35,icons)) update.button=icons[action];
}
// Sole preparation owner. Report the visible total even when an observation
// was missed. A tone for points requires a single observed round transition.
inline std::wstring describe(const Update& update,bool requested,float& tone) {
    constexpr const wchar_t* positions[]={L"Up.",L"Center.",L"Down.",L"Left.",L"Right.",
        L"Up left.",L"Up right.",L"Down left.",L"Down right."};
    const auto& frame=update.frame;
    if(frame.spot>=std::size(positions) || frame.round>15 || frame.score>frame.round*5) return {};
    std::wstring text;
    if(update.opening && !requested) {
        text=L"Duty Calls. Reach 32 in 15 rounds. Hold a direction or release for center. ";
        const auto button=update.button.back()?std::wstring{}:ffx2text::menuLine(update.button.data());
        text+=button.empty()?L"Confirm to massage. ":button+L" to massage. ";
        tone=880;
    }
    if(update.opening || update.moved || requested) text+=positions[frame.spot];
    if(!update.opening && !update.scored && !requested) return text;
    if(!text.empty()) text+=L" ";
    text+=L"Round "+std::to_wstring(frame.round)+L" of 15. Satisfaction "+std::to_wstring(frame.score)+L" of 32.";
    if(frame.round==15) {
        text+=frame.score>=32?L" Target reached.":L" Target missed.";
        tone=frame.score>=32?1320.f:330.f;
    } else if(update.scored && update.previous!=~0u) tone=frame.score>update.previous?1100.f:330.f;
    return text;
}
}
#endif
