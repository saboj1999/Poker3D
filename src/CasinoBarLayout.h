#pragma once
#include <array>
#include <glm/glm.hpp>

namespace Poker3D::CasinoBars {
// Layout values are in B+ shell-local, Y-up metres. Add the same shellOrigin
// as the casino shell; do not parent these to the poker table placement.
struct Visual {const char* model; glm::vec3 local; float yaw;};
inline constexpr glm::vec3 counterRoot{0,0,-37.65f};
inline constexpr glm::vec3 backbarRoot{1.f,0,-40.85f};
inline constexpr glm::vec3 centerpieceBackbarOrigin=backbarRoot; // sealed shelf display follows the relocated center section
inline constexpr glm::vec3 rearAssemblyRoot{1.f,0,-38.40f}; // rear fixtures authored at -2.45m
inline constexpr glm::vec3 counterShift{0,0,-2.85f};
inline constexpr glm::vec3 backbarShift{1.f,0,-3.90f};
inline constexpr float quarterTurn=1.57079632679f;
inline constexpr const char* taps="assets/models/centerpiece-bar/grand-bar-tap-bank-caldera.glb";
inline constexpr const char* satellite="assets/models/high-roller-bar/high-roller-bar-closed-static-caldera.glb";
inline constexpr std::array<Visual,14> visuals{{
    {"assets/models/centerpiece-bar/grand-bar-counter-functional-caldera.glb",counterRoot,0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-functional-caldera.glb",backbarRoot,0},
    {"assets/models/centerpiece-bar/grand-bar-workstation-caldera.glb",counterRoot,0},
    {"assets/models/centerpiece-bar/grand-bar-staff-door-caldera.glb",glm::vec3{-4.3775f,0.5600f,-35.2650f}+counterShift,0},
    {"assets/models/centerpiece-bar/grand-bar-staff-door-caldera.glb",glm::vec3{-2.1725f,0.5600f,-35.2650f}+counterShift,0},
    {"assets/models/centerpiece-bar/grand-bar-staff-door-caldera.glb",glm::vec3{1.5025f,0.5600f,-35.2650f}+counterShift,0},
    {"assets/models/centerpiece-bar/grand-bar-staff-door-caldera.glb",glm::vec3{3.7075f,0.5600f,-35.2650f}+counterShift,0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-door-caldera.glb",glm::vec3{-4.3925f,0.4900f,-36.6100f}+backbarShift,0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-door-caldera.glb",glm::vec3{-1.7375f,0.4900f,-36.6100f}+backbarShift,0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-door-caldera.glb",glm::vec3{0.9175f,0.4900f,-36.6100f}+backbarShift,0},
    {"assets/models/centerpiece-bar/grand-bar-backbar-door-caldera.glb",glm::vec3{3.5725f,0.4900f,-36.6100f}+backbarShift,0},
    {taps,glm::vec3{-2.25f,1.066f,-35.525f}+counterShift,0},
    {taps,glm::vec3{2.25f,1.066f,-35.525f}+counterShift,0},
    {"assets/models/main-bar-end-returns/wh-main-counter-end-returns-v004-caldera.glb",{0,0,0},0}, // baked shell-local; not a counter child
}};
struct Box {glm::vec3 center,half;}; // AABBs in shell-local coordinates (yaw already baked).
inline constexpr std::array<Box,11> bodies{{
    {{0,.6015f,-37.695f},{4.594f,.6015f,.939f}},
    {{1.f,1.964f,-40.8505f},{4.57f,1.964f,.3705f}},
    // Each fitted v007 end return has separate strip, lowered crown, and blind cap.
    // Crown tops align to y=1.1094; exact XZ and all other bodies unchanged.
    {{-4.635f,.5415f,-38.3125f},{.04f,.5415f,.3625f}},
    {{-4.635f,1.0962f,-38.055f},{.04f,.0132f,.105f}},
    {{-4.5185f,.5415f,-38.657f},{.0765f,.5415f,.018f}},
    {{4.635f,.5415f,-38.3125f},{.04f,.5415f,.3625f}},
    {{4.635f,1.0962f,-38.055f},{.04f,.0132f,.105f}},
    {{4.5185f,.5415f,-38.657f},{.0765f,.5415f,.018f}},
    {{1.f,2.17f,-41.39f},{4.77f,2.17f,.12f}}, // sealed niche rear
    {{-3.71f,2.17f,-40.995f},{.06f,2.17f,.515f}}, // west return (stockroom doorway outside)
    {{5.71f,2.17f,-40.995f},{.06f,2.17f,.515f}},
}};
// Object-only roof proxy: no footprint obstruction to normal floor navigation.
inline constexpr Box nicheRoof{{1.f,4.22f,-40.995f},{4.77f,.12f,.515f}};
}
