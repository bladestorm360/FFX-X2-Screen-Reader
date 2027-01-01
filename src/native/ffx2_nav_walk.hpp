#pragma once
#include "ffx2_nav_mesh.hpp"
#include "ffx2_nav_scene.hpp"
#include "speech_domains.hpp"
#if FFX2_SUPPORT
namespace ffx::x2nav {
unsigned requestWalk();
bool cancelWalk();
unsigned currentWalk();
unsigned arrivedWalk();
bool arrivedOnPilotPad();
void rejectWalk(unsigned request);
bool offerWalk(unsigned request,unsigned epoch,ULONGLONG captured,const Pose&,const Target&,const Floor&,const std::vector<Point>&,const InteractionZone&);
bool prepareWalkUpdate(const speechq::Header&,const std::wstring&);
void sampleWalkAxis(Event&);
// Returns a retired request only when fresh control requires a new route.
unsigned observeFieldTick(const Pose*,unsigned epoch,PoseFailure failure=PoseFailure::None);
void checkWalkGap(unsigned epoch);
bool recentField(unsigned epoch);
unsigned fieldRevision();
const std::atomic<unsigned>& fieldRevisionCounter();
unsigned fieldRoomVisit();
}
#endif
