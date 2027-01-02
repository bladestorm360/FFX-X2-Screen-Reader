#pragma once
#include "navigation.hpp"

namespace ffx {
constexpr double ArrivalCloseUnits=2.0;
constexpr double ArrivalHomeUnits=11.13;
enum class HomingEnd { None, Close, DistanceLimit, Blocked, Deadline };

// One continuous homing episode. A route refresh can change the endpoint
// without ending the episode. Leaving the eligible zone ends it.
struct ArrivalHoming {
    Point origin,seen;
    uint64_t since=0,still=0;
    bool settling=false;
    unsigned frames=0;
    void start(Point player,uint64_t now);
    bool observe(Point player,uint64_t now);
    HomingEnd boundedEnd(Point player,bool close,uint64_t now) const;
    void settle(uint64_t now);
    bool settled(uint64_t now,unsigned minimumFrames=0);
};
enum class TalkStep { FollowRoute, Home, Hold, Arrived };
struct TalkArrival {
    ArrivalHoming home;
    bool followingCenter=false;
    bool episode=false;
    TalkStep step(Point player,bool inZone,bool allowEntry,bool withinMargin,bool facing,uint64_t now);
};
}
