#pragma once
#include "PlayerColliderDebug.h"
#include <array>
#include <span>

namespace Poker3D::ChairCollisions {
struct Box {
    glm::vec3 center;
    glm::vec3 half;
    bool blocks(glm::vec3 feet) const {
        const auto local=feet-center;
        // Closest point on the box's floor projection vs. the walking radius.
        const auto dx=std::max(0.f,std::abs(local.x)-half.x);
        const auto dz=std::max(0.f,std::abs(local.z)-half.z);
        constexpr float r=PlayerColliderDebug::controllerRadius;
        return dx*dx+dz*dz<r*r;
    }
};
// Bounds measured from the supplied Caldera GLBs' baked POSITION accessors.
// Roulette bound includes the existing 0.84 y-scale and 180-degree yaw.
constexpr Box poker(glm::vec3 anchor) {return {anchor+glm::vec3(0,.255f,0),{.217f,.255f,.217f}};}
constexpr Box roulette(glm::vec3 anchor,bool end=false) {
    if(end)return {anchor+glm::vec3(.0215f,.479f,0),{.257f,.479f,.238f}};
    return {anchor+glm::vec3(0,.479f,.0215f),{.238f,.479f,.257f}};
}
inline bool blocks(std::span<const Box> chairs,glm::vec3 feet) {
    return std::any_of(chairs.begin(),chairs.end(),[&](const auto& b){return b.blocks(feet);});
}
// A seated avatar intentionally overlaps its own stool. Only the host's
// assigned seat may make this exception, never the motion flag on its own.
inline bool admitsPose(std::span<const Box> chairs,glm::vec3 feet,
                       std::optional<glm::vec3> assignedSeat,bool sitting) {
    if(!blocks(chairs,feet)) return true;
    if(!sitting || !assignedSeat) return false;
    const auto d=feet-*assignedSeat;
    return std::abs(d.y)<.07f && d.x*d.x+d.z*d.z<=.06f*.06f;
}
}
