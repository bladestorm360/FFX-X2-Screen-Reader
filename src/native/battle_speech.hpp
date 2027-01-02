#pragma once
#include "speech_domains.hpp"

namespace ffx {
inline std::wstring battleDamageText(const std::wstring& name,int value,bool mp,bool healing) {
    const auto amount=std::to_wstring(value<0?-static_cast<int64_t>(value):value);
    if(mp) return name+L": "+(healing?L"restored ":L"")+amount+(healing?L" MP":L" MP damage");
    return name+L": "+(healing?L"healed for ":L"")+amount+(healing?L"":L" damage");
}
inline constexpr wchar_t battleKoSuffix[]=L": KO";
inline void emitBattleMessage(std::wstring text,const speechq::Header& header) {
    speechq::emitOwned(std::move(text),header,"battle-message",false,false);
}
}
