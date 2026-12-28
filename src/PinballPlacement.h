#pragma once
#include <glm/glm.hpp>
#include <cmath>
namespace Poker3D::PinballPlacement {
// Current 7e3844 verified floor anchor. One solo free-play cabinet only.
// Conservative enclosing dimensions include moving plunger, no glass or
// speculative floor grid. Disabled path is identical to current release.
inline constexpr glm::vec3 origin{-6.60f,0.f,-3.00f};
inline constexpr glm::vec3 low{-.425f,0.f,-.735f},high{.425f,1.70f,.79f};
inline constexpr glm::vec3 stand=origin+glm::vec3(0,0,1.27f);
// Playfield-first focus; the status HUD intentionally replaces the backglass
// while playing so the ball, its return and the paddles stay large.
inline constexpr glm::vec3 viewEye=origin+glm::vec3(0,2.57f,.68f);
inline constexpr glm::vec3 viewTarget=origin+glm::vec3(0,1.03f,.07f);
inline constexpr float fov=49.f,bodyRadius=.20f;
inline float fitFov(int width,int height){
    if(width<=0||height<=0)return fov;
    const float aspect=float(width)/height;
    return aspect>=.84f?fov:glm::degrees(2.f*std::atan(std::tan(glm::radians(fov)*.5f)*(.84f/aspect)));
}
inline bool blocksWalk(bool enabled,glm::vec3 p){
    if(!enabled||p.y>1.50f)return false;
    const auto l=p-origin;
    return l.x>low.x-bodyRadius&&l.x<high.x+bodyRadius&&l.z>low.z-bodyRadius&&l.z<high.z+bodyRadius;
}
inline bool blocksCamera(bool enabled,glm::vec3 p,float radius){
    if(!enabled)return false;
    const auto l=p-origin;
    return l.x>low.x-radius&&l.x<high.x+radius&&l.y>low.y-radius&&l.y<high.y+radius&&l.z>low.z-radius&&l.z<high.z+radius;
}
inline bool approach(bool enabled,glm::vec3 feet,glm::vec3 forward){
    if(!enabled||!std::isfinite(feet.x)||!std::isfinite(feet.y)||!std::isfinite(feet.z)||
       std::abs(feet.y)>.08f||blocksWalk(true,feet))return false;
    const auto local=feet-origin;
    if(std::abs(local.x)>.27f||local.z<1.06f||local.z>1.55f)return false;
    const glm::vec2 dir(-local.x,-local.z);
    const glm::vec2 look(forward.x,forward.z);
    return glm::dot(look,look)>.04f&&glm::dot(glm::normalize(look),glm::normalize(dir))>.65f;
}
}
