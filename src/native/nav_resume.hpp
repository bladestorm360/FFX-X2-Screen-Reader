#pragma once
#include "navigation.hpp"
#include "nonblocking_snapshots.hpp"
#include <array>

namespace ffx::nav {
// The destination auto walk was heading to when a battle stopped it.
struct ResumeRequest {
    std::array<wchar_t,2049> name{};
    unsigned id=0,pushControl=0,pushLocal=0;
    int actor=-1,worker=-1;
    Point position;
};
static_assert(std::is_trivially_copyable_v<ResumeRequest> && sizeof(ResumeRequest)%4==0);
// Written on the game thread when the resume fires, read by the preparation owner.
// Publishing copies into a fixed buffer: no lock and no allocation on the game thread.
class ResumeMailbox {
public:
    void publish(const NativeRouteTarget& target) noexcept {
        pending_.name=target.name;
        pending_.name.back()=L'\0';
        pending_.id=target.id;
        pending_.worker=target.worker;
        pending_.actor=target.actor;
        pending_.pushControl=target.pushControl;
        pending_.pushLocal=target.pushLocal;
        pending_.position=target.position;
        snapshot_.publish(pending_);
    }
    // One reader; a read overlapping a new publish fails and the caller reports it.
    bool take(ResumeRequest& out) const noexcept {return snapshot_.tryRead(out);}
private:
    ResumeRequest pending_; // publisher only
    async::AtomicSnapshot<ResumeRequest> snapshot_;
};
}
