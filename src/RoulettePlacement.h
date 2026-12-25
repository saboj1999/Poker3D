#pragma once
#include "CasinoGameplayLayout.h"

namespace Poker3D::RoulettePlacement {
// Authored v018 floor. +Z faces the lobby and leaves the West Lounge unmodified.
inline constexpr glm::vec3 origin=CasinoGameplayLayout::rouletteOrigin;
inline constexpr glm::vec3 wheelMount{-.98f,1.004f,0.f};
inline constexpr glm::vec3 placardMount{1.03f,1.08f,-.62f};
inline constexpr glm::vec3 ballPreview{.402f,.176f,0.f};
inline constexpr glm::vec3 obstacleCenter{0.f,.59f,0.f};
inline constexpr glm::vec3 obstacleHalf{1.58f,.59f,.76f};
inline constexpr unsigned tableCount=2;
inline constexpr glm::vec3 originAt(unsigned table) {return CasinoGameplayLayout::rouletteOrigins[table];}
inline constexpr glm::vec3 localToWorld(glm::vec3 position,unsigned table=0) {return originAt(table)+position;}
inline constexpr glm::vec3 worldToLocal(glm::vec3 position,unsigned table=0) {return position-originAt(table);}
inline bool blocksFeet(glm::vec3 world,float radius=.20f) {
    const auto p=worldToLocal(world);
    return std::abs(p.x)<obstacleHalf.x+radius && std::abs(p.z)<obstacleHalf.z+radius;
}
}
