#pragma once
#include "ffx2_nav.hpp"
#if FFX2_SUPPORT
#include "ffx2_nav_walk.hpp"
#include "nav_audio.hpp"
#include "nav_browser.hpp"

namespace ffx::nav {
// The field provider captures one of four owned requests. Regular movement
// only needs the selected worker and pose, never another destination scan.
struct FieldRequest {
    x2nav::Pose pose;
    x2nav::Targets targets;
    x2nav::TalkView view;
    x2nav::Floor floor;
    BrowseAction query{};
    ULONGLONG at=0;
    unsigned epoch=0,revision=0,visit=0,walk=0,context=0,resume=0;
    bool refresh=false;
};
struct FieldTrack {
    x2nav::Target target;
    x2nav::FloorFacts floor;
    unsigned epoch=0,revision=0,visit=0,context=0,walk=0,serial=0;
};
struct FieldMotion {
    FieldCueSample sample;
    Point position,center;
    ULONGLONG at=0;
    unsigned revision=0,serial=0;
    bool confirmed=false;
};
// "Raised. Hold <key> and move <bearing> to climb" near a raised talk
// rectangle, else empty. Pure; the preparation owner calls it.
std::wstring climbHint(const Entity& target,Point player,const std::vector<Point>& route);
// Directions split at the first wall climb or action crossing (collision
// group 15) the route crosses, else empty. Pure; the preparation owner calls it.
std::wstring climbRouteText(const Mesh& mesh,const std::vector<Point>& route,const std::wstring& key,bool partial);
void prepareFieldRequest(const FieldRequest&,const speechq::Header&);
void captureFieldMotion(const FieldTrack&,const x2nav::Pose&,const x2nav::Target&,bool confirmed);
void prepareFieldMotion(const FieldMotion&,const speechq::Header&);
bool readFieldTrack(FieldTrack&);
void interruptFieldWalk(unsigned request,unsigned room,Point player);
void forgetFieldWalk();
bool awaitingFieldWalk();
unsigned resumeFieldWalk(x2nav::BattleState,const x2nav::Pose*);
}
#endif
