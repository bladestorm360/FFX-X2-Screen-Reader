#pragma once
#if FFX2_SUPPORT
// Called only by the experimental field mission observer. ATEL locals and
// layer pointers stay on the input owner. See Docs/ffx2-minigames.md.
#include "ffx2_field_layers.hpp"
#include "ffx2_duty_calls.hpp"

namespace ffx::story {
enum class Mode {None,Musicians,Beat,Overrides,Gate,RunResult,Current,Network,Keyboard,MelodyResult};
struct Frame {
    Mode mode=Mode::None;
    unsigned value=0,place=0,count=0;
    bool played=false;
    bool queryable() const {return mode==Mode::Gate || mode==Mode::Network || mode==Mode::Keyboard;}
    bool result() const {return mode==Mode::RunResult || mode==Mode::MelodyResult;}
};
struct Binding {
    unsigned room;
    const char* script;
    unsigned length,workers,table,data;
};
inline const Binding* binding(unsigned room) {
    static constexpr Binding rooms[]={
        {193,"hiku3000",80679,68,0xf70,0x16ca4},
        {243,"hiku3500",80702,69,0xfa8,0x16cec},
        {224,"guad0800",104964,87,0x1438,0x1dad8},
        {183,"ptkl2100",192010,126,0x1cc0,0x372b0},
        {53,"djyt0600",27448,60,0xdb0,0x88bc},
        {285,"tusinsel",27450,14,0x380,0x73c0},
        {245,"wegn0000",220184,325,0x4888,0x3d3f8},
    };
    for(const auto& row:rooms) if(room==row.room) return &row;
    return nullptr;
}
struct Script {
    uintptr_t chunk;
    const Binding& id;
    bool descriptor(unsigned index,unsigned spec,unsigned count=1) const {
        const auto pair=chunk+id.table+8*index;
        return read<unsigned>(pair)==spec && read<unsigned>(pair+4)==count;
    }
    unsigned word(unsigned index,unsigned offset) const {
        return descriptor(index,0x5c000000+offset)?read<unsigned>(chunk+id.data+offset,~0u):~0u;
    }
    unsigned byte(unsigned index,unsigned offset) const {
        return descriptor(index,0x0c000000+offset)?read<uint8_t>(chunk+id.data+offset,0xff):~0u;
    }
    bool progress(unsigned index,unsigned offset,unsigned count,unsigned element,uint8_t& out) const {
        const auto bank=read<uintptr_t>((address(0)+ffx2Rva(Ffx2Only::FieldController))+0x2c);
        return bank && bank<=UINTPTR_MAX-offset-count && element<count &&
            descriptor(index,0x01000000+offset,count) && copy(bank+offset+element,&out,1);
    }
};
inline bool gate(const Script& script,uintptr_t legend,Frame& out) {
    const auto practice=script.byte(46,4),result=script.byte(47,5);
    if(!legend || legend>UINTPTR_MAX-60 || practice>1 || result>2 ||
       read<uint16_t>(legend+5)!=0x350b || read<uint16_t>(legend+(practice?22:21))!=0x330b ||
       (practice && read<uint16_t>(legend+40)!=0x360b) || read<uint8_t>(legend+(practice?59:36),1)) return false;
    const auto open=script.byte(44,2),clear=script.byte(45,3);
    if(open>1 || clear>1) return false;
    out={Mode::Gate,open?1+clear:0,practice,result};
    return true;
}
inline bool network(const Script& script,uintptr_t prompt,Frame& out) {
    celsius::Layers view;
    if(!prompt || prompt>UINTPTR_MAX-58 || read<uint16_t>(prompt)!=0x3009 || read<uint8_t>(prompt+2)!=3 ||
       read<uint8_t>(prompt+57,1) || !view.ready(27) || !view.shown(10) || !view.shown(26)) return false;
    const unsigned row=script.word(19,0x18),y=script.word(20,0x1c);
    if(row>=std::size(celsius::Names) || y!=114+17*row || view.variant(10)!=row || view.y(26)!=y) return false;
    out={Mode::Network,row};
    return true;
}
inline bool cabin(const Script& script,Frame& out) {
    const auto active=script.word(32,0x28);
    if(active==0) {
        const auto aboard=script.word(22,0);
        if(aboard>3) return false;
        out={Mode::Musicians,aboard};
        return true;
    }
    celsius::Layers view;
    if(active!=1 || !view.ready(27) || !view.shown(24) || !view.shown(26)) return false;
    const auto beat=script.word(33,0x2c);
    if(beat>2) return false;
    // Only the shown scoring symbol qualifies. The instruction sequence
    // can change the same variable without lighting the rehearsal display.
    out={Mode::Beat,beat && view.shown(23) && view.variant(23)==2-beat?beat:0};
    return true;
}
inline bool keyboard(const Script& script,uintptr_t prompt,uintptr_t legend,Frame& out,const Frame* previous) {
    if(!prompt || prompt>UINTPTR_MAX-34 || !legend || legend>UINTPTR_MAX-48 ||
       read<uint16_t>(legend+3)!=0x480b || read<uint16_t>(legend+5)!=0x420b ||
       read<uint16_t>(legend+23)!=0x350b || read<uint16_t>(legend+39)!=0x360b ||
       read<uint8_t>(legend+47,1) || read<uint16_t>(prompt)!=0x3009 || read<uint8_t>(prompt+2)!=3) return false;
    const auto word=read<uint16_t>(prompt+8);
    const unsigned count=word==0x7783?3:word==0x7e75?4:word==0x7875?5:0;
    if(!count || read<uint8_t>(prompt+(count==3?33:32),1)) return false;
    const unsigned note=script.word(28,0x54),played=script.byte(62,0xa1);
    celsius::Layers view;
    if(note>9 || played>1 || !view.ready(35) || !view.shown(0) || !view.shown(1)) return false;
    // The next marker moves into place while input is still frozen. Full
    // playback also moves the highlight. Neither is a new selection.
    if(played) {
        if(!previous || previous->mode!=Mode::Keyboard || count!=previous->count) return false;
        out=*previous;
        if(!out.played) {
            if(!view.shown(25+note)) return false;
            out.value=note;out.played=true;
        }
        return true;
    }
    if(!view.shown(25+note)) return false;
    // Earlier bars can remain on screen. Only the current bar's contiguous
    // prefix of revealed markers identifies the current input position.
    const unsigned first=count==3?3:count==4?6:10;
    unsigned place=0;
    for(unsigned i=0;i<count;++i) {
        unsigned flags;
        if(!copy(view.layer(first+i),&flags,sizeof flags)) return false;
        if(!(flags&1)) {
            if(place!=i) return false;
            ++place;
        }
    }
    if(!place) return false;
    out={Mode::Keyboard,note,place,count};
    return true;
}
template<typename Page>
bool capture(const Script& script,Page page,Frame& out,const Frame* previous) {
    uint8_t flags;
    switch(script.id.room) {
    case 193:case 243:return cabin(script,out);
    case 224:
        if(!script.progress(13,0x8f,6,1,flags)) return false;
        out={Mode::Overrides,flags&0xb8u};return true;
    case 183:return gate(script,page(3),out);
    case 53:
        if(!script.progress(2,0xe9,1,0,flags)) return false;
        out={Mode::Current,flags&4u};return true;
    case 285:return network(script,page(1),out);
    case 245:return keyboard(script,page(0),page(1),out,previous);
    default:return false;
    }
}
// Only after the last confirmed play and both window closes. The result
// workers test these same per-place flags as a group. Never report an
// individual answer or inspect the flags during input or playback.
inline bool finished(const Script& script,const Frame& before,Frame& out) {
    if(before.mode==Mode::Gate && script.id.room==183 && !before.place && duty::closed(3)) {
        const auto result=script.byte(47,5);
        if(!result || result>2 || result==before.count) return false;
        out={Mode::RunResult,result};return true;
    }
    if(before.mode!=Mode::Keyboard || script.id.room!=245 || !before.played || before.place!=before.count ||
       !duty::closed(0) || !duty::closed(1) || script.byte(62,0xa1)!=0) return false;
    const unsigned start=before.count==3?63:before.count==4?66:70;
    unsigned matched=1;
    for(unsigned i=start;i<start+before.count;++i) {
        const auto flag=script.byte(i,0xa2+i-63);
        if(flag>1) return false;
        matched&=flag;
    }
    out={Mode::MelodyResult,matched};return true;
}
inline bool changed(const Frame& s,const Frame& old,bool opening) {
    const bool fresh=opening || s.mode!=old.mode;
    switch(s.mode) {
    case Mode::Musicians:return !fresh && s.value>old.value;
    case Mode::Overrides:case Mode::Current:return !fresh && (s.value&~old.value);
    case Mode::Beat:return s.value && (fresh || s.value!=old.value);
    case Mode::Gate:return fresh || s.value!=old.value || s.place!=old.place;
    case Mode::Keyboard:
        if(s.played) return !fresh && !old.played && s.place==old.place && s.count==old.count;
        return fresh || s.place!=old.place || s.count!=old.count || s.value!=old.value;
    default:return fresh || s.value!=old.value;
    }
}
inline std::wstring describe(const Frame& s,const Frame& old,bool requested,float& tone) {
    switch(s.mode) {
    case Mode::Musicians:
        tone=s.value==3?1320.f:880.f;
        return L"Musicians aboard. "+std::to_wstring(s.value)+L" of 3.";
    case Mode::Overrides: {
        const auto added=s.value&~old.value;
        tone=1100;
        if(added&128) return L"Security door open.";
        const unsigned count=!!(s.value&8)+!!(s.value&16)+!!(s.value&32);
        const unsigned id=added==8?1:added==16?2:added==32?3:0;
        return (id?L"Override "+std::to_wstring(id)+L" active. ":L"Active overrides. ")+std::to_wstring(count)+L" of 3.";
    }
    case Mode::Current:tone=1320;return L"Current stopped.";
    case Mode::Gate:
        tone=s.value==2?1320.f:old.mode==Mode::Gate && old.value==2?330.f:0.f;
        return s.value==2?L"Run now.":s.value?L"Guard watching.":L"Gate closed.";
    case Mode::RunResult:
        tone=s.value==1?1320.f:330.f;return s.value==1?L"Run successful.":L"Run missed.";
    case Mode::Beat:tone=s.value==2?1320.f:880.f;return {};
    case Mode::Network:
        if(s.value>=std::size(celsius::Names)) return {};
        return std::wstring(celsius::Names[s.value])+L". "+std::to_wstring(s.value+1)+L" of 15.";
    case Mode::Keyboard: {
        constexpr const wchar_t* notes[]={L"Do",L"Re",L"Mi",L"Fa",L"So",L"La",L"Ti",L"High Do",L"High Re",L"High Mi"};
        if(s.value>=std::size(notes)) return {};
        std::wstring note=notes[s.value];
        if(s.played && !requested) {
            if(s.value>=7) note[0]=L'h';
            tone=880;return L"Played "+note+L".";
        }
        std::wstring text;
        if(requested || s.place!=old.place || s.count!=old.count || old.mode!=Mode::Keyboard) {
            text=L"Note "+std::to_wstring(s.place);
            if(requested) text+=L" of "+std::to_wstring(s.count);
            text+=L". ";
        }
        return text+note+L".";
    }
    case Mode::MelodyResult:
        tone=s.value?1320.f:330.f;return s.value?L"Melody accepted.":L"Melody incorrect.";
    default:return {};
    }
}
}
#endif
