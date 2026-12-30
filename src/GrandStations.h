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
constexpr RoomProp logical(Kind kind,glm::vec3 p) {
    auto out=roomProps[kind];out.floorOrigin=p;return out;
}
// Preserve the two logical IDs and their old relative order. Both prize
// windows now live on one secured visual facade, not two standalone meshes.
inline constexpr std::array<RoomProp,6> grand{{
    logical(Cashier,GroundCashier::tellerOrigin(0)),at(Jukebox,-7.f,-16.f),logical(Prize,ServiceQueues::prize.at(0,0,ServiceQueues::prizeTellers[0])),
    logical(Cashier,GroundCashier::tellerOrigin(1)),at(Jukebox,15.f,-16.f),logical(Prize,ServiceQueues::prize.at(0,0,ServiceQueues::prizeTellers[1]))
}};
constexpr std::span<const RoomProp> layout(bool casino) {return casino?std::span<const RoomProp>(grand):std::span<const RoomProp>(roomProps);}
// The original two-copy layout continues to own the prize/jukebox anchors
// and physical legacy props. Cashier has five logical service points on the
// same single physical cage; it does not add meshes, walls or wallets.
inline constexpr auto cashiers=[]{
    std::array<RoomProp,GroundCashier::tellerCount> out{};
    for(unsigned i=0;i<out.size();++i)out[i]=logical(Cashier,GroundCashier::tellerOrigin(i));
    return out;
}();
constexpr unsigned count(bool casino) {return casino?copies:1u;}
constexpr unsigned count(bool casino,Kind kind) {
    return casino&&kind==Cashier?GroundCashier::tellerCount:count(casino);
}
constexpr const RoomProp& prop(bool casino,Kind kind,unsigned copy=0) {
    return casino&&kind==Cashier?cashiers[copy]:layout(casino)[3u*copy+unsigned(kind)];
}
constexpr glm::vec3 front(bool casino,Kind kind,unsigned copy) {
    if(casino&&kind==Cashier)return ServiceQueues::main.normal;
    if(casino&&kind==Prize)return ServiceQueues::prize.normal;
    auto f=kind==Prize?glm::vec3(-1.f,0.f,0.f):glm::vec3(0.f,0.f,1.f);
    int turns=(prop(casino,kind,copy).yawQuarter+4)%4;
    while(turns-->0)f={f.z,0.f,-f.x};
    return f;
}
constexpr glm::vec3 approach(bool casino,Kind kind,unsigned copy,float distance) {
    return prop(casino,kind,copy).floorOrigin+front(casino,kind,copy)*distance+glm::vec3(0.f,1.464f,0.f);
}
inline bool frontSide(bool casino,Kind kind,unsigned copy,glm::vec3 actor,float extra=0.f) {
    if(casino&&kind==Cashier)return GroundCashier::guestZone(actor,copy,extra);
    if(casino&&kind==Prize)return copy<copies&&ServiceQueues::guestZone(ServiceQueues::prize,ServiceQueues::queues[1],
        actor,ServiceQueues::prizeFront,ServiceQueues::prizeTellers[copy],.72f,extra);
    return !casino||kind==Jukebox||glm::dot(actor-prop(casino,kind,copy).floorOrigin,front(casino,kind,copy))>.32f;
}
constexpr InteractionBounds bounds(bool casino,Kind kind,unsigned copy) {
    const auto& p=prop(casino,kind,copy);
    if(casino&&(kind==Cashier||kind==Prize)) {
        const auto& f=kind==Cashier?ServiceQueues::main:ServiceQueues::prize;
        const float a=kind==Cashier?GroundCashier::frontDepth:ServiceQueues::prizeFront;
        const float b=kind==Cashier?GroundCashier::tellerOffsets[copy]:ServiceQueues::prizeTellers[copy];
        const float w=kind==Cashier?GroundCashier::tellerAimHalf:.60f;
        // Debug visualization only; exact aiming transforms the ray to local OBB.
        return {f.at(a,1.27f,b),{.16f*std::abs(f.normal.x)+w*std::abs(f.tangent.x),.36f,
            .16f*std::abs(f.normal.z)+w*std::abs(f.tangent.z)}};
    }
    return {p.center(),p.worldHalf()+(kind==Jukebox?glm::vec3(0):boothAimPadding)};
}
inline bool near(glm::vec3 actor,glm::vec3 center,float range) {
    const auto delta=center-actor;return glm::dot(delta,delta)<=range*range;
}
inline std::optional<unsigned> aim(bool casino,Kind kind,glm::vec3 eye,glm::vec3 fwd,glm::vec3 actor) {
    std::optional<unsigned> best;float closest=4.5f;
    for(unsigned i=0;i<count(casino,kind);++i) {
        auto b=bounds(casino,kind,i);
        if(!near(actor,b.center,2.25f)||!frontSide(casino,kind,i,actor))continue;
        std::optional<float> t;
        if(casino&&kind==Cashier){
            // The camera, like the player, must approach the authored guest
            // face; a rear/through-cage ray may not open an exchange.
            if(ServiceQueues::main.local(eye).z<=GroundCashier::frontDepth)continue;
            t=ServiceQueues::aimedWindow(ServiceQueues::main,eye,fwd,GroundCashier::frontDepth,
                GroundCashier::tellerOffsets[i],GroundCashier::tellerAimHalf,closest);
        }
        else if(casino&&kind==Prize)t=ServiceQueues::aimedWindow(ServiceQueues::prize,eye,fwd,ServiceQueues::prizeFront,
            ServiceQueues::prizeTellers[i],.60f,closest);
        else t=b.hit(eye,fwd,closest);
        if(t&&(!best||*t<closest)){best=i;closest=*t;}
    }
    return best;
}
inline glm::vec3 nearest(bool casino,Kind kind,glm::vec3 pos) {
    auto best=prop(casino,kind).center();
    for(unsigned i=1;i<count(casino,kind);++i){const auto other=prop(casino,kind,i).center();if(glm::distance(glm::vec2(pos.x,pos.z),glm::vec2(other.x,other.z))<
        glm::distance(glm::vec2(pos.x,pos.z),glm::vec2(best.x,best.z)))best=other;}
    return best;
}
struct DropPad {glm::vec3 mouth,direction;};
inline std::optional<DropPad> prizeDropPad(glm::vec3 boothCenter) {
    for(bool casino:{false,true})for(unsigned copy=0;copy<count(casino);++copy) {
        const auto& booth=prop(casino,Prize,copy);if(booth.center()!=boothCenter)continue;
        const auto direction=front(casino,Prize,copy);
        const float depth=casino?ServiceQueues::prizeFront:glm::dot(glm::abs(direction),booth.worldHalf());
        return DropPad{booth.floorOrigin+direction*(depth+.23f)+glm::vec3(0,.91f,0),direction};
    }
    return {};
}
inline std::optional<unsigned> reachableStation(bool casino,Kind kind,glm::vec3 actor,float extra=0.f) {
    std::optional<unsigned> best;float distance=1.e9f;
    for(unsigned i=0;i<count(casino,kind);++i) {
        if(!frontSide(casino,kind,i,actor,extra))continue;
        const auto c=casino&&(kind==Cashier||kind==Prize)?bounds(casino,kind,i).center:prop(casino,kind,i).center();
        if(!near(actor,c,2.25f+extra))continue;const float d=glm::length(actor-c);if(d<distance){distance=d;best=i;}
    }
    return best;
}
inline bool reachable(bool casino,Kind kind,glm::vec3 actor,float extra=0.f){return reachableStation(casino,kind,actor,extra).has_value();}
}
