// Reset on the native owner after loading. Retirement failure or epoch drift
// withholds readiness; the bounded 32-arrival queue discards stale generations.
// See ../../Docs/features/runtime/index.md#initialization-and-ownership.
#include "resource_reset.hpp"
#include "owned_retirement.hpp"
#include "nonblocking_snapshots.hpp"
#include <atomic>
namespace ffx {
namespace {
void(*resetOwner)()=nullptr;
void(*arrivedOwner)(unsigned,unsigned)=nullptr;
std::atomic<unsigned> completed{0};
struct Arrival {unsigned room,epoch;};
async::TryCaptureQueue<Arrival,32> arrivals;
std::atomic<unsigned> rejectedArrivals{0};
std::atomic<bool> configured{false};
// Only the native owner updates failed-attempt state. A full retirement pool
// can recover as soon as the worker releases a slot. Other failures retry at
// the next native PInput update, outside resource loading.
struct FailedReset {unsigned epoch=0,reclaimRevision=0;bool pending=false,pressure=false;};
FailedReset failedReset;
}
void configureOwnerReset(void(*reset)(),void(*arrival)(unsigned,unsigned)) {
    resetOwner=reset;arrivedOwner=arrival;completed=generation();configured.store(true,std::memory_order_release);
}
bool ownerResetReady() noexcept {
    return !configured.load(std::memory_order_acquire) || completed.load(std::memory_order_acquire)==generation();
}
bool serviceOwnerReset(bool inputBoundary) noexcept {
    if(!configured.load(std::memory_order_acquire)) return true;
    if(!nativeGameThread() || nativeResourceLoading()) return false;
    const auto epoch=generation();
    if(completed.load(std::memory_order_acquire)!=epoch) {
        const auto revision=retirement::reclaimRevision();
        const bool retry=failedReset.pending && failedReset.epoch==epoch;
        if(retry && (failedReset.pressure?failedReset.reclaimRevision==revision:!inputBoundary)) return false;
        const auto before=retirement::failures();
        bool threw=false;
        try {resetOwner();} catch(...) {threw=true;}
        if(epoch!=generation() || nativeResourceLoading()) return false;
        const bool pressure=before!=retirement::failures();
        if(threw || pressure) {
            if(!retry) recordLog("native owner reset failed generation=%u retirement-pressure=%d",epoch,pressure);
            failedReset={epoch,revision,true,pressure};return false;
        }
        if(retry) recordLog("native owner reset recovered generation=%u",epoch);
        failedReset={};
        completed.store(epoch,std::memory_order_release);
    }
    Arrival next;
    for(unsigned count=0;count<32 && arrivals.tryPop(next);++count)
        if(next.epoch==generation() && !nativeResourceLoading() && arrivedOwner)
            arrivedOwner(next.room,next.epoch);
    return ownerResetReady() && !nativeResourceLoading();
}
void publishFieldArrival(unsigned room,unsigned epoch) noexcept {
    if(!arrivals.tryPush({room,epoch}) && !rejectedArrivals.fetch_add(1,std::memory_order_relaxed))
        recordLog("field arrival dropped room=%u generation=%u; arrival queue full",room,epoch);
}
}
