#pragma once
#include "CasinoGameplayLayout.h"
#include <array>

namespace Poker3D::InteriorLighting {
struct Beam {
    glm::vec3 from, target, color; // Authored GLB coordinates; Y-up, metres.
    float range, inner, outer;
};
inline constexpr std::array<Beam,5> baseline{{
    // Both centers were sampled on the *inside* of the v018 dome. The open
    // central oculus is not covered or used as a light mount.
    {{-11.f,13.8f,-8.4f},{-9.f,26.99f,-8.4f},{4.65f,3.32f,1.82f},28.f,18.f,34.f},
    {{ 11.f,13.8f,-8.4f},{ 9.f,26.99f,-8.4f},{4.35f,3.35f,2.18f},28.f,18.f,34.f},
    // Arrival lobby, transition into grand hall, and West Poker Lounge approach.
    {{0.f,4.75f,13.0f},{0.f,0.f,12.65f},{1.32f,1.12f,.89f},12.f,32.f,54.f},
    {{0.f,7.2f,1.75f},{0.f,0.f,1.05f},{1.40f,1.27f,1.05f},19.f,37.f,58.f},
    {{-27.8f,4.8f,-22.4f},{-30.f,0.f,-22.6f},{1.38f,1.12f,.85f},11.f,33.f,53.f}
}};
constexpr Beam tablePool(glm::vec3 worldOrigin,float mount,float tableHeight,glm::vec3 color,float range) {
    const auto shell=worldOrigin-CasinoGameplayLayout::shellOrigin;
    return {shell+glm::vec3(0,mount,.38f),shell+glm::vec3(0,tableHeight,0),color,range,18.f,30.f};
}
inline constexpr std::array<Beam,16> beams{{
    // Broad restrained coffer washes; preserve the open blue skylight.
    {{-11.f,13.8f,-8.4f},{-9.f,26.99f,-8.4f},{3.05f,2.24f,1.44f},27.f,20.f,36.f},
    {{ 11.f,13.8f,-8.4f},{ 9.f,26.99f,-8.4f},{2.84f,2.26f,1.69f},27.f,20.f,36.f},
    {{0.f,4.75f,13.f},{0.f,0.f,12.65f},{1.24f,1.04f,.81f},11.f,32.f,52.f},
    {{0.f,7.2f,1.75f},{0.f,0.f,1.05f},{1.13f,1.06f,1.03f},16.f,39.f,57.f},
    {{-27.8f,4.8f,-22.4f},{-30.f,0.f,-22.6f},{1.23f,.99f,.77f},10.f,33.f,49.f},
    // Derive pools from stage anchors, so lights follow table, chairs and triggers.
    tablePool(CasinoGameplayLayout::pokerOrigins[0],7.2f,.8f,{1.65f,1.28f,.91f},13.5f),
    tablePool(CasinoGameplayLayout::pokerOrigins[1],4.2f,.8f,{1.43f,1.15f,.88f},8.f),
    tablePool(CasinoGameplayLayout::rouletteOrigins[0],7.2f,1.f,{1.73f,1.46f,1.18f},13.5f),
    tablePool(CasinoGameplayLayout::rouletteOrigins[1],4.2f,1.f,{1.38f,1.17f,.93f},8.f),
    tablePool(CasinoGameplayLayout::cardTableOrigin(0,0),4.2f,.82f,{1.25f,1.06f,.86f},7.f),
    tablePool(CasinoGameplayLayout::cardTableOrigin(0,1),4.2f,.82f,{1.25f,1.06f,.86f},7.f),
    tablePool(CasinoGameplayLayout::cardTableOrigin(1,0),6.7f,.82f,{1.18f,1.00f,.84f},10.f),
    tablePool(CasinoGameplayLayout::cardTableOrigin(1,1),6.7f,.82f,{1.18f,1.00f,.84f},10.f),
    tablePool(CasinoGameplayLayout::chessOrigin,4.2f,.78f,{.8f,.71f,.58f},6.f),
    {{0.f,4.2f,-35.25f},{0.f,.95f,-37.65f},{1.60f,1.16f,.74f},9.f,24.f,42.f},
    {{1.f,3.2f,-39.62f},{1.f,1.8f,-40.85f},{1.24f,.82f,.48f},8.f,27.f,47.f}
}};
constexpr glm::vec3 world(glm::vec3 local) {return CasinoGameplayLayout::shellOrigin+local;}
}
