#pragma once
#include <glm/glm.hpp>
#include <array>
#include <cmath>

namespace Poker3D {
struct RoomProp {
    const char* model;
    glm::vec3 floorOrigin;
    glm::vec3 halfSize;
    int yawQuarter{};
    constexpr float yaw() const {return float(yawQuarter)*1.57079632679f;}
    constexpr glm::vec3 worldHalf() const {return yawQuarter%2 ? glm::vec3(halfSize.z,halfSize.y,halfSize.x):halfSize;}
    constexpr glm::vec3 center() const { return floorOrigin + glm::vec3(0.f,halfSize.y,0.f); }
    bool blocksWalk(glm::vec3 p, float radius) const {
        const auto d=p-floorOrigin;
        const auto half=worldHalf(); return std::abs(d.x)<half.x+radius && std::abs(d.z)<half.z+radius;
    }
    bool blocksCamera(glm::vec3 p, float radius) const {
        return p.y>floorOrigin.y-radius && p.y<floorOrigin.y+2.f*halfSize.y+radius &&
               blocksWalk(p,radius);
    }
};
// GLBs use floor-centered origins. The prize booth is baked to face -X.
inline constexpr std::array<RoomProp,3> roomProps{{
    {"assets/models/cashier-counter/cashier-counter-caldera.glb",{-2.73f,0.f,-3.51f},{.995f,.9725f,.439f}},
    {"assets/models/night-shift-jukebox/night-shift-jukebox-caldera.glb",{2.94f,0.f,-3.60f},{.452f,.7325f,.34625f}},
    {"assets/models/prize-booth/prize-booth-caldera.glb",{3.99f,0.f,.55f},{.457f,1.02275f,.79f}},
}};
}
