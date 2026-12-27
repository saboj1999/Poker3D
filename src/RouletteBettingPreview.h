#pragma once
#include "RoulettePlacement.h"
#include "RouletteRound.h"
#include <array>
#include <cmath>
#include <string_view>
#include <utility>
#include <glm/glm.hpp>

namespace Poker3D::RoulettePreview {
struct Zone {
    std::string_view label;
    glm::vec2 center;
    std::array<glm::vec2,5> polygon;
    unsigned count;
};
#include "RouletteV022Zones.inl"

inline int hit(glm::vec2 point) {
    for(unsigned i=0;i<zones.size();++i) {
        const auto& z=zones[i];
        bool inside=false;
        for(unsigned a=0,b=z.count-1;a<z.count;b=a++) {
            const auto p=z.polygon[a], q=z.polygon[b];
            if((p.y>point.y)!=(q.y>point.y) &&
               point.x<(q.x-p.x)*(point.y-p.y)/(q.y-p.y)+p.x) inside=!inside;
        }
        if(inside) return static_cast<int>(i);
    }
    return -1;
}
inline constexpr float feltHeight=1.084f;
// GLFW reports logical top-left coordinates; normalize in that same coordinate space.
// Aspect is always the swapchain framebuffer aspect, as used by Caldera's draw.
inline int pick(glm::vec2 point,glm::ivec2 logical,glm::ivec2 framebuffer,
                glm::vec3 eye,glm::vec3 forward,glm::vec3 right,glm::vec3 up,float drawnVerticalFov,unsigned table=0) {
    if(logical.x<=0 || logical.y<=0 || framebuffer.x<=0 || framebuffer.y<=0 ||
       !std::isfinite(point.x) || !std::isfinite(point.y) ||
       point.x<0 || point.y<0 || point.x>=logical.x || point.y>=logical.y ||
       drawnVerticalFov<1.f || drawnVerticalFov>179.f) return -1;
    const float x=2.f*point.x/logical.x-1.f, y=1.f-2.f*point.y/logical.y;
    const float tangent=std::tan(glm::radians(drawnVerticalFov)*.5f);
    const float aspect=static_cast<float>(framebuffer.x)/framebuffer.y;
    const auto dir=forward+right*(x*tangent*aspect)+up*(y*tangent);
    if(dir.y>=-.01f) return -1;
    const float t=(RoulettePlacement::originAt(table).y+feltHeight-eye.y)/dir.y;
    if(t<=0.f) return -1;
    const auto p=RoulettePlacement::worldToLocal(eye+t*dir,table);
    return hit({p.x,p.z});
}
struct Bets {
    static constexpr auto denominations=RouletteRound::chipAmounts;
    RouletteRound::ChipStack zoneChipStack(unsigned zone) const {return RouletteRound::shownStack(history,size,zone);}
    std::array<unsigned,zones.size()> totals{},counts{};
    std::array<std::pair<unsigned,unsigned>,128> history{};
    unsigned size=0,total=0,pick=0;
    bool place(int index,unsigned available) {
        if(index<0 || static_cast<unsigned>(index)>=zones.size() || size>=history.size() ||
            pick>=denominations.size() || total>available || denominations[pick]>available-total) return false;
        const auto i=static_cast<unsigned>(index), n=denominations[pick];
        totals[i]+=n;++counts[i];total+=n;history[size++]={i,n};return true;
    }
    bool undo() {
        if(!size) return false;
        const auto [i,n]=history[--size];
        totals[i]-=n;--counts[i];total-=n;return true;
    }
    void cycle(int change) {
        auto n=static_cast<int>(denominations.size());
        pick=static_cast<unsigned>((static_cast<int>(pick%denominations.size())+n+change%n)%n);
    }
};
}
