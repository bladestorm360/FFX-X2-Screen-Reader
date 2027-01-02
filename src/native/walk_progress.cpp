#include "walk_progress.hpp"

namespace ffx {
void WalkProgress::credit(Point player,uint64_t now) {
    creditedPlayer=player;
    gained=now;
}
bool WalkProgress::advanced(Point player) const {return distanceXZ(creditedPlayer,player)>.1;}
void WalkProgress::start(Point destination,Point player,uint64_t now) {
    goal=destination;
    best=-1;
    credit(player,now);
}
void WalkProgress::adopt(Point player,Point destination,uint64_t now) {
    // A refreshed waypoint alone cannot renew a stationary player's deadline.
    if(advanced(player) && distanceXZ(player,goal)<best) credit(player,now);
    goal=destination;
    best=distanceXZ(player,goal);
}
void WalkProgress::nextWaypoint(Point player,Point destination,uint64_t now) {
    if(advanced(player)) credit(player,now);
    goal=destination;
    best=-1;
}
bool WalkProgress::fieldBlocked(Point player,double distance,uint64_t now) {
    if(observe(distance,.5,advanced(player),now)) creditedPlayer=player;
    return expired(now,1500);
}
}
