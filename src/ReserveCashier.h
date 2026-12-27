#pragma once
#include <glm/glm.hpp>
#include <cmath>

namespace Poker3D::ReserveCashier {
// Preserve the exact v002 collision footprint; v008 is visual-only.
inline constexpr const char* model="assets/models/reserve-cashier-upstairs-v008/WH-reserve-cashier-upstairs-combined-v008-caldera.glb";
inline constexpr glm::vec3 origin{-43.28f,5.44f,-14.f};
inline constexpr float yaw=1.57079632679f;
inline constexpr const char* doorModel="assets/models/reserve-cashier-upstairs-v008/reserve-staff-door-caldera.glb";
// Approved independent visual leaf parked inward, no authorization or physics.
// Hinge local (1.480,0,.260), relative +80 degrees, existing cage yaw +90.
inline constexpr glm::vec3 doorOrigin{-43.020f,5.44f,-15.480f};
inline constexpr float doorYaw=2.96705972839f;
inline constexpr const char* runtimeMarker="POKER3D_RESERVE_CASHIER_V008";
inline constexpr glm::vec3 min=origin+glm::vec3(-1.080f,0.f,-1.615f);
inline constexpr glm::vec3 max=origin+glm::vec3(1.105f,2.630f,1.600f);
inline bool overlapsXZ(glm::vec3 p,float radius) {
    return p.x>min.x-radius && p.x<max.x+radius && p.z>min.z-radius && p.z<max.z+radius;
}
// The cage remains visual-only. Guard the entire footprint, including the
// inward parked leaf, so
// players cannot enter its stock room. No exchange target or seat is added.
inline bool blocksWalk(glm::vec3 eye,float radius) {
    return eye.y>origin.y+1.f && eye.y<max.y+1.47f && overlapsXZ(eye,radius);
}
inline bool blocksCamera(glm::vec3 eye,float radius) {
    return eye.y>min.y-radius && eye.y<max.y+radius && overlapsXZ(eye,radius);
}
}
