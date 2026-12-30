#pragma once
#include <glm/glm.hpp>
#include <array>
#include <cmath>
#include <optional>
namespace Poker3D::PinballPlacement {
// Solo free-play shares cabinet 0. Online cabinet ids and +Z orientation are stable.
// Conservative enclosing dimensions include moving plunger, no glass or
// speculative floor grid. Disabled path is identical to current release.
inline constexpr glm::vec3 origin{35.f,0.f,-5.20f};
inline constexpr glm::vec3 low{-.425f,0.f,-.735f},high{.425f,1.70f,.79f};
inline constexpr std::array<glm::vec3,4> onlineOrigins{{
    // Two wall-side pairs preserve public approaches without clustering four identical machines.
    origin, {37.10f,0.f,-5.20f}, {-33.40f,0.f,-21.35f}, {-31.30f,0.f,-21.35f}
}};
inline constexpr glm::vec3 standAt(glm::vec3 o){return o+glm::vec3(0,0,1.27f);}
inline constexpr auto stand=standAt(origin);
// Playfield-first focus; the status HUD intentionally replaces the backglass
// while playing so the ball, its return and the paddles stay large.
inline constexpr glm::vec3 viewEyeAt(glm::vec3 o){return o+glm::vec3(0,2.57f,.68f);}
inline constexpr glm::vec3 viewTargetAt(glm::vec3 o){return o+glm::vec3(0,1.03f,.07f);}
inline constexpr auto viewEye=viewEyeAt(origin),viewTarget=viewTargetAt(origin);
inline constexpr float fov=49.f,bodyRadius=.20f;
inline float fitFov(int width,int height){
    if(width<=0||height<=0)return fov;
    const float aspect=float(width)/height;
    return aspect>=.84f?fov:glm::degrees(2.f*std::atan(std::tan(glm::radians(fov)*.5f)*(.84f/aspect)));
}
inline bool blocksWalk(bool enabled,glm::vec3 p,glm::vec3 o=origin){
    if(!enabled||p.y-o.y>1.50f || p.y-o.y<-.08f)return false;
    const auto l=p-o;
    return l.x>low.x-bodyRadius&&l.x<high.x+bodyRadius&&l.z>low.z-bodyRadius&&l.z<high.z+bodyRadius;
}
inline bool blocksCamera(bool enabled,glm::vec3 p,float radius,glm::vec3 o=origin){
    if(!enabled)return false;
    const auto l=p-o;
    return l.x>low.x-radius&&l.x<high.x+radius&&l.y>low.y-radius&&l.y<high.y+radius&&l.z>low.z-radius&&l.z<high.z+radius;
}
inline bool approach(bool enabled,glm::vec3 feet,glm::vec3 forward,glm::vec3 o=origin){
    if(!enabled||!std::isfinite(feet.x)||!std::isfinite(feet.y)||!std::isfinite(feet.z)||
       std::abs(feet.y-o.y)>.08f||blocksWalk(true,feet,o))return false;
    const auto local=feet-o;
    if(std::abs(local.x)>.27f||local.z<1.06f||local.z>1.55f)return false;
    const glm::vec2 dir(-local.x,-local.z);
    const glm::vec2 look(forward.x,forward.z);
    return glm::dot(look,look)>.04f&&glm::dot(glm::normalize(look),glm::normalize(dir))>.65f;
}
inline bool blocksOnlineWalk(bool enabled,glm::vec3 p){
    for(const auto o:onlineOrigins)if(blocksWalk(enabled,p,o))return true;
    return false;
}
inline bool blocksOnlineCamera(bool enabled,glm::vec3 p,float radius){
    for(const auto o:onlineOrigins)if(blocksCamera(enabled,p,radius,o))return true;
    return false;
}
inline std::optional<unsigned> onlineApproach(bool enabled,glm::vec3 feet,glm::vec3 forward){
    for(unsigned i=0;i<onlineOrigins.size();++i)if(approach(enabled,feet,forward,onlineOrigins[i]))return i;
    return {};
}
}
