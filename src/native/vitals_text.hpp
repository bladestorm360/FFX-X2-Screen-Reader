#pragma once

#include <cstdint>
#include <string>

namespace ffx {
inline std::wstring resourcePairText(bool mp,int64_t current,int64_t maximum) {
    return (mp?L"MP ":L"HP ")+std::to_wstring(current)+L"/"+std::to_wstring(maximum);
}

// Enemy targets without a revealed resource keep only their displayed name.
inline std::wstring battleTargetText(const std::wstring& name,int64_t current,int64_t maximum,unsigned kind) {
    if(!kind) return name;
    const bool mp=kind%2==0;
    return name+L": "+(kind<=2?resourcePairText(mp,current,maximum):
        (mp?L"MP ":L"HP ")+std::to_wstring(current));
}

}
