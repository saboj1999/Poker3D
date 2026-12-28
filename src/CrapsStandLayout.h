#pragma once
#include "CrapsPreview.h"
#include <cmath>
namespace Poker3D::CrapsStandLayout {
inline constexpr unsigned standCount=4;
inline constexpr float sideTolerance=.12f, outwardReach=.50f;
// Four prior authored clearance witnesses become candidate standing zones;
// dealer witness is NOT a player slot. No body, seat or collider added.
// The owning host must additionally validate accepted role/pose and actual
// source-supported floor on each request. No claiming from above or behind.
inline bool near(bool installed,unsigned stand,glm::vec3 feet){
    if(!installed||stand>=standCount||!std::isfinite(feet.x)||!std::isfinite(feet.y)||!std::isfinite(feet.z)
       ||std::abs(feet.y-CrapsPreview::origin.y)>.06f)return false;
    const auto local=feet-CrapsPreview::origin;
    const auto anchor=CrapsPreview::stands[stand];
    const float outward=(local.z-anchor.z)*(anchor.z>0?1.f:-1.f);
    return std::abs(local.x-anchor.x)<=sideTolerance && outward>=-.005f && outward<=outwardReach
        && !CrapsPreview::blocksFeet(true,feet);
}
}
