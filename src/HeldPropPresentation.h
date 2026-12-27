#pragma once
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace Poker3D::HeldPropPresentation {
// The shell's authored forward axis is +Z. The animated carry palm owns
// translation, while the avatar's rendered facing owns the upright prop frame.
inline glm::mat4 uprightPalm(const glm::mat4& palm,float facing) {
    return glm::rotate(glm::translate(glm::mat4(1.f),glm::vec3(palm[3])),facing,glm::vec3(0.f,1.f,0.f));
}
inline glm::mat4 modelAtPalm(const glm::mat4& palm,glm::vec3 grip) {
    return glm::translate(palm,-grip);
}
// Authored visual attachment point from the House Seven exchange rig.
inline constexpr glm::vec3 houseFrontFx{0.f,.1164f,.1011f};
inline glm::vec3 frontPoint(const glm::mat4& model) {
    return glm::vec3(model*glm::vec4(houseFrontFx,1.f));
}
inline glm::vec3 sameVisualOr(glm::vec3 at,glm::vec3 fallback) {
    const auto delta=at-fallback;
    return std::isfinite(delta.x) && std::isfinite(delta.y) && std::isfinite(delta.z) &&
           glm::dot(delta,delta)<2.25f ? at : fallback;
}
}
