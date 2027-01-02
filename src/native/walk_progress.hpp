#pragma once
#include "navigation.hpp"
#include <atomic>

namespace ffx {
namespace x2nav {
inline constexpr uint64_t WalkFieldGapMs=600;
// Battle resume. A walk that stops because a battle starts (directly, or through
// the resource change or control loss that opens it) is armed; the battle must
// begin within ArmMs of restored field control. After the battle, a fresh
// movement update in the same recovered generation re-requests the route. Input
// outside the battle, a navigation command after it, a new walk or turning the
// setting off cancels it, and it expires ExpireMs after the battle ends.
enum ResumePhase : int {ResumeNone,ResumeArmed,ResumeBattle,ResumeAfter};
constexpr uint64_t ArmMs=3000,ExpireMs=60000;

enum class ResumeDecision { Wait, Expired, Moved, Request };
struct BattleResume {
    std::atomic<int> phase{ResumeNone};
    uint64_t since=0;
    unsigned epoch=0;
    // Field identity when the walk was interrupted: room id and player position. A
    // battle returns the player to the same room and spot; anything else (another
    // map, a cutscene or script that moved the player) drops the resume.
    unsigned room=0;
    Point where;
    void arm(uint64_t now,unsigned atRoom,Point position,bool battle) {
        since=now;room=atRoom;where=position;phase=battle?ResumeBattle:ResumeArmed;
    }
    template<class Safe,class SamePlace>
    ResumeDecision advance(int before,uint64_t now,bool battle,unsigned generation,Safe safe,SamePlace samePlace) {
        if(before==ResumeNone) return ResumeDecision::Wait;
        if(battle) {phase=ResumeBattle;return ResumeDecision::Wait;}
        // The encounter takes control before the battle flag is set. Wait while the
        // field is not the player's; expire only after ArmMs of free field control.
        if(before==ResumeArmed) {
            if(!safe()) since=now;
            else if(now-since>ArmMs) phase=ResumeNone;
            return ResumeDecision::Wait;
        }
        if(before==ResumeBattle) {
            phase=ResumeAfter;since=now;epoch=generation;
            return ResumeDecision::Wait;
        }
        if(now-since>ExpireMs) {phase=ResumeNone;return ResumeDecision::Expired;}
        if(!safe() || epoch!=generation) {epoch=generation;return ResumeDecision::Wait;}
        // The field can reload more than once while the battle closes, so a new map
        // generation alone is not a new place; the room id and position decide that.
        if(!samePlace()) {phase=ResumeNone;return ResumeDecision::Moved;}
        phase=ResumeNone;
        return ResumeDecision::Request;
    }
    bool sameField(unsigned currentRoom,Point p) const {
        constexpr double ResumeDriftUnits=22.26; // two steps
        return currentRoom==room && std::isfinite(p.x) && std::isfinite(p.z) &&
            std::hypot(p.x-where.x,p.z-where.z)<=ResumeDriftUnits;
    }
};
}

struct DistanceProgress {
    uint64_t gained=0;
    double best=-1;
    bool observe(double distance,double gain,bool credit,uint64_t now) {
        if(best>=0 && distance>=best-gain) return false;
        best=distance;
        if(credit) gained=now;
        return credit;
    }
    bool expired(uint64_t now,uint64_t timeout) const {return now-gained>=timeout;}
};

struct WalkProgress : DistanceProgress {
    Point goal,creditedPlayer;
    void start(Point destination,Point player,uint64_t now);
    void adopt(Point player,Point destination,uint64_t now);
    void nextWaypoint(Point player,Point destination,uint64_t now);
    bool fieldBlocked(Point player,double distance,uint64_t now);
private:
    bool advanced(Point player) const;
    void credit(Point player,uint64_t now);
};
}
