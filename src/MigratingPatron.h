#pragma once
#include "NpcVenueCoordinator.h"
#include "MixedPatronRoaming.h"
#include "CasinoTableSteamRoom.h"
#include "NpcNavigation.h"
#include "BaccaratPresentation.h"

namespace Poker3D::MixedPoker {
// One host actor, one account, one pose. Venue ownership comes only from
// NpcVenue::Coordinator's actual table admission/settlement callbacks.
class MigratingPatron {
    using Phase=RoamingPatron::Phase;
    Phase2::RoomPokerTables& room_;
    CasinoRoom::SteamBinding& binding_;
    const PokerTableLayout poker_;
    const glm::vec3 bacOrigin_;
    const unsigned pChair_=2,bChair_=2;
    NpcPractice::Navigate base_;
    std::function<bool(glm::vec3)> clear_;
    std::function<bool(glm::vec3,glm::vec3)> step_;
    std::unique_ptr<NpcVenue::Coordinator> coordinator_;
    std::optional<NpcActivities::Ticket> ticket_;
    glm::vec3 feet_{},rest_{},pApproach_{},bApproach_{},bAnchor_{},approach_{};
    NpcPractice::Path path_;
    std::size_t next_{};
    float yaw_{},animation_{},timer_=1.f,idleAtTable_{};unsigned rounds_{};
    bool enabled_{},sawRound_{},wasBusy_{},hasVisited_{};
    Identity id_{};
    Phase phase_=Phase::Idle;
    unsigned preferred_=0,venue_=0;
    bool validApproaches()const{
        return clear_(rest_)&&clear_(pApproach_)&&clear_(bApproach_);
    }
    std::optional<NpcPractice::Path> route(glm::vec3 a,glm::vec3 b)const{
        if(auto p=base_(a,b))return p;
        // Exact verified public aisle route between the rooms. Every
        // segment uses the live checked graph callback, not a teleport.
        const auto corridor=CasinoGameplayLayout::shellOrigin+glm::vec3{-36,0,0};
        const auto aisle=bacOrigin_+glm::vec3{-5,0,1.5f};
        for(auto mid:{rest_,corridor,aisle}){
            auto p=base_(a,mid),q=base_(mid,b);
            if(p&&q){p->insert(p->end(),q->begin(),q->end());return p;}
        }
        for(auto order:{std::array<glm::vec3,3>{rest_,corridor,aisle},std::array<glm::vec3,3>{aisle,corridor,rest_}}){
            auto p=base_(a,order[0]),q=base_(order[0],order[1]),t=base_(order[1],order[2]),u=base_(order[2],b);
            if(p&&q&&t&&u){p->insert(p->end(),q->begin(),q->end());p->insert(p->end(),t->begin(),t->end());p->insert(p->end(),u->begin(),u->end());return p;}
        }
        return {};
    }
    bool install(Identity id){
        auto* authority=binding_.migratingBaccaratAuthority();
        if(!authority||!binding_.prepareMigratingBaccarat(id))return false;
        auto next=std::make_unique<NpcVenue::Coordinator>(room_,*authority,id);
        auto admission=[this](glm::vec3 p,unsigned chair){
            return chair==bChair_&&std::abs(p.y-bAnchor_.y)<=.42f&&
                glm::distance(glm::vec2(p.x,p.z),glm::vec2(bAnchor_.x,bAnchor_.z))<=1.25f;
        };
        if(!next->configure(poker_,pChair_,pApproach_,bChair_,bApproach_,clear_,admission,
                            [this]{return binding_.npcClock();}))return false;
        coordinator_=std::move(next);id_=id;return true;
    }
    void idle(float delay){
        ticket_.reset();path_.clear();next_=0;phase_=Phase::Idle;timer_=delay;venue_=0;
    }
    void cancelRoute(){
        if(ticket_&&coordinator_)coordinator_->interrupt(*ticket_);
        idle(2.f);
    }
public:
    MigratingPatron(Phase2::RoomPokerTables& room,CasinoRoom::SteamBinding& binding,
                    PokerTableLayout poker,glm::vec3 bacOrigin)
        :room_(room),binding_(binding),poker_(poker),bacOrigin_(bacOrigin){}
    bool configure(Identity id,glm::vec3 rest,NpcPractice::Navigate nav,
                   std::function<bool(glm::vec3)> clear,
                   std::function<bool(glm::vec3,glm::vec3)> step){
        if(!nav||!clear||!step)return false;
        base_=std::move(nav);clear_=std::move(clear);step_=std::move(step);
        rest_=feet_=rest;
        const auto anchor=poker_.seat(pChair_).anchor;
        pApproach_=anchor+glm::normalize(anchor-poker_.origin)*.59f;
        bAnchor_=bacOrigin_+BaccaratPresentation::seats[bChair_];
        bApproach_=bAnchor_+glm::normalize(bAnchor_-bacOrigin_)*.59f;
        if(!validApproaches()||!route(rest_,pApproach_)||!route(pApproach_,bApproach_)||!route(bApproach_,pApproach_))return false;
        if(!install(id))return false;
        idle(1.f);enabled_=true;return true;
    }
    bool enabled()const{return enabled_;}
    glm::vec3 feet()const{return feet_;}
    unsigned venue()const{return phase_==Phase::Seated?venue_:0;}
    Phase phase()const{return phase_;}
    std::optional<glm::vec3> neutralDeathFeet()const{
        const auto p=phase_==Phase::Seated?approach_:feet_;
        return enabled_&&clear_(p)?std::optional<glm::vec3>(p):std::nullopt;
    }
    std::optional<glm::vec3> respawnFeet()const{return clear_&&clear_(rest_)?std::optional<glm::vec3>(rest_):std::nullopt;}
    bool suspend(){
        if(!enabled_)return false;
        if(!binding_.suspendMigratingBaccarat(id_))return false;
        // The neutral life authority already suspended Poker; Baccarat
        // releases the physical hold but retains any unpaid escrow lease.
        coordinator_.reset();idle(1.f);enabled_=false;return true;
    }
    bool resume(Identity next,glm::vec3 feet){
        if(next.id!=id_.id||next.generation<=id_.generation||!clear_(feet)||!install(next))return false;
        feet_=feet;idle(1.f);enabled_=true;return true;
    }
    void tick(float dt){
        if(!enabled_||!room_.mixedNpcLive(id_)||!coordinator_||!std::isfinite(dt))return;
        dt=std::clamp(dt,0.f,.10f);timer_=std::max(0.f,timer_-dt);coordinator_->tick(dt);
        if(phase_==Phase::Seated){
            const bool busy=venue_==NpcVenue::Coordinator::poker?room_.active(1):
                binding_.migratingBaccaratAuthority()->baccaratPatronBusy({id_.id,id_.generation});
            if(busy){sawRound_=wasBusy_=true;idleAtTable_=0.f;return;}
            if(wasBusy_){wasBusy_=false;++rounds_;}idleAtTable_+=dt;
            bool company=false;
            if(venue_==NpcVenue::Coordinator::poker)company=room_.mixedAuthority()&&room_.mixedAuthority()->npcHumanPresent();
            else for(unsigned peer=0;peer<Net::capacity;++peer)if(auto seat=binding_.seat(peer);seat&&seat->key==CasinoTableWire::npcBaccaratKey){company=true;break;}
            const bool leave=company?(rounds_>=3||idleAtTable_>=45.f):idleAtTable_>=(sawRound_?8.f:30.f);
            if(leave&&clear_(approach_)&&coordinator_->finish(*ticket_)){
                // Existing sit/stand transition moves only to the approved
                // egress; all travel between tables remains incremental.
                feet_=approach_;preferred_=venue_==NpcVenue::Coordinator::poker?1:0;
                sawRound_=false;hasVisited_=true;idle(1.f);
            }
            return;
        }
        if(phase_==Phase::Idle&&timer_<=0.f){
            constexpr std::array<NpcActivities::ActivityId,2> venues{NpcVenue::Coordinator::poker,NpcVenue::Coordinator::baccarat};
            bool pokerCompany=room_.mixedAuthority()&&room_.mixedAuthority()->npcHumanPresent(),bacCompany=false;
            for(unsigned peer=0;peer<Net::capacity;++peer)if(auto seat=binding_.seat(peer);seat&&seat->key==CasinoTableWire::npcBaccaratKey){bacCompany=true;break;}
            const auto choice=!hasVisited_&&pokerCompany!=bacCompany?(pokerCompany?0u:1u):preferred_;
            auto plan=coordinator_->begin(venues,choice,feet_,[this](auto a,auto b){return route(a,b);});
            if(!plan){timer_=2.f;return;}
            ticket_=plan->ticket;venue_=ticket_->activity;path_=std::move(plan->path);next_=0;
            approach_=venue_==NpcVenue::Coordinator::poker?pApproach_:bApproach_;phase_=Phase::Approaching;
        }
        if(phase_!=Phase::Approaching)return;
        float remaining=dt*1.45f;animation_=std::fmod(animation_+dt*1.5f,1.f);
        while(remaining>0.f&&next_<path_.size()){
            const auto delta=path_[next_]-feet_;const auto distance=glm::length(delta);
            const auto next=distance>remaining?feet_+delta*(remaining/distance):path_[next_];
            if(!step_(feet_,next)){cancelRoute();return;}
            if(distance>.001f)yaw_=std::atan2(delta.x,delta.z);
            feet_=next;if(distance>remaining)return;
            ++next_;remaining-=distance;
        }
        if(next_!=path_.size())return;
        if(coordinator_->arrive(*ticket_,feet_)!=NpcActivities::Result::Accepted){cancelRoute();return;}
        feet_=venue_==NpcVenue::Coordinator::poker?poker_.seat(pChair_).anchor:bAnchor_;
        const auto towards=(venue_==NpcVenue::Coordinator::poker?poker_.origin:bacOrigin_)-feet_;
        yaw_=std::atan2(towards.x,towards.z);phase_=Phase::Seated;timer_=30.f;sawRound_=wasBusy_=false;rounds_=0;idleAtTable_=0.f;
    }
    Wire::PoseFrame frame(std::uint32_t seq)const{
        const bool seated=phase_==Phase::Seated,walking=phase_==Phase::Approaching;
        Net::Pose p{feet_.x,feet_.y,feet_.z,yaw_,seated?1.f:walking?animation_:0.f,
            std::uint8_t(seated?Net::seatedPoseMotion:walking?1:0),enabled_,{},{},0,Net::PoseScene::Interior};
        const bool atPoker=venue_==NpcVenue::Coordinator::poker;
        return {id_,seq,p,seated?(atPoker?poker_.id:Wire::baccaratSeatTable):2u,seated?(atPoker?pChair_:bChair_):4u};
    }
};
}
