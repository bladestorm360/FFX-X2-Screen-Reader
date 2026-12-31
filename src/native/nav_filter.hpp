#pragma once
#include "settings.hpp"

namespace ffx::nav {
inline void toggleFilter() {adjustSetting(Setting::HideUnreachable,1);}
inline std::wstring filterStateAnnouncement() {
    return L"Hide unreachable destinations: "+settingValue(Setting::HideUnreachable);
}
inline std::wstring filterAnnouncement(size_t count,bool checking,bool available) {
    auto text=filterStateAnnouncement();
    if(setting(Setting::HideUnreachable)) {
        if(checking) return text+L". Checking reachability";
        if(!available) return text+L". Reachability unavailable; destinations remain listed";
    }
    return text+L". "+std::to_wstring(count)+L" destinations";
}
}
