#pragma once
#include "navigation.hpp"
#include "profile.hpp"
#if FFX2_SUPPORT
#include "ffx2_menu_snapshot.hpp"
#include "ffx2_text.hpp"
#include <cstring>

namespace ffx::x2nav {
// Local zero owns a derived ledge marker. This is not an ATEL worker type.
inline constexpr unsigned RuinsGuide=0x100;
inline uintptr_t fieldAddress(Ffx2Only key) {return address(0)+ffx2Rva(key);}
struct Pose {
    uintptr_t actor=0,actors=0;
    unsigned count=0,room=0;
    int floor=-1;
    float yaw=0;
    Point player,forward;
    bool camera=false,viaPlayerWorker=false;
};
struct Target {
    unsigned worker=0,local=0,kind=0,model=0;
    unsigned entry=0;
    uintptr_t record=0,actor=0,chunk=0,header=0;
    Point position,end;
    Point talkCenter;
    float talkRange=0,talkHeight=0,talkAngle=0,lineHeight=0;
    char modelKey[16]{};
    int party=-1;
    bool shop=false,speaker=false,bridgePilot=false;
    std::array<uint8_t,40> label{};
    unsigned labelBytes=0;
    unsigned scriptLength=0,scriptWorkers=0;
    char script[16]{};
};
inline bool scriptIs(const Target& t,const char* name,unsigned length,unsigned workers) {
    return t.scriptLength==length && t.scriptWorkers==workers && std::strncmp(t.script,name,sizeof t.script)==0;
}
struct Targets {
    unsigned count=0;
    std::array<Target,500> rows;
    ffx2text::FieldIconNames::value_type action{};
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    unsigned charsetBytes=0;
};
int reidentifiedWorker(const Targets&,const Target&,bool sameRevision);
// Raised controls, tutorial crossings, ruins holds and route climbs share it.
inline std::wstring fieldActionKey(const Targets& targets) {
    if(!targets.action.front() || targets.action.back()) return {};
    return ffx2text::menuLine(targets.action.data());
}
enum class PoseFailure {None,Unavailable,Controller,NullActor,InactiveActor,Position,Yaw,Room,ControlTransition,PlayerWorker};
// A failed read suppresses field activity but cannot arm an encounter.
enum class BattleState { Unknown, Field, Battle };
BattleState battleState();
bool fieldWorld();
// The pilot pad may hold state 137. Only a terminal arrival check can use
// that pose. All other callers require player control and clear flags.
enum class PoseUse { Navigation, PilotPad };
bool fieldPose(Pose&,PoseFailure* failure=nullptr,PoseUse use=PoseUse::Navigation);
bool fieldTargets(const Pose&,Targets&);
// Owned scalar evidence for the first failed guard; formatting stays on the log worker.
struct TargetChange {
    const char* field=nullptr;
    double before=0,after=0;
    bool differs(const char* name,double oldValue,double newValue) {
        if(oldValue==newValue) return false;
        field=name;before=oldValue;after=newValue;return true;
    }
};
bool currentTarget(const Pose&,const Target&,const char** why=nullptr,TargetChange* change=nullptr,Target* refreshed=nullptr);
struct PilotTalkState {
    uint16_t state=0;
    uint8_t flags36=0,aa=0,ab=0;
};
bool pilotPadTarget(const Pose&,Target&,TargetChange&,PilotTalkState&);
struct TalkView {
    Point player{};
    float facing=0;
    bool valid=false;
};
enum class Facing { Unknown, Away, Toward };
TalkView captureTalkView();
Facing talkFacing(const TalkView&,const Target&);
std::vector<Entity> fieldEntities(const Pose&,const Targets&,bool finishBase=false);
}
#endif
