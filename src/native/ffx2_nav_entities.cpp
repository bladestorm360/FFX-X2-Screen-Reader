#if FFX2_SUPPORT
#include "ffx2_nav_scene.hpp"
#include "ffx2_nav_names.hpp"
#include "ffx2_gagazet_route.hpp"
#include "ffx2_table_text.hpp"
#include "camera_direction.hpp"
#include <algorithm>

namespace ffx::x2nav {
namespace {
bool rectangle(unsigned kind) {return kind==3 || kind==6;}
// mtgz1200 player crossings run the tutorials in slot 1. They mark the
// approach, not an input window or a safe landing on the opposite side.
const wchar_t* tutorialLine(const Target& t) {
    if(t.kind!=5 || t.entry!=2 || !scriptIs(t,"mtgz1200",96297,107)) return nullptr;
    switch(t.local) {
    case 56:return L"Jump point";
    case 58:return L"Climb point";
    case 60:return L"Drop point";
    default:return nullptr;
    }
}
bool sharesDoorway(const Target& jump,const Target& named) {
    // Both return callbacks in open0200 request Dock 1, entrance 1. The
    // alternate kind-2 line serves a different route. Compare live spans too.
    if(jump.local!=20 || named.local!=22 || named.kind!=5 || jump.chunk!=named.chunk ||
        !scriptIs(jump,"open0200",14241,26) || !scriptIs(named,"open0200",14241,26)) return false;
    // Compare the spans themselves. Two nearby midpoints alone could belong
    // to perpendicular exits, a different level, or non-overlapping doors.
    const auto dx=jump.end.x-jump.position.x,dz=jump.end.z-jump.position.z;
    const double length=std::hypot(dx,dz),other=distanceXZ(named.position,named.end);
    if(length==0 || other==0) return false;
    const auto along=[&](Point p){return ((p.x-jump.position.x)*dx+(p.z-jump.position.z)*dz)/length;};
    const auto across=[&](Point p){return std::abs((p.x-jump.position.x)*dz-(p.z-jump.position.z)*dx)/length;};
    const double a=along(named.position),b=along(named.end);
    const double overlap=std::min(length,std::max(a,b))-std::max(0.,std::min(a,b));
    constexpr double depth=2*11.13; // Return endpoints lie 6.4 and 13.0 units from this line; alternate exceeds two steps.
    return std::abs(a-b)>=.9*other && overlap>=.5*std::min(length,other) &&
        std::max(across(named.position),across(named.end))<=depth &&
        std::abs(jump.position.y+jump.end.y-named.position.y-named.end.y)<=2.;
}
}
static void approachKey(Entity& e,const Targets& targets,bool release) {
    const auto key=fieldActionKey(targets);
    if(!key.empty()) e.name+=release?L". Approach without holding "+key:L". Hold "+key+L" on approach";
}
static void dropKey(Entity& e,const std::wstring& key) {
    if(!key.empty()) e.name+=L". Hold "+key+L" with Up and Right to jump across. Release "+key+L" for the chest";
}
static void chestApproach(Entity& e,const Pose& pose,const Targets& targets,const ruins::Stop& stop) {
    const auto key=fieldActionKey(targets);
    e.zone.range=.5;
    // Before the turn the route still runs along the upper walkway. Keep
    // the tutorial name and identity, and describe both choices at its end.
    if(pose.floor<477) {
        e.name=L"Drop point";
        dropKey(e,key);
        return;
    }
    // Both sides of 478/511 share X 4.61..7.14. Approach the middle of
    // the lane, then aim straight through the nearest part of the lip.
    if(std::abs(pose.player.z-e.position.z)<4) e.position.x=std::clamp(pose.player.x,4.62,7.13);
    e.zone.center=e.position;
    if(key.empty()) return;
    // Keep a camera direction out of the moving beacon's remembered name.
    // At zero distance give the actual push, even if P would say "here".
    e.name+=L". Hold "+key;
    const auto push=cameraDirectionLabel({stop.dx,0,stop.dz},pose.forward,pose.camera);
    if(stop.dz>0 && (!std::wcscmp(push,L"east") || !std::wcscmp(push,L"northeast")))
        e.name+=L" with Up and Right";
    else if(pose.camera && inInteractionZone(e.zone,pose.player)) e.name+=std::wstring(L" and move ")+push;
    else e.name+=L" on approach";
}
std::vector<Entity> fieldEntities(const Pose& s,const Targets& targets,bool finishBase) {
    std::vector<Entity> rows;
    ffx2text::Charset charset;
    if(targets.charsetBytes) parseFfx2Charset(targets.charset,targets.charsetBytes,charset);
    const auto* guide=targets.count && targets.rows[0].kind==RuinsGuide?&targets.rows[0]:nullptr;
    const auto* stop=guide?&ruins::stops[guide->entry]:nullptr;
    for(unsigned i=0;i<targets.count;++i) {
        const auto& t=targets.rows[i];Entity e;e.worker=t.worker;e.id=t.model;e.position=t.position;
        if(t.kind==RuinsGuide) {
            if(!stop || stop->local) continue; // Require the enabled native line below.
            e.name=stop->name;e.category=L"Event";
            // Plan to the near rim only. Aim slightly through it so P still
            // gives a direction when standing against the wall.
            e.zone.valid=true;e.zone.shape=1;e.zone.range=1.5;e.zone.height=4;e.zone.center=t.position;
            // A wider goal stops one face early on the stairs and outside
            // the controls' 10.5-unit interaction radius at the elevator.
            if(stop->action==ruins::Walk) e.zone.range=.5;
            else if(t.entry==ruins::GapJump || t.entry==ruins::ChestReturn) chestApproach(e,s,targets,*stop);
            else {
                if(finishBase && t.entry>=ruins::Base6 && t.entry<ruins::Base13 && t.entry!=ruins::BaseReturn) {
                    e.name=std::wstring(L"To ")+ruins::stops[ruins::nextBase(t.entry)].name;
                    e.name+=t.entry<=ruins::Base7?L". Finish this jump":L". Finish this climb";
                }
                approachKey(e,targets,stop->action==ruins::Release);
                e.position.x+=2*stop->dx;e.position.z+=2*stop->dz;
            }
        } else
        if(t.kind!=1) {
            if(stop && guide->chunk==t.chunk && t.local==stop->local && stop->local &&
               (stop->local>=61 ? t.kind==5 && t.entry==2 : t.kind==2 && t.entry==4)) {
                e.name=stop->name;e.category=stop->action==ruins::ExitLine?L"Exit":L"Event";
            } else if(stop && tutorialLine(t)) continue;
            else
            if(const auto name=tutorialLine(t)) {
                e.name=name;e.category=L"Event";
                if(t.local==60) dropKey(e,fieldActionKey(targets));
                else approachKey(e,targets,false);
            } else if(!nameFieldTrigger(t,e)) continue;
            if(rectangle(t.kind)) {
                auto& z=e.zone;z.shape=3;z.valid=true;z.worker=t.worker;z.center=t.position;
                z.width=t.end.x;z.angle=t.end.y;z.depth=t.end.z;z.height=t.lineHeight;
                z.talk=t.kind==3 && t.entry==2;z.crossing=!z.talk;z.range=t.talkRange;
                if(z.talk) e.climbKey=fieldActionKey(targets);
            } else {
                if(t.kind==2 && std::any_of(targets.rows.begin(),targets.rows.begin()+targets.count,
                    [&](const Target& named){return sharesDoorway(t,named);})) continue;
                e.position={(t.position.x+t.end.x)/2,(t.position.y+t.end.y)/2,(t.position.z+t.end.z)/2};
                e.zone.shape=2;e.zone.center=t.position;e.zone.end=t.end;e.zone.crossing=true;e.zone.valid=true;e.zone.height=t.lineHeight;
            }
        } else {
            e.zone.valid=true;e.zone.shape=1;e.zone.center=t.talkCenter;e.zone.worker=t.worker;
            e.zone.range=t.talkRange;e.zone.height=t.talkHeight;e.zone.viewAngle=t.talkAngle;e.zone.talk=true;
            nameTalkEntity(t,charset,e);
            if(t.local==2 && t.entry==2 && scriptIs(t,"open0200",14241,26) && std::strcmp(t.modelKey,"c008")==0) {
                e.category=L"NPC";e.name=L"Moogle";
            }
        }
        e.distance=distanceXZ(s.player,e.position);rows.push_back(std::move(e));
    }
    return rows;
}
}
#endif
