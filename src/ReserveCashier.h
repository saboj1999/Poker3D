#pragma once
#include <glm/glm.hpp>
#include <cmath>

namespace Poker3D::ReserveCashier {
// Preserve the exact v002 collision footprint; v009 closes the visual leaf; unchanged guest protection.
inline constexpr const char* model="assets/models/reserve-cashier-upstairs-v009/WH-reserve-cashier-upstairs-combined-v009-caldera.glb";
inline constexpr glm::vec3 origin{-43.28f,5.44f,-14.f};
inline constexpr float yaw=1.57079632679f;
inline constexpr const char* doorModel="assets/models/reserve-cashier-upstairs-v009/reserve-staff-door-caldera.glb";
// Fixed locked staff leaf fitted to actual side jamb; no staff access or interaction.
// Local (1.590,0,.265), relative 0 degrees, existing cage yaw +90.
inline constexpr glm::vec3 doorOrigin{-43.015f,5.44f,-15.590f};
inline constexpr float doorYaw=1.57079632679f;
inline constexpr const char* runtimeMarker="POKER3D_RESERVE_CASHIER_V009";
inline constexpr glm::vec3 min=origin+glm::vec3(-1.080f,0.f,-1.615f);
inline constexpr glm::vec3 max=origin+glm::vec3(1.105f,2.630f,1.600f);
inline bool overlapsXZ(glm::vec3 p,float radius) {
    return p.x>min.x-radius && p.x<max.x+radius && p.z>min.z-radius && p.z<max.z+radius;
}
// Guard the entire footprint including the closed staff leaf. Public
// exchange uses the separate two front-window CashierAccess gate; no staff entry.
inline bool blocksWalk(glm::vec3 eye,float radius) {
    return eye.y>origin.y+1.f && eye.y<max.y+1.47f && overlapsXZ(eye,radius);
}
inline bool blocksCamera(glm::vec3 eye,float radius) {
    return eye.y>min.y-radius && eye.y<max.y+radius && overlapsXZ(eye,radius);
}
}
