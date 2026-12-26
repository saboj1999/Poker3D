#pragma once

namespace Poker3D::RouletteInventoryInput {
// Raw table keys still update their edge history every frame. Never replay
// an edge which occurred opening, using, or dismissing the inventory.
constexpr bool ownsTableInput(bool wasOpen,bool isOpen,bool consumesGameplay) noexcept {
    return !wasOpen && !isOpen && !consumesGameplay;
}
constexpr bool acceptsSeatActions(bool focusedAndUnblocked,bool ownsInput,bool playing,
                                  float cameraBlend,bool changingMode) noexcept {
    return focusedAndUnblocked && ownsInput && !playing && cameraBlend<=.001f && !changingMode;
}
constexpr bool acceptsWagers(bool focusedAndUnblocked,bool ownsInput,bool feltReady,
                             bool changingMode) noexcept {
    return focusedAndUnblocked && ownsInput && feltReady && !changingMode;
}
}
