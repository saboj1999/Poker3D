#pragma once
#include <glm/glm.hpp>
#include <cmath>

namespace Poker3D::ReserveCashier {
// Exact v002 combined GLB bounds after authored quarter-turn (+Z becomes +X).
inline constexpr const char* model="assets/models/reserve-cashier-upstairs/WH-reserve-cashier-upstairs-combined-v002-caldera.glb";
inline constexpr glm::vec3 origin{-43.28f,5.44f,-14.f};
inline constexpr float yaw=1.57079632679f;
inline constexpr glm::vec3 min=origin+glm::vec3(-1.080f,0.f,-1.615f);
inline constexpr glm::vec3 max=origin+glm::vec3(1.105f,2.630f,1.600f);
inline bool overlapsXZ(glm::vec3 p,float radius) {
    return p.x>min.x-radius && p.x<max.x+radius && p.z>min.z-radius && p.z<max.z+radius;
}
// The model is a closed visual-only cage. Guard the entire footprint so
// players cannot enter its stock room. No exchange target or seat is added.
inline bool blocksWalk(glm::vec3 eye,float radius) {
    return eye.y>origin.y+1.f && eye.y<max.y+1.47f && overlapsXZ(eye,radius);
}
inline bool blocksCamera(glm::vec3 eye,float radius) {
    return eye.y>min.y-radius && eye.y<max.y+radius && overlapsXZ(eye,radius);
}
}
