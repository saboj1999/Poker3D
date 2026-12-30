#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
namespace Poker3D::CasinoArcade {
// Independent upright next to the existing Grand Hall pinball row. +Z approach.
inline constexpr glm::vec3 origin{-2.35f,0.f,-3.f};
inline constexpr glm::vec3 low{-.40f,0.f,-.37f},high{.40f,1.935f,.49f};
inline constexpr glm::vec3 stand=origin+glm::vec3(0,0,1.25f);
inline constexpr glm::vec3 screen=origin+glm::vec3(0,1.42f,.44f);
inline constexpr glm::vec3 view=origin+glm::vec3(0,1.43f,1.23f);
inline constexpr float radius=.20f;
inline bool blocksWalk(bool enabled,glm::vec3 feet){
    if(!enabled||feet.y-origin.y>1.50f||feet.y-origin.y<-.08f)return false;
    const auto p=feet-origin;return p.x>low.x-radius&&p.x<high.x+radius&&p.z>low.z-radius&&p.z<high.z+radius;
}
// Host-side exact slab intersection with the same expanded walk bounds.
inline bool blocksSweep(bool enabled,glm::vec3 from,glm::vec3 to){
    if(!enabled)return false;
    const glm::vec3 lo=origin+glm::vec3(low.x-radius,-.08f,low.z-radius),
                    hi=origin+glm::vec3(high.x+radius,1.50f,high.z+radius);
    float a=0.f,b=1.f;const auto d=to-from;
    for(int axis=0;axis<3;++axis){
        if(!std::isfinite(from[axis])||!std::isfinite(to[axis]))return true;
        if(std::abs(d[axis])<1e-7f){if(from[axis]<=lo[axis]||from[axis]>=hi[axis])return false;continue;}
        float u=(lo[axis]-from[axis])/d[axis],v=(hi[axis]-from[axis])/d[axis];
        if(u>v)std::swap(u,v);a=std::max(a,u);b=std::min(b,v);if(a>=b)return false;
    }
    return a<b;
}
inline bool blocksCamera(bool enabled,glm::vec3 eye,float r){
    if(!enabled)return false;const auto p=eye-origin;
    return p.x>low.x-r&&p.x<high.x+r&&p.y>low.y-r&&p.y<high.y+r&&p.z>low.z-r&&p.z<high.z+r;
}
inline bool approach(bool enabled,glm::vec3 feet,glm::vec3 look){
    if(!enabled||!std::isfinite(feet.x)||!std::isfinite(feet.y)||!std::isfinite(feet.z)||std::abs(feet.y-origin.y)>.08f||blocksWalk(true,feet))return false;
    const auto p=feet-origin;if(std::abs(p.x)>.35f||p.z<1.05f||p.z>1.60f)return false;
    const glm::vec2 f{look.x,look.z},t{-p.x,-p.z};
    return glm::dot(f,f)>.01f&&glm::dot(glm::normalize(f),glm::normalize(t))>.65f;
}
inline float fitFov(int w,int h){
    if(w<=0||h<=0)return 52.f;
    const float a=float(w)/h;return a>=.84f?52.f:glm::degrees(2.f*std::atan(std::tan(glm::radians(52.f)*.5f)*(.84f/a)));
}
}
