#pragma once
#include <array>
#include <glm/glm.hpp>
#include "CasinoBarLayout.h"

namespace Poker3D::TableService {
struct Mount { const char* model; glm::vec3 shell; float yaw; };
inline constexpr char houseCoaster[]="assets/models/table-service/wh-service-coaster-house-caldera.glb";
inline constexpr char reserveCoaster[]="assets/models/table-service/wh-service-coaster-reserve-caldera.glb";
inline constexpr char tray[]="assets/models/table-service/wh-service-ledge-tray-caldera.glb";
inline constexpr char napkins[]="assets/models/table-service/wh-service-napkin-holder-caldera.glb";
// Non-playing service edges: back-of-hall centerpiece and upper west bar.
// Counter tops and tray inset are sampled from the shipped flattened GLBs.
// The three main props are counter-local: when B+ relocates the counter,
// the decorative service props must follow the same root exactly once.
inline constexpr std::array<Mount,4> visuals{{
    {tray,CasinoBars::counterRoot+glm::vec3(-1.25f,1.2035f,.30f),0.f},
    {napkins,CasinoBars::counterRoot+glm::vec3(-1.33f,1.224f,.30f),0.f},
    {houseCoaster,CasinoBars::counterRoot+glm::vec3(-.75f,1.2035f,.30f),0.f},
    {reserveCoaster,{-35.88f,6.6405f,-11.20f},1.57079632679f},
}};
}
