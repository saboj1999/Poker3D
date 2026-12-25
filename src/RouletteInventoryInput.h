#pragma once

namespace Poker3D::RouletteInventoryInput {
// Raw table keys still update their edge history every frame. Never replay
// an edge which occurred opening, using, or dismissing the inventory.
constexpr bool ownsTableInput(bool wasOpen,bool isOpen,bool consumesGameplay) noexcept {
    return !wasOpen && !isOpen && !consumesGameplay;
}
}
