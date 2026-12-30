#pragma once
#include "BubbleMultiFocus.h"
namespace Poker3D::BubbleMultiSeatPose {
using BubbleMultiFocus::Seat;
using BubbleMultiPlacement::Id;
namespace P=BubbleMultiPlacement;
// Measured actual approved kit: center rays through all five oxblood
// leather cushions intersect y=.565..675 m. Existing Sit rig hips bottom
// .477-.483m above visual root; +.195m seats the hips at .672..678m.
// The authenticated upright approach remains the safe egress/walk anchor.
inline constexpr float cushionTop=.675f,sitRigHipBottom=.480f,visualLift=cushionTop-sitRigHipBottom;
struct Pose {glm::vec3 root;float yaw;};
inline std::optional<Pose> visual(Seat seat){
    if(!BubbleMultiFocus::valid(seat))return {};
    const auto center=seat.machine==Id::Crown?
        P::crownOrigin+P::crownDirection[seat.station]*1.72f:
        P::personalOrigin+glm::vec3(0,0,-.95f);
    const auto face=P::facing(seat.machine,seat.station);
    return Pose{center+glm::vec3(0,visualLift,0),std::atan2(face.x,face.z)};
}
}
