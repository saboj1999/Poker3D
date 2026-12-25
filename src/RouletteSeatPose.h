#pragma once
#include <glm/vec3.hpp>
#include "PokerWire.h"

namespace Poker3D::RouletteSeatPose {
// v006 leather cushion top under the hips is .859 m in the mesh; at
// the placed .84 vertical scale that is .72156 m. The baked Sit hips
// bottom is .477-.483 m above the visual root. Keep the seat, walk,
// and protocol anchors unchanged and raise only the rendered rig.
inline constexpr float stoolVerticalScale=.84f;
inline constexpr float visualLift=.245f;
inline constexpr float facing=3.14159265f;

inline constexpr glm::vec3 visualRoot(glm::vec3 seat) {
    return seat+glm::vec3(0.f,visualLift,0.f);
}

inline void useVisualSeat(Net::Pose& p,glm::vec3 seat) {
    const auto root=visualRoot(seat);
    p.x=root.x;
    p.y=root.y;
    p.z=root.z;
    p.yaw=facing;
    p.motion=Net::seatedPoseMotion;
}
}
