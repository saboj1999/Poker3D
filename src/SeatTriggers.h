#pragma once
#include "InteractionBounds.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace Poker3D {
struct SeatTrigger {
    glm::vec3 anchor;
    static constexpr glm::vec3 extents{.40f,.55f,.64f};
    constexpr glm::vec3 center() const { return anchor + glm::vec3(0,.57f,0); }

    bool containsPlayer(glm::vec3 feet) const {
        const auto d = glm::abs(feet-anchor);
        return d.x <= extents.x && d.z <= extents.z && d.y <= .2f;
    }
};

inline std::optional<std::size_t> selectSeat(const std::array<SeatTrigger,4>& seats,
                                              glm::vec3 feet, glm::vec3 viewOrigin, glm::vec3 forward) {
    constexpr float aimedReach = 1.2f;
    constexpr float viewRange = 4.5f; // includes the third-person camera boom
    // Conservative block made from the table top's central rectangular section.
    // Use it to prevent direct aiming through the table, not for proximity or locomotion.
    const auto blocker = rayBox(viewOrigin,forward,{0,.75f,0},{.67f,.06f,.56f},viewRange);
    float bestRay = blocker.value_or(viewRange);
    float bestNear = std::numeric_limits<float>::infinity();
    std::optional<std::size_t> aimed, nearby;
    for (std::size_t i = 0; i < seats.size(); ++i) {
        const auto& seat = seats[i];
        const auto delta = feet-seat.anchor;
        const float d2 = delta.x*delta.x + delta.z*delta.z;
        if (seat.containsPlayer(feet) && d2 < bestNear) {
            bestNear = d2;
            nearby = i;
        }
        if (d2 > aimedReach*aimedReach) continue;
        if (const auto ray = rayBox(viewOrigin,forward,seat.center(),seat.extents,bestRay);
            ray && *ray < bestRay) {
            bestRay = *ray;
            aimed = i;
        }
    }
    return aimed ? aimed : nearby;
}
} // namespace Poker3D
