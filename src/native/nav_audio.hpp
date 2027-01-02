#pragma once
#include "navigation.hpp"
#include "speech_capture.hpp"
#include <atomic>
namespace ffx {
enum class Setting : unsigned;
namespace nav {struct Scene;}
struct ButterflyCue;
inline std::atomic<unsigned> navAudioContextRevision{1};
inline unsigned navAudioContextSerial() noexcept {return navAudioContextRevision.load(std::memory_order_acquire);}
// Native gate/resource events retire synthetic movement immediately. A copied
// scene carries this serial through route computation and native dispatch; an
// old route cannot become current again when a gate closes and reopens.
inline std::atomic<unsigned> navCollisionRevision{1};
inline unsigned navCollisionSerial() noexcept {return navCollisionRevision.load(std::memory_order_acquire);}
// Native route failures and their later worker retirement share one announcement.
inline std::atomic<bool> navRouteStopReported{false};
inline bool claimNavRouteStopSpeech() noexcept {return !navRouteStopReported.exchange(true,std::memory_order_acq_rel);}
// A missing target immediately withholds synthetic input, even if the next
// device poll occurs before the next Auto walk update.
inline std::atomic<bool> navRouteObservationPending{false};
inline std::atomic<unsigned> navRouteObservationRevision{0};
struct NavAudioState {unsigned contextSerial=navAudioContextSerial(); float pan=0,front=1,steps=0; unsigned walls=0; bool beacon=false,active=false; };
struct NavLeg { Point start,goal,final; NativeRouteTarget target; unsigned epoch=0; bool arrived=false;
    unsigned collisionSerial=navCollisionSerial(),arrivalTicket=0;bool pendingCollision=false,pendingObservation=false;
    unsigned panelRevision=0;ULONGLONG panelCapturedAt=0;double panelCorridor=0;unsigned waypoint=0;bool standCorrection=false; };
// Native facing returns one bounded result for this exact route. The worker
// owns arrival text/audio and ignores receipts belonging to replaced routes.
inline std::atomic<unsigned> navArrivalResult{0};
// The native owner publishes only the route ticket its engaged walk can confirm.
inline std::atomic<unsigned> navDrivingArrivalTicket{0};
inline void reportNavArrival(const NavLeg& leg,bool okay) noexcept {
    if(leg.arrivalTicket) navArrivalResult.store(leg.arrivalTicket*2+unsigned(okay),std::memory_order_release);
}
// A blocked interaction requests a new route to the same owned target.
// Only that ticket's worker may consume the request.
inline std::atomic<unsigned> navReplanTicket{0};
bool navLeg(NavLeg&);
#if FFX2_SUPPORT
struct FieldCueSample {
    Point player,forward;
    unsigned epoch=0,context=0;
    int floor=-1;
    bool camera=false;
};
bool fieldApproachReached(const Entity&);
void beginFieldCues(const FieldCueSample&,const speechq::Header&,const Entity&,Mesh&&,const std::vector<Point>&,bool assisted);
void followFieldCues(const FieldCueSample&,const speechq::Header&,Point position,Point center,bool assisted,bool confirmed);
#endif
void publishNavAudio(const NavAudioState&);
void pauseNavAudio();
// Native owner grants ordinary field/minigame continuous audio only in its
// actual context. Previews and independent timing events keep their own gates.
// The mixer reads copied atomics, never native map/script pointers.
void setFieldAudioAllowed(bool);
void pauseNavRouteAudio();
void stopNavPreview();
void previewNavAudio(bool walls);
void startNavAudio();
void navAudioArrival();
void navAudioLightningWarning(unsigned epoch);
void navAudioCancelLightningWarning();
void navAudioOverdriveBeep(float frequency,unsigned epoch);
void navAudioTimingBeep(float frequency,unsigned epoch,Setting gate);
void navAudioCancelGagazetBeep();
void navAudioCancelOverdriveBeep();
void routeNavAudio(const std::vector<Point>&,const Entity&);
void updateNavAudio(Point,bool moving);
void resetNavAudio();
void clearNavRoute();
void loseNavRoute(const wchar_t* reason);
void captureNavCamera();
void refreshNavCollision();
bool navRouteKnown();
void refreshSelectedBeacon();
void publishPositionalCue(float pan,float proximity,bool active,unsigned epoch);
void publishButterflyCue(const ButterflyCue&);
void updateNavTarget(const Entity&);
// Sole preparation owner supplies copied state; no Native getter is entered.
void updateOwnedNavAudio(const nav::Scene&,const Mesh&,const std::vector<Entity>&,const speechq::Header&,const std::wstring& pedestal,int activeHuntStarter=-1);
}
