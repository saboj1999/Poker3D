#pragma once
#include "CasinoDoorTravel.h"
#include "CasinoInteriorStairs.h"
#include "PokerWire.h"
#include "ServiceQueues.h"

namespace Poker3D::CasinoArrival {
namespace Door=CasinoDoorTravel;
namespace Entrance=EntrancePreview;
inline constexpr std::array<float,Net::capacity> roomSpawnX{-1.14f,-.38f,.38f,1.14f};
inline glm::vec3 spawnFeet(unsigned slot) {
    if(slot>=Net::capacity) slot=0;
    glm::vec3 feet{roomSpawnX[slot],0.f,22.f+(slot%2)*.7f};
    feet.y=Entrance::exteriorGround(feet);
    return feet;
}
inline constexpr glm::vec3 titlePlazaEye{1.20f,3.2f,24.4f};
inline constexpr glm::vec3 titleTarget{0.f,5.9f,6.4f};
inline constexpr glm::vec3 titleEye=Door::outsideOrigin+titlePlazaEye;
inline constexpr glm::vec3 titleDirection=titleTarget-titlePlazaEye;
inline glm::vec3 coordinates(Net::Pose p) {return {p.x,p.y,p.z};}
inline glm::vec3 renderPosition(Net::Pose p) {
    return coordinates(p)+(p.scene==Net::PoseScene::Exterior?Door::outsideOrigin:glm::vec3{});
}
inline bool closeEnough(glm::vec3 a,glm::vec3 b,float max) {
    const auto d=glm::vec2(a.x-b.x,a.z-b.z);
    return glm::dot(d,d)<=max*max;
}
// Input is active and decoded before this callback. There is no portal if
// the host isn't running the casino layout, and first pose must be outside.
inline bool exactGroundSeat(Net::Pose p,glm::vec3 anchor) {
    const auto d=coordinates(p)-anchor;
    return p.active && p.scene==Net::PoseScene::Interior && p.motion==Net::seatedPoseMotion &&
           std::abs(d.y)<.04f && glm::dot(d,d)<.06f*.06f &&
           std::abs(anchor.y)<.04f &&
           Entrance::walkable(Entrance::Scene::Interior,anchor-CasinoGameplayLayout::shellOrigin);
}
inline bool admitPose(unsigned slot,Net::Pose prior,Net::Pose incoming,
                      std::optional<glm::vec3> authorizedSeat={}) {
    if(slot>=Net::capacity || incoming.scene==Net::PoseScene::Legacy) return false;
    const auto next=coordinates(incoming), last=coordinates(prior);
    std::optional<float> insideGround;
    if(incoming.scene==Net::PoseScene::Exterior) {
        const auto ground=Entrance::exteriorGround(next);
        if(!std::isfinite(ground) || next.y<ground-.05f || next.y>ground+.87f) return false;
    } else {
        insideGround=CasinoInteriorStairs::advertisedGround(next,incoming.motion,incoming.phase);
        // Some authored stools underlap the controller-expanded table hull.
        // Require an already-authorized exact seated root; a pose cannot claim a chair.
        if(!insideGround && prior.active && prior.scene==Net::PoseScene::Interior &&
           authorizedSeat && exactGroundSeat(incoming,*authorizedSeat)) insideGround=0.f;
        if(!insideGround || ServiceQueues::blocksAtFloor(next,*insideGround)) return false;
    }
    if(!prior.active)
        return incoming.scene==Net::PoseScene::Exterior && closeEnough(next,spawnFeet(slot),2.25f);
    if(prior.scene==incoming.scene) {
        if(!insideGround) return true;
        auto from=CasinoInteriorStairs::advertisedGround(last,prior.motion,prior.phase);
        // 'prior' was previously accepted by the host. Seat authority may already
        // have been released by the stand command; allow exit to valid ground.
        if(!from && exactGroundSeat(prior,{last.x,0.f,last.z})) from=0.f;
        if(!from) return false;
        // The exact same measured closed service fixtures and rope segments
        // govern local and host movement. A pose cannot tunnel beyond a rail;
        // existing seat authorization never bypasses a service guard.
        if(std::abs(*from-*insideGround)<.08f &&
           ServiceQueues::blocksAtFloor(last,next,*insideGround)) return false;
        if(*from==0.f && *insideGround==0.f) return !MainBarLounge::blocksSegment(last-CasinoGameplayLayout::shellOrigin,next-CasinoGameplayLayout::shellOrigin);
        return CasinoInteriorStairs::followsRaisedRoute(last,*from,next,*insideGround);
    }
    if(insideGround && *insideGround!=0.f) return false;
    const auto door=Entrance::interior.doorway.center+CasinoGameplayLayout::shellOrigin;
    if(prior.scene==Net::PoseScene::Exterior && incoming.scene==Net::PoseScene::Interior)
        return closeEnough(last,Door::outsideReturn,2.f) &&
               closeEnough(next,CasinoGameplayLayout::lobbySpawn,1.75f);
    return prior.scene==Net::PoseScene::Interior && incoming.scene==Net::PoseScene::Exterior &&
           closeEnough(last,door,2.f) && closeEnough(next,Door::outsideReturn,1.75f);
}
}
