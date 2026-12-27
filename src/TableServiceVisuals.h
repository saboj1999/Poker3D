#pragma once
#include <array>
#include <glm/glm.hpp>

namespace Poker3D::TableService {
struct Mount { const char* model; glm::vec3 shell; float yaw; };
inline constexpr char houseCoaster[]="assets/models/table-service/wh-service-coaster-house-caldera.glb";
inline constexpr char reserveCoaster[]="assets/models/table-service/wh-service-coaster-reserve-caldera.glb";
inline constexpr char tray[]="assets/models/table-service/wh-service-ledge-tray-caldera.glb";
inline constexpr char napkins[]="assets/models/table-service/wh-service-napkin-holder-caldera.glb";
// Non-playing service edges: back-of-hall centerpiece and upper west bar.
// Counter tops and tray inset are sampled from the shipped flattened GLBs.
inline constexpr std::array<Mount,4> visuals{{
    {tray,{-1.25f,1.2035f,-34.50f},0.f},
    {napkins,{-1.33f,1.224f,-34.50f},0.f},
    {houseCoaster,{-.75f,1.2035f,-34.50f},0.f},
    {reserveCoaster,{-35.88f,6.6405f,-11.20f},1.57079632679f},
}};
}
