#pragma once
#include <glm/glm.hpp>
#include <array>
#include <algorithm>
#include <cmath>
#include <span>
namespace Poker3D::PlayView {
struct Box {glm::vec3 lo,hi;};
inline std::array<glm::vec3,8> corners(Box b){
    std::array<glm::vec3,8> p{};
    for(unsigned i=0;i<8;++i)p[i]={i&1?b.hi.x:b.lo.x,i&2?b.hi.y:b.lo.y,i&4?b.hi.z:b.lo.z};
    return p;
}
inline float aspect(int w,int h){return w>0&&h>0?std::max(.25f,float(w)/h):16.f/9.f;}
struct Basis {glm::vec3 eye,forward,right,up;};
inline Basis look(glm::vec3 eye,glm::vec3 target){
    const auto f=glm::normalize(target-eye),r=glm::normalize(glm::cross(f,glm::vec3(0,1,0)));
    return {eye,f,r,glm::normalize(glm::cross(r,f))};
}
template<class Camera> Basis basis(const Camera& c){return {c.position,c.forward,c.right,c.up};}
inline float needTangent(Basis b,std::span<const glm::vec3> points,float ratio,float halfX=.82f,float halfY=.72f){
    if(!std::isfinite(ratio)||ratio<=0)ratio=16.f/9.f;
    float need=0;
    for(auto p:points){
        auto d=p-b.eye;float depth=glm::dot(d,b.forward);
        if(!std::isfinite(depth)||depth<=.1f)return std::tan(glm::radians(110.f)*.5f);
        need=std::max({need,std::abs(glm::dot(d,b.right))/(depth*ratio*halfX),
            std::abs(glm::dot(d,b.up))/(depth*halfY)});
    }
    return need;
}
inline float fov(Basis b,std::span<const glm::vec3> points,float ratio,float min=32.f,float halfX=.82f,float halfY=.72f){
    return std::clamp(glm::degrees(2.f*std::atan(needTangent(b,points,ratio,halfX,halfY))),min,110.f);
}
// Oblique tabletop framing from the player's side, not from a fixed map axis.
struct ObliqueFrame { Basis basis;float fov; };
inline ObliqueFrame oblique(glm::vec3 aim,glm::vec3 guest,std::span<const glm::vec3> pts,
    float ratio,float minDistance,float halfX,float upperY,float lowerY,
    float maxLens=72.f,float pitchDegrees=47.f) {
    if(!std::isfinite(ratio)||ratio<=0.f)ratio=16.f/9.f;
    auto side=guest-aim;side.y=0.f;
    side=glm::length(side)>.001f?glm::normalize(side):glm::vec3(0,0,1);
    const float pitch=glm::radians(pitchDegrees);
    const auto offset=side*std::cos(pitch)+glm::vec3(0,std::sin(pitch),0);
    auto sample=[&](float distance){
        auto b=look(aim+offset*distance,aim);float t=0.f;
        for(auto p:pts){auto d=p-b.eye;float z=glm::dot(d,b.forward);
            if(z<=.1f){t=1e6f;break;}
            float y=glm::dot(d,b.up);
            t=std::max({t,std::abs(glm::dot(d,b.right))/(z*ratio*halfX),
                       std::abs(y)/(z*(y>=0?upperY:lowerY))});
        }
        return ObliqueFrame{b,glm::degrees(2.f*std::atan(t))};
    };
    // Widen only when necessary for very narrow displays; no camera axis flips.
    float lo=minDistance,hi=minDistance;
    while(sample(hi).fov>maxLens && hi<64.f)hi*=1.3f;
    for(int n=0;n<24;++n){float mid=(lo+hi)*.5f;if(sample(mid).fov>maxLens)lo=mid;else hi=mid;}
    auto frame=sample(hi);frame.fov=std::clamp(frame.fov,12.f,110.f);return frame;
}
inline glm::vec2 project(Basis b,glm::vec3 p,float lens,float ratio){
    auto d=p-b.eye;const float z=glm::dot(d,b.forward),t=std::tan(glm::radians(lens)*.5f);
    return {glm::dot(d,b.right)/(z*t*ratio),glm::dot(d,b.up)/(z*t)};
}
inline glm::vec3 ray(Basis b,glm::vec2 ndc,float lens,float ratio){
    const float t=std::tan(glm::radians(lens)*.5f);
    return b.forward+b.right*(ndc.x*t*ratio)+b.up*(ndc.y*t);
}
// Actual authored card/wager anchors occupy these conservative felt envelopes,
// including split rows/fanned hits and return chip stacks. This deliberately
// excludes the table feet, aisle and outer decorative rail.
inline Box cardBounds(glm::vec3 origin,bool blackjack){
    return blackjack?Box{origin+glm::vec3(-1.06f,.795f,-.44f),origin+glm::vec3(1.06f,.88f,.69f)}:
        Box{origin+glm::vec3(-1.10f,.795f,-.39f),origin+glm::vec3(1.10f,.88f,.69f)};
}
inline Box chessBounds(glm::vec3 origin){
    // 8 x .05m authored squares, with a small perimeter and piece height.
    return {origin+glm::vec3(-.22f,.7844f,-.22f),origin+glm::vec3(.22f,.94f,.22f)};
}
inline glm::vec3 pokerAim(glm::vec3 origin,glm::vec3 seat,glm::vec3 own,glm::vec3 board){
    // Initial camera centers on the personal cards-to-board corridor;
    // subsequent mouse look, manual view toggle and H/K remain unrestricted.
    (void)origin;(void)seat;return glm::mix(own,board,.68f);
}
}
