#pragma once

#include <glm/glm.hpp>
#include "ChipLooks.h"

namespace Poker3D {
// Translation only: use the original table-local seat/template coordinates
// for every view. The world origin is the second table's deck/floor anchor,
// not the center of the felt or a seat. Rotation belongs in a later pass.
struct TableVisualAnchor {
    glm::vec3 origin{};
    bool regularV007=false; // presentation-only: leave the legacy room props unchanged
    unsigned cardTable=0; // stable poker station index, not a gameplay rule
    ChipLooks::TableZone chipZone=ChipLooks::TableZone::House; // explicit authored playable station only
    constexpr glm::vec3 world(glm::vec3 local) const { return local+origin; }
    constexpr glm::vec3 local(glm::vec3 worldPoint) const { return worldPoint-origin; }
};
}
