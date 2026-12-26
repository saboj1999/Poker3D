#pragma once
#include <array>
#include <glm/glm.hpp>

namespace Poker3D::CasinoBars {
// Layout values are in v021 shell-local, Y-up metres. Add the same shellOrigin
// as the casino shell; do not parent these to the poker table placement.
struct Visual {const char* model; glm::vec3 local; float yaw;};
inline constexpr float quarterTurn=1.57079632679f;
inline constexpr const char* taps="assets/models/centerpiece-bar/grand-bar-tap-bank-caldera.glb";
inline constexpr const char* satellite="assets/models/high-roller-bar/high-roller-bar-closed-static-caldera.glb";
inline constexpr std::array<Visual,15> visuals{{
    {"assets/models/centerpiece-bar/grand-bar-counter-functional-caldera.glb",{0,0,-34.80f},0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-functional-caldera.glb",{0,0,-36.95f},0},
    {"assets/models/centerpiece-bar/grand-bar-workstation-caldera.glb",{0,0,-34.80f},0},
    {"assets/models/centerpiece-bar/grand-bar-staff-door-caldera.glb",{-4.3775f,0.5600f,-35.2650f},0},
    {"assets/models/centerpiece-bar/grand-bar-staff-door-caldera.glb",{-2.1725f,0.5600f,-35.2650f},0},
    {"assets/models/centerpiece-bar/grand-bar-staff-door-caldera.glb",{1.5025f,0.5600f,-35.2650f},0},
    {"assets/models/centerpiece-bar/grand-bar-staff-door-caldera.glb",{3.7075f,0.5600f,-35.2650f},0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-door-caldera.glb",{-4.3925f,0.4900f,-36.6100f},0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-door-caldera.glb",{-1.7375f,0.4900f,-36.6100f},0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-door-caldera.glb",{0.9175f,0.4900f,-36.6100f},0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-door-caldera.glb",{3.5725f,0.4900f,-36.6100f},0},
    {taps,{-2.25f,1.066f,-35.525f},0},
    {taps,{2.25f,1.066f,-35.525f},0},
    {satellite,{-35.f,0,-10.85f},quarterTurn}, // West bar faces +X toward its gallery.
    {satellite,{35.f,0,-10.85f},-quarterTurn} // East bar faces -X toward its gallery.
}};
struct Box {glm::vec3 center,half;}; // AABBs in shell-local coordinates (yaw already baked).
inline constexpr std::array<Box,4> bodies{{
    {{0,.6015f,-34.845f},{4.594f,.6015f,.939f}},
    {{0,1.964f,-36.937f},{4.57f,1.964f,.378f}},
    {{-35.05f,.60f,-10.85f},{.635f,.60f,1.5f}},
    {{35.05f,.60f,-10.85f},{.635f,.60f,1.5f}}
}};
}
