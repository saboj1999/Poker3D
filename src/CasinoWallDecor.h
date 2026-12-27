#pragma once
#include <array>
#include <glm/vec3.hpp>

namespace Poker3D::CasinoWallDecor {
// V031 lower-shell-local anchors. Each rear face is 2 mm inward from an
// exact ivory wall surface; keep render-only (no colliders or triggers).
// Ground-floor labels only for active facilities; no example directions.
struct Mount { const char* model; glm::vec3 shellPosition; float yaw; };
inline constexpr std::array<Mount,24> mounts{{
    {"assets/models/wayfinding/WH-wayfinding-room-grand-hall-v002-caldera.glb", {5.00000f, 1.88000f, 9.72200f}, 0.00000000f},
    {"assets/models/wayfinding/WH-wayfinding-room-exit-v002-caldera.glb", {-4.20000f, 1.88000f, 16.87800f}, 3.14159265f},
    {"assets/models/wayfinding/WH-wayfinding-room-poker-v002-caldera.glb", {-36.50000f, 1.88000f, -30.67800f}, 0.00000000f},
    {"assets/models/wayfinding/WH-wayfinding-room-roulette-v002-caldera.glb", {36.60000f, 1.88000f, -30.67800f}, 0.00000000f},
    {"assets/models/wayfinding/WH-wayfinding-room-baccarat-v002-caldera.glb", {-40.00000f, 1.88000f, 8.97800f}, 3.14159265f},
    {"assets/models/wayfinding/WH-wayfinding-room-chess-v002-caldera.glb", {-36.50000f, 1.88000f, 8.97800f}, 3.14159265f},
    {"assets/models/wayfinding/WH-wayfinding-room-blackjack-v002-caldera.glb", {8.40000f, 1.88000f, -26.27800f}, 0.00000000f},
    {"assets/models/wayfinding/WH-wayfinding-room-main-bar-v002-caldera.glb", {-8.70000f, 1.88000f, -26.27800f}, 0.00000000f},
    {"assets/models/wall-art/WH-wall-art-grand-hall-v001-caldera.glb", {8.00000f, 1.39700f, 9.47800f}, 3.14159265f},
    {"assets/models/wall-art/WH-wall-art-night-service-v001-caldera.glb", {-7.00000f, 1.42400f, 9.47800f}, 3.14159265f},
    {"assets/models/wall-art/WH-wall-art-blue-hour-v001-caldera.glb", {7.00000f, 1.26450f, 16.87800f}, 3.14159265f},
    {"assets/models/wall-art/WH-wall-art-house-archive-v001-caldera.glb", {6.50000f, 1.40700f, 9.47800f}, 3.14159265f},
    {"assets/models/wall-art/WH-wall-art-high-desert-v001-caldera.glb", {-32.80000f, 1.25700f, 8.97800f}, 3.14159265f},
    {"assets/models/wall-art/WH-wall-art-nocturne-garnet-v001-caldera.glb", {37.50000f, 1.33100f, 8.97800f}, 3.14159265f},
    {"assets/models/advertisements/WH-advertisement-ad-northern-uncomfortability-v005-caldera.glb", {6.87800f, 1.26900f, -30.90000f}, -1.57079633f},
    {"assets/models/advertisements/WH-advertisement-ad-guest-citrus-tide-v005-caldera.glb", {6.87800f, 1.29700f, -28.70000f}, -1.57079633f},
    {"assets/models/advertisements/WH-advertisement-ad-white-rabbit-v005-caldera.glb", {-6.87800f, 1.26900f, -30.20000f}, 1.57079633f},
    {"assets/models/advertisements/WH-advertisement-ad-riva-chiara-pinot-grigio-v005-caldera.glb", {-6.87800f, 1.25500f, -35.00000f}, 1.57079633f},
    {"assets/models/advertisements/WH-advertisement-ad-racardi-v005-caldera.glb", {40.00000f, 1.26900f, 8.97800f}, 3.14159265f},
    {"assets/models/advertisements/WH-advertisement-ad-jose-mendez-v005-caldera.glb", {43.00000f, 1.26900f, 8.97800f}, 3.14159265f},
    {"assets/models/advertisements/WH-advertisement-ad-guest-cloudbank-v005-caldera.glb", {-43.00000f, 1.29700f, 8.97800f}, 3.14159265f},
    {"assets/models/advertisements/WH-advertisement-ad-hoodford-reserve-v005-caldera.glb", {-40.00000f, 1.26900f, -30.67800f}, 0.00000000f},
    {"assets/models/advertisements/WH-advertisement-ad-vallenera-montepulciano-v005-caldera.glb", {33.50000f, 1.25500f, -30.67800f}, 0.00000000f},
    {"assets/models/advertisements/WH-advertisement-ad-monkey-drank-v005-caldera.glb", {40.00000f, 1.26900f, -30.67800f}, 0.00000000f},
}};
} // namespace Poker3D::CasinoWallDecor
