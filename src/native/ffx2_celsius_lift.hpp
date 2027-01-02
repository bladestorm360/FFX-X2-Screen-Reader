#pragma once
#include <cstring>
namespace ffx {struct HookRequest;}
namespace ffx::celsius {
struct Script {
    char name[9];
    unsigned length,workers,elevator,menu,area;
};
inline constexpr Script scripts[]={
#include "ffx2_celsius_lift.inc"
};
inline const Script* findScript(const char* name,unsigned length,unsigned workers) {
    for(const auto& s:scripts)
        if(s.length==length && s.workers==workers && !std::strncmp(name,s.name,sizeof s.name)) return &s;
    return nullptr;
}
bool readerMatches();
HookRequest readerHook();
void registerReader();
}
