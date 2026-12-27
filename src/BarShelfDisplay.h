#pragma once
#include "CasinoBarLayout.h"
#include <array>

namespace Poker3D::CasinoBars {
// Display-only bottom pivots. The exact v010 functional backbar center bay
// has an open shelf at y=1.3835, x=[-.792,.792], z=[-.198,.186] (model-local).
// All exports are sealed assemblies with +Z front and real metre scale.
inline constexpr float displayShelfY=1.3835f;
inline constexpr float displayClearance=.0006f;
struct ShelfBottle { const char* model; glm::vec3 shelfLocal; };
inline constexpr std::array<ShelfBottle,4> shelfBottles{{
    {"assets/models/bottles/red-heavy-caldera-frosted.glb",{-.292f,displayShelfY+displayClearance,.074f}},
    {"assets/models/bottles/coarse-light-caldera-frosted.glb",{-.100f,displayShelfY+displayClearance,.074f}},
    {"assets/models/bottles/wh-beer-amber-caldera-frosted.glb",{.100f,displayShelfY+displayClearance,.074f}},
    {"assets/models/bottles/gilded-ember-caldera-frosted.glb",{.292f,displayShelfY+displayClearance,.074f}},
}};
inline constexpr glm::vec3 shelfBottleOrigin(const ShelfBottle& bottle,glm::vec3 shellOrigin) {
    return shellOrigin+centerpieceBackbarOrigin+bottle.shelfLocal;
}
}
