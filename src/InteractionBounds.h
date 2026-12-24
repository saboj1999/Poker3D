#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <glm/glm.hpp>

namespace Poker3D {
inline std::optional<float> rayBox(glm::vec3 origin, glm::vec3 direction,
                                   glm::vec3 center, glm::vec3 extents, float maxDistance) {
    if (!(maxDistance >= 0.f) || !std::isfinite(maxDistance)) return {};
    for (int axis = 0; axis != 3; ++axis)
        if (!std::isfinite(origin[axis]) || !std::isfinite(direction[axis]) ||
            !std::isfinite(center[axis]) || !(extents[axis] >= 0.f) || !std::isfinite(extents[axis])) return {};
    if (glm::dot(direction,direction) < 1.e-8f) return {};
    float near = 0.f, far = maxDistance;
    for (int axis = 0; axis != 3; ++axis) {
        const float min = center[axis]-extents[axis], max = center[axis]+extents[axis];
        if (std::abs(direction[axis]) < 1e-6f) {
            if (origin[axis] < min || origin[axis] > max) return {};
            continue;
        }
        float enter = (min-origin[axis])/direction[axis], exit = (max-origin[axis])/direction[axis];
        if (enter > exit) std::swap(enter,exit);
        near = std::max(near,enter);
        far = std::min(far,exit);
        if (near > far) return {};
    }
    return near;
}

struct InteractionBounds {
    glm::vec3 center,half;
    std::optional<float> hit(glm::vec3 origin,glm::vec3 forward,float maxDistance) const {
        return rayBox(origin,forward,center,half,maxDistance);
    }
    bool aimedWithin(glm::vec3 origin,glm::vec3 forward,glm::vec3 actor,
                     float reach,float rayRange) const {
        const auto offset=center-actor;
        return glm::dot(offset,offset)<=reach*reach && hit(origin,forward,rayRange).has_value();
    }
};
inline constexpr glm::vec3 catPetHalf{.31f,.24f,.31f};
inline constexpr glm::vec3 looseItemHalf{.21f,.21f,.21f};
inline constexpr glm::vec3 boothAimPadding{.16f,.12f,.16f};
}
