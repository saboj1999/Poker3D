#pragma once

namespace Poker3D::CasinoExteriorBounds {
// Transport sanity envelope for the exported city, not a movement barrier.
// Actual support and walls are admitted by CasinoArrival's geometry query.
inline constexpr float minX=-452.f, maxX=452.f;
inline constexpr float minZ=-116.f, maxZ=206.f;
inline constexpr float maxPoseY=3.45f;
}
