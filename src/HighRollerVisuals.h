#pragma once
#include <array>
#include <glm/glm.hpp>
#include <cmath>

namespace Poker3D::HighRollerVisuals {
struct Mount { const char* model; glm::vec3 barLocal; };
inline constexpr char stool[]="assets/models/high-roller-stool/high-roller-swivel-stool-v010-static-caldera.glb";
inline constexpr char priorStool[]="assets/models/high-roller-stool/high-roller-swivel-stool-v006-caldera.glb";
inline constexpr std::array<Mount,8> mounts{{
    {"assets/models/bar-branding/high-roller-taps-caldera.glb",{0,0,0}},
    {"assets/models/bar-workstation/wh-bar-garnish-caddy-caldera.glb",{-1.235f,1.1031f,-.50f}},
    {"assets/models/bar-workstation/wh-bar-cocktail-shaker-caldera.glb",{-.99f,1.1031f,-.46f}},
    {"assets/models/bar-workstation/wh-bar-double-jigger-caldera.glb",{-.85f,1.1031f,-.55f}},
    {"assets/models/bar-workstation/wh-bar-folded-bar-towel-caldera.glb",{1.28f,1.1031f,-.505f}},
    {"assets/models/bar-workstation/wh-bar-tool-caddy-caldera.glb",{.95f,1.1031f,-.505f}},
    {"assets/models/bar-workstation/wh-bar-bar-spoon-caldera.glb",{.95f,1.1112f,-.462f}},
    {"assets/models/bar-workstation/wh-bar-hawthorne-strainer-caldera.glb",{.95f,1.1112f,-.522f}}
}};
inline glm::vec3 toShell(glm::vec3 barShell,float yaw,glm::vec3 local) {
    const auto c=std::cos(yaw),s=std::sin(yaw);
    return barShell+glm::vec3(c*local.x+s*local.z,local.y,-s*local.x+c*local.z);
}
}
