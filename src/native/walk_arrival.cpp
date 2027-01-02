#include "walk_arrival.hpp"

namespace ffx {
namespace {
// An edge endpoint needs another pulse/coast after flush and calibration.
// The 33ms warm-ramp fixture exhausted 2000ms 0.035 units outside the zone.
// Keep the entire correction bounded, including any repeated settlements.
// The 3000ms limit is a lack-of-progress deadline, not a total pulse budget.
// A cold correction from 4.5 units outside previously timed out while advancing.
constexpr uint64_t ArrivalBlockedMs=300,ArrivalHomeMs=1500,ArrivalSettleMs=300;
}

void ArrivalHoming::start(Point player,uint64_t now) {
    origin=seen=player;
    since=still=now;
    settling=false;
    frames=0;
}
bool ArrivalHoming::observe(Point player,uint64_t now) {
    if(distanceXZ(player,seen)<=.1) return false;
    seen=player;
    still=now;
    return true;
}
HomingEnd ArrivalHoming::boundedEnd(Point player,bool close,uint64_t now) const {
    if(close) return HomingEnd::Close;
    if(distanceXZ(player,origin)>=ArrivalHomeUnits) return HomingEnd::DistanceLimit;
    if(now-still>=ArrivalBlockedMs) return HomingEnd::Blocked;
    if(now-since>=ArrivalHomeMs) return HomingEnd::Deadline;
    return HomingEnd::None;
}

void ArrivalHoming::settle(uint64_t now) {
    settling=true;
    since=now;
    frames=0;
}
bool ArrivalHoming::settled(uint64_t now,unsigned minimumFrames) {
    ++frames;
    return now-since>=ArrivalSettleMs && frames>=minimumFrames;
}
TalkStep TalkArrival::step(Point player,bool inZone,bool allowEntry,bool withinMargin,bool facing,uint64_t now) {
    if(!inZone || (!followingCenter && !allowEntry)) {
        episode=false;
        return TalkStep::FollowRoute;
    }
    followingCenter=true;
    if(!episode || (home.settling && !facing)) home.start(player,now);
    episode=true;
    if(!home.settling) {
        home.observe(player,now);
        if(!facing || home.boundedEnd(player,withinMargin,now)==HomingEnd::None) return TalkStep::Home;
        home.settle(now);
    }
    return home.settled(now)?TalkStep::Arrived:TalkStep::Hold;
}
}
