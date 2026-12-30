#pragma once
#include "GrandStations.h"
#include "CasinoInteriorStairs.h"
#include "CashierAmount.h"
#include "PokerWire.h"

namespace Poker3D::CashierAccess {
enum class Site { Ground, Reserve };
inline constexpr std::array<float,2> reserveTellers{-.80f,.80f}; // exact v008 front transaction labels
inline constexpr int reserveWireStep=100; // shared production wallet 1 Money : 1 Chip
inline bool reserveFloor(float eyeY){return std::abs(eyeY-(ServiceQueues::reserve.origin.y+CasinoInteriorStairs::eyeHeight))<.08f;}
inline bool reserveReach(glm::vec3 actor,unsigned teller){
    if(teller>=reserveTellers.size()||!reserveFloor(actor.y)) return false;
    return !ServiceQueues::blocksAtFloor(actor,ServiceQueues::reserve.origin.y)&&
        ServiceQueues::guestZone(ServiceQueues::reserve,ServiceQueues::queues[2],actor,
            ServiceQueues::reserveFront,reserveTellers[teller],.50f);
}
inline std::optional<Site> reachable(bool casino,glm::vec3 actor,float groundAllowance=0.f){
    if(std::abs(actor.y-CasinoInteriorStairs::eyeHeight)<.40f&&
        GrandStations::reachable(casino,GrandStations::Cashier,{actor.x,1.4f,actor.z},groundAllowance))return Site::Ground;
    if(casino&&reserveFloor(actor.y)){
        const auto supported=CasinoInteriorStairs::support(actor,actor);
        if(!supported||!reserveFloor(supported->y))return {};
        for(unsigned i=0;i<reserveTellers.size();++i)if(reserveReach(actor,i))return Site::Reserve;
    }
    return {};
}
inline std::optional<unsigned> reserveAim(glm::vec3 eye,glm::vec3 forward,glm::vec3 actor){
    if(reachable(true,actor)!=Site::Reserve)return {};
    std::optional<unsigned> best;float nearest=4.5f;
    for(unsigned i=0;i<reserveTellers.size();++i){
        if(!reserveReach(actor,i))continue;
        if(const auto hit=ServiceQueues::aimedWindow(ServiceQueues::reserve,eye,forward,
                ServiceQueues::reserveFront,reserveTellers[i],.42f,nearest)){
            best=i;nearest=*hit;
        }
    }
    return best;
}
inline std::optional<Site> aim(bool casino,glm::vec3 eye,glm::vec3 forward,glm::vec3 actor){
    const auto site=reachable(casino,actor);if(site==Site::Ground){
        if(GrandStations::aim(casino,GrandStations::Cashier,eye,forward,{actor.x,1.4f,actor.z}))return site;
    }else if(site==Site::Reserve&&reserveAim(eye,forward,actor))return site;
    return {};
}
inline std::optional<Site> peerSite(bool casino,const Net::Pose& pose){
    if(!pose.active)return {};
    // Preserve the legacy room gate. Casino ground and Reserve transactions
    // must come from a real accepted standing interior floor, not an airborne,
    // seated or exterior pose masquerading at a teller's X/Z.
    if(!casino)return std::abs(pose.y)<.35f?reachable(false,{pose.x,1.464f,pose.z},.30f):std::nullopt;
    if(std::abs(pose.y)<.35f){
        if(pose.scene!=Net::PoseScene::Interior||pose.motion>2u)return {};
        const auto floor=CasinoInteriorStairs::advertisedGround({pose.x,pose.y,pose.z},pose.motion,pose.phase);
        if(!floor||!ServiceQueues::floorMatches(*floor,ServiceQueues::main))return {};
        const auto site=reachable(true,{pose.x,*floor+CasinoInteriorStairs::eyeHeight,pose.z},.30f);
        return site==Site::Ground?site:std::nullopt;
    }
    // Upper floor must be an accepted interior grounded pose, never a seat,
    // jump, stair riser or arbitrary claimed y. Existing movement authority
    // remains independent from the cashier transaction packet.
    if(!casino||pose.scene!=Net::PoseScene::Interior||pose.motion>2u)return {};
    const glm::vec3 root{pose.x,pose.y,pose.z};
    const auto floor=CasinoInteriorStairs::advertisedGround(root,pose.motion,pose.phase);
    if(!floor||!ServiceQueues::floorMatches(*floor,ServiceQueues::reserve))return {};
    const auto site=reachable(casino,{pose.x,*floor+CasinoInteriorStairs::eyeHeight,pose.z});
    return site==Site::Reserve?site:std::nullopt;
}
inline bool permits(std::optional<Site> site,CashierRequest r){
    return site.has_value()&&r.lots>0&&(site!=Site::Reserve||r.lots%reserveWireStep==0);
}
inline CashierRules displayRules(CashierRules r,bool reserve){
    if(reserve){r.moneyPerLot*=reserveWireStep;r.chipsPerLot*=reserveWireStep;}
    return r;
}
inline std::optional<CashierRequest> toWire(CashierRequest r,bool reserve){
    if(r.lots<=0||r.lots>cashierMaxLots/(reserve?reserveWireStep:1))return {};
    if(reserve)r.lots*=reserveWireStep;
    return r;
}
}
