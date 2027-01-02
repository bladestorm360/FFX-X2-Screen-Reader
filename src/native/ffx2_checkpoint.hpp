#pragma once
#include "profile.hpp"
#include <cstring>
#include <cmath>
#include <cstddef>
#include <string_view>

namespace ffx::x2checkpoint {
inline bool room(unsigned id) {return id==70 || id==71;}

struct Actor {
    uint16_t model;
    uint8_t active,padding[9];
    float x,y,z;
};
static_assert(offsetof(Actor,x)==0xc && sizeof(Actor)==24);

struct Snapshot {
    unsigned lead;
    Actor actors[Ffx2ActorLimit];
};
static_assert(offsetof(Snapshot,actors)==sizeof(unsigned) && sizeof(Actor)%sizeof(wchar_t)==0);

inline unsigned capture(Snapshot& snapshot) {
    const auto base=address(0);
    const auto actors=read<uintptr_t>(base+ffx2Rva(Ffx2Only::FieldActors));
    const auto count=read<unsigned>(base+ffx2Rva(Ffx2Only::FieldActorCount));
    if(!actors || !count || count>Ffx2ActorLimit ||
       actors>UINTPTR_MAX-((count-1)*Ffx2ActorStride+sizeof(Actor)-1)) return 0;

    // Checkpoint scenes clear ControlledActor. The first record is the party lead.
    const auto player=read<uintptr_t>(base+ffx2Rva(Ffx2Only::ControlledActor));
    snapshot.lead=0;
    if(player>=actors && (player-actors)%Ffx2ActorStride==0 && (player-actors)/Ffx2ActorStride<count)
        snapshot.lead=static_cast<unsigned>((player-actors)/Ffx2ActorStride);

    // Copy only the 24-byte prefix. Model, activity and distance checks run on preparation.
    for(unsigned i=0;i<count;++i)
        if(!copy(actors+i*Ffx2ActorStride,&snapshot.actors[i],sizeof(Actor))) return 0;
    return static_cast<unsigned>((offsetof(Snapshot,actors)+count*sizeof(Actor))/sizeof(wchar_t));
}

inline unsigned guards(std::wstring_view tail) {
    const auto bytes=tail.size()*sizeof(wchar_t);
    constexpr auto LeadBytes=offsetof(Snapshot,actors);
    if(bytes<=LeadBytes || bytes>sizeof(Snapshot) || (bytes-LeadBytes)%sizeof(Actor)) return 0;
    const auto count=(bytes-LeadBytes)/sizeof(Actor);
    Snapshot snapshot;
    std::memcpy(&snapshot,tail.data(),bytes);
    if(snapshot.lead>=count) return 0;
    const auto& lead=snapshot.actors[snapshot.lead];
    if(!std::isfinite(lead.x) || !std::isfinite(lead.z)) return 0;
    unsigned guards=0;
    for(unsigned i=0;i<count;++i) {
        const auto& actor=snapshot.actors[i];
        if(i==snapshot.lead || !actor.active || actor.model<8277 || actor.model>8279) continue;
        const double x=static_cast<double>(actor.x)-lead.x,z=static_cast<double>(actor.z)-lead.z;
        if(x*x+z*z<=66*66) ++guards;
    }
    return guards;
}
}
