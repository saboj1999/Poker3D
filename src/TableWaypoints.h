
#pragma once
#include "CasinoGameplayLayout.h"
#include <array>
#include <cmath>
#include <optional>
#include <string_view>

namespace Poker3D::TableWaypoints {
using Layout=CasinoGameplayLayout;
struct Station {const char* key; const char* label; glm::vec3 floor;};
inline constexpr std::array stations{
    Station{"way.poker.1","Poker 1",Layout::pokerOrigins[0]},
    Station{"way.poker.2","Poker 2",Layout::pokerOrigins[1]},
    Station{"way.roulette.1","Roulette 1",Layout::rouletteOrigins[0]},
    Station{"way.roulette.2","Roulette 2",Layout::rouletteOrigins[1]},
    Station{"way.baccarat.1","Baccarat 1",Layout::cardTableOrigin(0,0)},
    Station{"way.baccarat.2","Baccarat 2",Layout::cardTableOrigin(0,1)},
    Station{"way.blackjack.1","Blackjack 1",Layout::cardTableOrigin(1,0)},
    Station{"way.blackjack.2","Blackjack 2",Layout::cardTableOrigin(1,1)},
    Station{"way.chess","Chess",Layout::chessOrigin}
};
inline constexpr float range=15.f,near=4.f, markerHeight=1.55f;
struct View {
    glm::vec3 eye,forward,right,up;
    float fov{},aspect{};
};
struct Marker {
    float x{},y{},distance{},scale{}; // x,y are NDC, Y up.
    unsigned coverage{};
};
// The existing ground-floor structural walk mask is intentionally
// conservative: no marker through non-walkable wall/void cells. This is not
// a mesh depth test, nor a promise to see through small obstacles/door frames.
inline bool clearLane(glm::vec3 from,glm::vec3 to) {
    using EntrancePreview::Scene;
    const float distance=glm::length(glm::vec2(to.x-from.x,to.z-from.z));
    if(!std::isfinite(distance) || distance>range) return false;
    const unsigned segments=std::max(1u,static_cast<unsigned>(std::ceil(distance/.10f)));
    for(unsigned i=0;i<=segments;++i)
        if(!EntrancePreview::walkable(Scene::Interior,glm::mix(from,to,float(i)/segments)-Layout::shellOrigin))
            return false;
    return true;
}
inline std::optional<Marker> locate(const View& v,glm::vec3 feet,const Station& s) {
    // Use actual support height rather than camera height (third-person boom
    // and looking down from a balcony must not reveal lower-floor stations).
    if(!std::isfinite(feet.y) || std::abs(feet.y-s.floor.y)>.95f ||
       !std::isfinite(v.fov) || v.fov<1.f || v.fov>179.f ||
       !std::isfinite(v.aspect) || v.aspect<=0.f) return {};
    const float distance=glm::length(glm::vec2(s.floor.x-feet.x,s.floor.z-feet.z));
    if(!std::isfinite(distance) || distance>=range || distance<.9f) return {};
    const auto delta=s.floor+glm::vec3(0.f,markerHeight,0.f)-v.eye;
    const float depth=glm::dot(delta,v.forward);
    if(!std::isfinite(depth) || depth<=.15f) return {};
    const auto tang=std::tan(glm::radians(v.fov)*.5f);
    const float x=glm::dot(delta,v.right)/(depth*tang*v.aspect);
    const float y=glm::dot(delta,v.up)/(depth*tang);
    if(!std::isfinite(x) || !std::isfinite(y) || std::abs(x)>.86f || std::abs(y)>.83f) return {};
    if(!clearLane(feet,s.floor) || !clearLane(v.eye,s.floor)) return {};
    const float proximity=1.f-std::clamp((distance-near)/(range-near),0.f,1.f);
    return Marker{x,y,distance,.66f+.34f*proximity,
        std::clamp(static_cast<unsigned>(std::ceil(4.f*proximity)),1u,4u)};
}
}

