#pragma once
#include "EntrancePreviewState.h"
#include <string>

namespace Poker3D::EntrancePreview {
inline constexpr float outdoorAmbient=.30f;
inline glm::vec3 doorMarker(const Layout& layout) {
    return layout.doorway.center+glm::vec3(0,1.08f,.26f);
}
inline std::string doorWaypoint(const Layout& layout,glm::vec3 feet,glm::vec3 forward) {
    const glm::vec2 delta(layout.doorway.center.x-feet.x,layout.doorway.center.z-feet.z);
    const glm::vec2 view(forward.x,forward.z);
    const float distance=glm::length(delta), forwardLength=glm::length(view);
    if(!std::isfinite(distance) || !std::isfinite(forwardLength)) return {};
    std::string direction;
    if(distance>.05f && forwardLength>.001f) {
        const auto aim=delta/distance, facing=view/forwardLength;
        const float f=glm::dot(aim,facing), side=glm::dot(aim,glm::vec2(-facing.y,facing.x));
        direction=f>.965f ? "Ahead" : f<-.965f ? "Behind you" : side>0.f ? "Right" : "Left";
    }
    return "Entrance: "+(direction.empty()?std::string{}:direction+"  ")+
           std::to_string(static_cast<int>(std::ceil(std::min(distance,999.f))))+" m";
}
}
