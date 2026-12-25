#pragma once

namespace Poker3D::CasinoExteriorBounds {
// Transport sanity envelope for the exported city, not a movement barrier.
// Actual support and walls are admitted by CasinoArrival's geometry query.
inline constexpr float minX=-452.f, maxX=452.f;
inline constexpr float minZ=-116.f, maxZ=206.f;
inline constexpr float maxPoseY=3.45f;
// Covers the full 900 x 318 m authored shell from any walkable position,
// including the skyline and the third-person camera's extra offset.
inline constexpr float viewFar=2500.f, indoorViewFar=250.f;
template<class Engine>
void applyViewRange(Engine& engine,bool exterior) {
    if constexpr(requires { engine.setViewFarPlane(viewFar); })
        engine.setViewFarPlane(exterior?viewFar:indoorViewFar);
}
}
