#pragma once
#include <array>
#include <glm/glm.hpp>

namespace Poker3D::ReservePlan {
enum class Use { PreviewProp, Jukebox, ManageLater };
struct Slot {
    const char* label;
    const char* model;
    glm::vec3 shellOrigin;
    float yaw;
    glm::vec2 halfXZ; // Conservative world-aligned footprint; no generation of physics or play IDs.
    glm::vec2 approach; // Shell-local position of a reserved player approach.
    Use use;
};
inline constexpr float floor=5.44f, east=1.570796327f, west=-east, north=3.141592654f, south=0.f;
inline constexpr const char* jukebox="assets/models/night-shift-jukebox/night-shift-jukebox-caldera.glb";
inline constexpr std::array<Slot,21> slots{{
    {"Reserve Poker", "assets/models/poker-redesign/regular-poker-table-shell-caldera.glb",{-37.8f,floor,-23.f},south,{1.25f,.58f},{-37.8f,-21.5f},Use::PreviewProp},
    {"Poker private alcove A",nullptr,{-44.f,floor,-19.9f},east,{0,0},{-44,-19.9f},Use::ManageLater},
    {"Poker private alcove B",nullptr,{-44.f,floor,-27.4f},east,{0,0},{-44,-27.4f},Use::ManageLater},
    {"Poker lounge jukebox",jukebox,{-46.f,floor,-23.f},east,{.346f,.452f},{-44.9f,-23.f},Use::Jukebox},
    {"Reserve Roulette","assets/models/roulette/roulette-table-body-caldera.glb",{-37.8f,floor,1.15f},south,{1.58f,.76f},{-37.8f,2.75f},Use::PreviewProp},
    {"Roulette lounge jukebox",jukebox,{-46.5f,floor,0.f},east,{.346f,.452f},{-45.4f,0.f},Use::Jukebox},
    {"Reserve Bar","assets/models/high-roller-bar/high-roller-bar-closed-static-caldera.glb",{-34.0f,floor,-8.65f},north,{1.5f,.685f},{-34.0f,-9.70f},Use::PreviewProp},
    {"Reserve Bar jukebox",jukebox,{-32.f,floor,-13.15f},south,{.452f,.346f},{-32.f,-12.05f},Use::Jukebox},
    {"West amenities jukebox",jukebox,{-45.8f,floor,-7.5f},east,{.346f,.452f},{-44.7f,-7.5f},Use::Jukebox},
    {"Reserve Baccarat","assets/models/baccarat/baccarat-emerald.glb",{37.f,floor,-23.4f},south,{1.386f,.98f},{37.f,-21.8f},Use::PreviewProp},
    {"Reserve Blackjack","assets/models/blackjack/blackjack-emerald.glb",{41.5f,floor,-23.4f},south,{1.325f,.88f},{41.5f,-21.8f},Use::PreviewProp},
    {"Card Salon jukebox",jukebox,{46.f,floor,-23.f},west,{.346f,.452f},{44.9f,-23.f},Use::Jukebox},
    {"Social nook soft seating",nullptr,{32.65f,floor,-10.85f},west,{0,0},{32.65f,-10.85f},Use::ManageLater},
    {"Private lounge area",nullptr,{35.25f,floor,-12.15f},north,{0,0},{35.25f,-12.15f},Use::ManageLater},
    {"Social nook jukebox",jukebox,{36.4f,floor,-8.3f},west,{.346f,.452f},{35.3f,-8.3f},Use::Jukebox},
    {"Reserve cafe (proposed)",nullptr,{33.8f,floor,-11.8f},west,{0,0},{33.8f,-11.8f},Use::ManageLater},
    {"Reserve Craps placeholder",nullptr,{39.4f,floor,.98f},south,{0,0},{39.4f,.98f},Use::ManageLater},
    {"Craps reserve jukebox",jukebox,{46.45f,floor,.5f},west,{.346f,.452f},{45.35f,.5f},Use::Jukebox},
    {"East amenities jukebox",jukebox,{46.6f,floor,-12.1f},west,{.346f,.452f},{45.5f,-12.1f},Use::Jukebox},
    {"Future guest-room fixtures",nullptr,{43.15f,floor,-10.85f},south,{0,0},{43.15f,-10.85f},Use::ManageLater},
    // The previously approved independent v007 service companion; append only
    // to preserve all existing slot indices and jukebox source IDs.
    {"Reserve Bar Service","assets/models/high-roller-bar/high-roller-bar-service-station-caldera.glb",{-36.01f,floor,-8.31f},north,{.46f,.32f},{-36.01f,-9.36f},Use::PreviewProp}
}};
// Static roulette presentation only; never add the animation/physics ball,
// trigger volumes, chair interactions, or a third RouletteRound controller.
struct Part { const char* model; glm::vec3 shell; float yaw; };
inline constexpr std::array<Part,4> rouletteParts{{
    {"assets/models/roulette/roulette-bowl-caldera.glb",{-38.78f,6.444f,1.15f},south},
    {"assets/models/roulette/roulette-rotor-caldera.glb",{-38.78f,6.444f,1.15f},south},
    {"assets/models/roulette/roulette-ball-caldera.glb",{-38.378f,6.620f,1.15f},south},
    {"assets/models/roulette/roulette-payout-placard-caldera.glb",{-36.77f,6.520f,.53f},south}
}};
}
