#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>

namespace Poker3D::CardPeek {
inline constexpr float fov=46.f;
inline float aspect(int width,int height) {
    return width>0 && height>0 ? static_cast<float>(width)/static_cast<float>(height) : 4.f/3.f;
}
inline glm::vec3 handOffset(const glm::vec3& aim,const glm::vec3& stool,float aspectRatio) {
    const glm::vec2 delta(stool.x-aim.x,stool.z-aim.z);
    const float length=glm::length(delta);
    const auto toward=length>.001f ? delta/length : glm::vec2(0,1);
    // Hand card edges face the stool; approach on that side, high above the rail.
    const float height=std::max(.225f,.106f/(std::max(.25f,aspectRatio)*.42447f));
    return {toward.x*height*.78f,height*1.25f,toward.y*height*.78f};
}
inline glm::vec3 boardOffset(float aspectRatio,glm::vec3 aim={},glm::vec3 seat={0,0,1}) {
    // Keep all five community cards in frame, including on a tall window.
    const float height=std::max(.430f,.225f/(std::max(.25f,aspectRatio)*.42447f));
    auto side=seat-aim;side.y=0;side=glm::length(side)>.001f?glm::normalize(side):glm::vec3(0,0,1);
    return side*(height*.78f)+glm::vec3(0,height*1.25f,0);
}
}
