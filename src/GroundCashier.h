#pragma once
#include "ServiceQueues.h"
#include <glm/glm.hpp>
#include <array>
#include <cmath>
namespace Poker3D::GroundCashier {
inline constexpr char model[]="assets/models/cashier-cage-v006/cashier-counter-caldera.glb";
inline constexpr auto origin=ServiceQueues::main.origin;
inline constexpr float yaw=ServiceQueues::main.yaw;
inline constexpr float frontDepth=ServiceQueues::mainFront;
inline constexpr auto tellerOffsets=ServiceQueues::cashTellers;
inline constexpr unsigned tellerCount=unsigned(tellerOffsets.size());
inline constexpr float tellerAimHalf=.46f,tellerGuestHalf=.52f; // slight gap inside the measured 1.048 m spacing
static_assert(tellerCount==5);
constexpr glm::vec3 tellerOrigin(unsigned i) {return ServiceQueues::main.at(0,0,tellerOffsets[i]);}
struct Box{glm::vec3 center,half;};
constexpr Box box(glm::vec3 a,glm::vec3 b){return {(a+b)*.5f,(b-a)*.5f};}
// Original v006 physical parts, converted from their old world AABBs to the
// original model local X/Y/Z (X across windows, +Z toward guests). Rigid
// collider orientation must be verified in the matching native SDK; the
// player controller and host use the analytic security footprint separately.
constexpr Box originalBox(glm::vec3 a,glm::vec3 b) {
    const auto old=box(a,b);
    return {{old.center.z-2.625f,old.center.y,17.f-old.center.x},
            {old.half.z,old.half.y,old.half.x}};
}
inline constexpr std::array<Box,12> bodies{{
 originalBox({15.76f,0.f,-.095f},{16.48f,1.060f,5.345f}),
 originalBox({15.93f,1.060f,-.095f},{16.18f,2.43f,5.345f}),
 originalBox({16.46f,0.f,-.094f},{18.24f,2.43f,.059f}),
 originalBox({16.46f,0.f,5.191f},{18.24f,2.43f,5.344f}),
 originalBox({18.10f,0.f,1.44f},{18.24f,2.43f,5.345f}),
 originalBox({17.65f,0.f,1.505f},{18.23f,1.06f,5.265f}),
 originalBox({18.10f,0.f,1.345f},{18.24f,2.43f,1.475f}),
 originalBox({18.10f,0.f,-.085f},{18.24f,2.43f,.045f}),
 originalBox({15.76f,2.435f,-.095f},{18.24f,2.51f,5.345f}),
 // One visible locked leaf, one fixed return and their fitted roof.
 box({-2.855f,0,-2.24f},{-2.665f,2.48f,-1.24f}),
 box({2.654f,0,-2.24f},{2.786f,2.48f,-1.24f}),
 box({-2.72f,2.44f,-2.24f},{2.72f,2.51f,-1.24f})
}};
constexpr glm::vec3 worldCenter(const Box& b) {return ServiceQueues::main.at(b.center.z,b.center.y,b.center.x);}
inline bool blocks(glm::vec3 p,float radius,float top,float bottom) {
    if(top<0.f||bottom>2.51f)return false;
    for(unsigned i=0;i<3;++i)if(ServiceQueues::blocksSecure(ServiceQueues::secured[i],p,p,radius))return true;
    return false;
}
inline bool blocksWalk(glm::vec3 eye,float radius){return blocks(eye,radius,eye.y+.08f,eye.y-1.444f);}
inline bool blocksCamera(glm::vec3 p,float radius){return blocks(p,radius,p.y+radius,p.y-radius);}
inline bool guestZone(glm::vec3 eye,unsigned teller,float extra=0.f) {
    return teller<tellerCount&&!ServiceQueues::blocksAtFloor(eye,ServiceQueues::main.origin.y)&&
        ServiceQueues::guestZone(ServiceQueues::main,ServiceQueues::queues[0],eye,
            frontDepth,tellerOffsets[teller],tellerGuestHalf,extra);
}
}
