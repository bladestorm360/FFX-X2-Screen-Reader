#pragma once
#include "navigation_scene.hpp"
#include <algorithm>
namespace ffx::nav {
// Kilika uses two scripted approaches to each of these doors. The paired
// crossing entries load the same room and entrance. Keep the guide's worker
// only when both are present on the same copied line in this script part.
inline void mergeKilikaDoor(const Scene& observation,unsigned part,std::vector<Entity>& entities,unsigned primary,unsigned alias) {
    const auto find=[&](unsigned local) {
        return std::find_if(entities.begin(),entities.end(),[&](const Entity& e) {
            if(e.worker<0 || unsigned(e.worker)>=observation.count || e.category!=L"Exit" || e.inactive ||
                !e.zone.valid || !e.zone.crossing || e.zone.shape!=2) return false;
            const auto& w=observation.workers[e.worker];
            return w.part==part && w.local==local;
        });
    };
    const auto a=find(primary),b=find(alias);
    if(a==entities.end() || b==entities.end()) return;
    const auto same=[](Point p,Point q) {return p.x==q.x && p.y==q.y && p.z==q.z;};
    if(same(a->zone.center,b->zone.center) && same(a->zone.end,b->zone.end) &&
        a->zone.height==b->zone.height && a->zone.range==b->zone.range) entities.erase(b);
}
}
