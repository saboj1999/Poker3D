#pragma once
#include <glm/glm.hpp>
#include <array>
#include <cmath>
namespace Poker3D::GroundCashier {
inline constexpr char model[]="assets/models/cashier-cage-v006/cashier-counter-caldera.glb";
inline constexpr glm::vec3 origin{17.f,0.f,2.625f};
inline constexpr float yaw=-1.57079632679f;
inline constexpr float frontX=15.76f;
inline constexpr std::array<float,2> tellerZ{1.577f,3.673f};
struct Box{glm::vec3 center,half;};
constexpr Box box(glm::vec3 a,glm::vec3 b){return {(a+b)*.5f,(b-a)*.5f};}
// Disjoint service walls: preserve the authored staff opening and continuous aisle.
inline constexpr std::array<Box,9> bodies{{
 box({15.76f,0.f,-.095f},{16.48f,1.060f,5.345f}), // Front cabinet/worktop.
 box({15.93f,1.060f,-.095f},{16.18f,2.43f,5.345f}), // Grille frame; windows too low for avatars.
 box({16.46f,0.f,-.094f},{18.24f,2.43f,.059f}),
 box({16.46f,0.f,5.191f},{18.24f,2.43f,5.344f}),
 box({18.10f,0.f,1.44f},{18.24f,2.43f,5.345f}), // Rear wall right of jamb.
 box({17.65f,0.f,1.505f},{18.23f,1.06f,5.265f}), // Rear worktop/stock, not in the public entrance.
 box({18.10f,0.f,1.345f},{18.24f,2.43f,1.475f}), // Rear opening jambs.
 box({18.10f,0.f,-.085f},{18.24f,2.43f,.045f}),
 box({15.76f,2.435f,-.095f},{18.24f,2.51f,5.345f})
}};
inline bool blocks(glm::vec3 p,float radius,float top,float bottom) {
    for(const auto& b:bodies) {
        const auto d=glm::abs(p-b.center);
        if(d.x<b.half.x+radius && d.z<b.half.z+radius &&
           top>b.center.y-b.half.y && bottom<b.center.y+b.half.y) return true;
    }
    return false;
}
inline bool blocksWalk(glm::vec3 eye,float radius){
    return blocks(eye,radius,eye.y+.08f,eye.y-1.444f);
}
inline bool blocksCamera(glm::vec3 p,float radius){
    return blocks(p,radius,p.y+radius,p.y-radius);
}
inline bool guestZone(glm::vec3 eye,unsigned teller,float extra=0.f) {
    return teller<tellerZ.size() && eye.x<frontX-.10f && eye.x>frontX-1.4f-extra &&
        std::abs(eye.z-tellerZ[teller])<.61f && std::abs(eye.y-1.464f)<.6f;
}
}
