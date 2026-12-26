#pragma once
#include "RoomProps.h"
#include "InteractionBounds.h"
#include <span>

namespace Poker3D::GrandStations {
enum Kind : unsigned {Cashier,Jukebox,Prize};
inline constexpr unsigned copies=2;
constexpr RoomProp at(Kind kind,float x,float z) {
    auto out=roomProps[kind];out.floorOrigin={x,0.f,z};return out;
}
// World-space Grand Hall pads. +Z faces the approach for cashier/jukebox;
// prize is authored -X; rotate the western copy 180° toward the main aisle.
inline constexpr std::array<RoomProp,6> grand{{
    at(Cashier,-8.f,4.f),at(Jukebox,-7.f,-16.f),at(Prize,-8.f,-12.f),
    at(Cashier,16.f,4.f),at(Jukebox,15.f,-16.f),at(Prize,16.f,-12.f)
}};
constexpr std::span<const RoomProp> layout(bool casino) {
    return casino?std::span<const RoomProp>(grand):std::span<const RoomProp>(roomProps);
}
constexpr unsigned count(bool casino) {return casino?copies:1u;}
constexpr const RoomProp& prop(bool casino,Kind kind,unsigned copy=0) {
    return layout(casino)[3u*copy+unsigned(kind)];
}
constexpr InteractionBounds bounds(bool casino,Kind kind,unsigned copy) {
    const auto& p=prop(casino,kind,copy);
    return {p.center(),p.halfSize+(kind==Jukebox?glm::vec3(0):boothAimPadding)};
}
inline bool near(glm::vec3 actor,glm::vec3 center,float range) {
    const auto delta=center-actor;return glm::dot(delta,delta)<=range*range;
}
inline std::optional<unsigned> aim(bool casino,Kind kind,glm::vec3 eye,glm::vec3 fwd,glm::vec3 actor) {
    std::optional<unsigned> best;
    float closest=4.5f;
    for(unsigned i=0;i<count(casino);++i) {
        auto b=bounds(casino,kind,i);
        if(!near(actor,b.center,2.25f)) continue;
        if(const auto t=b.hit(eye,fwd,closest);t && (!best || *t<closest)){best=i;closest=*t;}
    }
    return best;
}
inline glm::vec3 nearest(bool casino,Kind kind,glm::vec3 pos) {
    auto best=prop(casino,kind).center();
    if(casino) {
        const auto other=prop(casino,kind,1).center();
        if(glm::distance(glm::vec2(pos.x,pos.z),glm::vec2(other.x,other.z))<
            glm::distance(glm::vec2(pos.x,pos.z),glm::vec2(best.x,best.z))) best=other;
    }
    return best;
}
inline bool reachable(bool casino,Kind kind,glm::vec3 actor,float extra=0.f) {
    return near(actor,nearest(casino,kind,actor),2.25f+extra);
}
}
