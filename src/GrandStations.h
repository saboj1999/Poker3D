#pragma once
#include "RoomProps.h"
#include "GroundCashier.h"
#include "InteractionBounds.h"
#include <span>

namespace Poker3D::GrandStations {
enum Kind : unsigned {Cashier,Jukebox,Prize};
inline constexpr unsigned copies=2;
constexpr RoomProp at(Kind kind,float x,float z,int quarter=0) {
    auto out=roomProps[kind];out.floorOrigin={x,0.f,z};out.yawQuarter=quarter;return out;
}
// World-space Grand Hall pads. +Z faces the approach for cashier/jukebox;
// prize is authored -X; rotate the western copy 180° toward the main aisle.
inline constexpr std::array<RoomProp,6> grand{{
    at(Cashier,17.f,GroundCashier::tellerZ[0],-1),at(Jukebox,-7.f,-16.f),at(Prize,-9.f,1.25f,2),
    at(Cashier,17.f,GroundCashier::tellerZ[1],-1),at(Jukebox,15.f,-16.f),at(Prize,-9.f,4.0f,2)
}};
constexpr std::span<const RoomProp> layout(bool casino) {
    return casino?std::span<const RoomProp>(grand):std::span<const RoomProp>(roomProps);
}
constexpr unsigned count(bool casino) {return casino?copies:1u;}
constexpr const RoomProp& prop(bool casino,Kind kind,unsigned copy=0) {
    return layout(casino)[3u*copy+unsigned(kind)];
}
constexpr glm::vec3 front(bool casino,Kind kind,unsigned copy) {
    auto f=kind==Prize?glm::vec3(-1.f,0.f,0.f):glm::vec3(0.f,0.f,1.f);
    int turns=(prop(casino,kind,copy).yawQuarter+4)%4;
    while(turns-->0)f={f.z,0.f,-f.x};
    return f;
}
constexpr glm::vec3 approach(bool casino,Kind kind,unsigned copy,float distance) {
    return prop(casino,kind,copy).floorOrigin+front(casino,kind,copy)*distance+glm::vec3(0.f,1.464f,0.f);
}
inline bool frontSide(bool casino,Kind kind,unsigned copy,glm::vec3 actor) {
    if(casino && kind==Cashier) return GroundCashier::guestZone(actor,copy);
    return !casino || kind==Jukebox ||
        glm::dot(actor-prop(casino,kind,copy).floorOrigin,front(casino,kind,copy))>.32f;
}
constexpr InteractionBounds bounds(bool casino,Kind kind,unsigned copy) {
    const auto& p=prop(casino,kind,copy);
    if(casino && kind==Cashier)
        return {{GroundCashier::frontX,1.27f,GroundCashier::tellerZ[copy]},{.16f,.36f,.46f}};
    return {p.center(),p.worldHalf()+(kind==Jukebox?glm::vec3(0):boothAimPadding)};
}
inline bool near(glm::vec3 actor,glm::vec3 center,float range) {
    const auto delta=center-actor;return glm::dot(delta,delta)<=range*range;
}
inline std::optional<unsigned> aim(bool casino,Kind kind,glm::vec3 eye,glm::vec3 fwd,glm::vec3 actor) {
    std::optional<unsigned> best;
    float closest=4.5f;
    for(unsigned i=0;i<count(casino);++i) {
        auto b=bounds(casino,kind,i);
        if(!near(actor,b.center,2.25f) || !frontSide(casino,kind,i,actor)) continue;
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
struct DropPad { glm::vec3 mouth,direction; };
inline std::optional<DropPad> prizeDropPad(glm::vec3 boothCenter) {
    for(bool casino:{false,true}) for(unsigned copy=0;copy<count(casino);++copy) {
        const auto& booth=prop(casino,Prize,copy);
        if(booth.center()!=boothCenter) continue;
        const auto direction=front(casino,Prize,copy);
        const float depth=glm::dot(glm::abs(direction),booth.worldHalf());
        return DropPad{booth.floorOrigin+direction*(depth+.23f)+glm::vec3(0,.91f,0),direction};
    }
    return {};
}
inline bool reachable(bool casino,Kind kind,glm::vec3 actor,float extra=0.f) {
    if(casino && kind==Cashier) return GroundCashier::guestZone(actor,0,extra) || GroundCashier::guestZone(actor,1,extra);
    for(unsigned i=0;i<count(casino);++i)
        if(frontSide(casino,kind,i,actor) && near(actor,prop(casino,kind,i).center(),2.25f+extra)) return true;
    return false;
}
}
