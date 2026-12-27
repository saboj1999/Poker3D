#pragma once
#include "CarryPose.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace Poker3D::FirstPersonItemView {
// Original rig-space locations, in meters and +Z forward.
inline constexpr glm::vec4 elbow{CarryPose::elbow,1.f};
inline constexpr glm::vec4 grip{CarryPose::grip,1.f};

struct Pose {
    glm::mat4 forearm;
    glm::mat4 hand;
    glm::vec3 item;
};

inline Pose compose(const glm::mat4& avatarWorld,const glm::mat4& worldForearm,
                    const glm::mat4& worldHand,glm::vec3 eye,glm::vec3 forward,
                    glm::vec3 right,glm::vec3 up) {
    const auto avatarLocal=glm::inverse(avatarWorld);
    const auto elbowLocal=glm::vec3(avatarLocal*worldForearm*elbow);
    const auto mount=eye+right*.31f-up*.27f+forward*.44f;
    // Camera right/up/-forward is right-handed. Flip X and Z together to
    // keep mesh winding while mapping the avatar's +Z to camera forward.
    const glm::mat4 cameraFrame(glm::vec4(-right,0),glm::vec4(up,0),
                                glm::vec4(forward,0),glm::vec4(mount,1));
    const auto viewFromWorld=cameraFrame*glm::translate(glm::mat4(1.f),-elbowLocal)*avatarLocal;
    const auto hand=viewFromWorld*worldHand;
    return {viewFromWorld*worldForearm,hand,glm::vec3(hand*grip)};
}
} // namespace Poker3D::FirstPersonItemView
