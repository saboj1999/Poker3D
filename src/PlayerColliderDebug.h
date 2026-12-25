#pragma once
#include "Crouch.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <optional>

namespace Poker3D::PlayerColliderDebug {
// The controller only tests feet in X/Z, not a native capsule in Y.
// Render the exact circular clearance and a pose-dependent height guide.
inline constexpr float controllerRadius=.20f;
inline constexpr float standingGuide=1.464f, seatedGuide=1.12f;
struct Bounds {glm::vec3 feet;float height;bool local;};
inline std::optional<Bounds> sample(bool active,glm::vec3 feet,float crouch,bool seated,bool local) {
    if(!active || !std::isfinite(feet.x) || !std::isfinite(feet.y) || !std::isfinite(feet.z))return {};
    const float c=std::isfinite(crouch)?std::clamp(crouch,0.f,1.f):0.f;
    return Bounds{feet,seated?seatedGuide:standingGuide-Crouch::drop*c,local};
}
}
