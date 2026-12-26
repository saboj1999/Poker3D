#pragma once
#include "CasinoGameplayLayout.h"
#include "InteractionBounds.h"
#include "RoomProps.h"

namespace Poker3D::PartyCover {
// The installed SDK has no public solid-world query. Use the exact registered
// prop/bar boxes and the authored wall/navigation mask as a conservative
// ground-floor fallback, not render-mesh bounds.
inline bool blocked(glm::vec3 from,glm::vec3 dir,float range,bool casino) {
    for(const auto& prop:roomProps) {
        if(const auto hit=rayBox(from,dir,prop.center(),prop.halfSize,range);
            hit && *hit<range) return true;
    }
    if(!casino) return false;
    for(const auto& solid:CasinoBars::bodies) {
        if(const auto hit=rayBox(from,dir,solid.center+CasinoGameplayLayout::shellOrigin,solid.half,range);
            hit && *hit<range) return true;
    }
    if(from.y<.6f || from.y>2.35f) return false;
    const auto localFrom=from-CasinoGameplayLayout::shellOrigin;
    // Spawn/chair surfaces can be marginally outside the walkable floor.
    const auto inside=[](glm::vec3 p){return EntrancePreview::walkable(EntrancePreview::Scene::Interior,p);};
    bool inWalkable=inside(localFrom);
    for(float t=.10f;t<range-.08f;t+=.10f) {
        const auto p=localFrom+dir*t;
        if(p.y<.5f || p.y>2.35f) break;
        const bool at=inside(p);
        if(inWalkable && !at) return true;
        inWalkable=at;
    }
    return false;
}
}
