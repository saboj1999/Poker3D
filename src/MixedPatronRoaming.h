#pragma once
#include "RoomPokerTables.h"
#include "MixedPokerWire.h"

namespace Poker3D::MixedPoker {
// Host-only physical patron controller. The table authority still owns
// claims, hand locks, chip settlement and actions. Guests consume pose only.
class RoamingPatron {
public:
    enum class Phase { Idle, Approaching, Seated, Leaving };
private:
    Identity id_{};
    PokerTableLayout table_{};
    NpcPractice::Navigate navigate_;
    std::function<bool(glm::vec3,glm::vec3)> step_;
    std::function<bool(glm::vec3)> clear_;
    glm::vec3 feet_{},shortRest_{},approach_{};
    std::optional<glm::vec3> longRest_;
    NpcPractice::Path path_;
    std::size_t next_{};
    float yaw_{},timer_{},animation_{};
    int target_=-1,stool_=-1;
    unsigned breaks_{};
    Phase phase_=Phase::Idle;
    bool enabled_{};
    bool plan(glm::vec3 from,glm::vec3 to){
        auto path=navigate_(from,to);
        if(!path||path->empty()||glm::distance(path->back(),to)>.01f)return false;
        path_=std::move(*path);next_=0;return true;
    }
    bool planViaRest(glm::vec3 from,glm::vec3 to){
        if(plan(from,to))return true;
        if(glm::distance(from,shortRest_)<.01f||glm::distance(to,shortRest_)<.01f)return false;
        auto first=navigate_(from,shortRest_),second=navigate_(shortRest_,to);
        if(!first||!second||first->empty()||second->empty()||
           glm::distance(first->back(),shortRest_)>.01f||glm::distance(second->back(),to)>.01f)return false;
        first->insert(first->end(),second->begin(),second->end());
        path_=std::move(*first);next_=0;return true;
    }
    std::optional<glm::vec3> seatApproach(int seat)const{
        const auto anchor=table_.seat(unsigned(seat)).anchor;
        const auto outward=glm::normalize(anchor-table_.origin);
        for(float angle:{0.f,.22f,-.22f,.45f,-.45f}){
            const glm::vec3 dir{outward.x*std::cos(angle)-outward.z*std::sin(angle),0,
                               outward.x*std::sin(angle)+outward.z*std::cos(angle)};
            const auto target=anchor+dir*.59f;
            if(clear_(target)&&table_.acceptsClaim(unsigned(seat),target))return target;
        }
        return {};
    }
    void idle(float delay){phase_=Phase::Idle;timer_=delay;target_=-1;path_.clear();next_=0;}
    bool approach(Phase2::RoomPokerTables& room){
        for(int seat:{2,3,1,0}){
            if(!room.permitsMixedNpcSeat(id_,seat))continue;
            auto target=seatApproach(seat);
            if(!target||!planViaRest(feet_,*target))continue;
            target_=seat;approach_=*target;phase_=Phase::Approaching;return true;
        }
        idle(2.f);return false;
    }
    bool leave(Phase2::RoomPokerTables& room){
        // Preserve the old committed seat unless both egress and path are
        // valid. The table refuses standing during unresolved hands/results.
        const auto egress=approach_;
        if(!clear_(egress))return false;
        const bool longBreak=longRest_&&breaks_%2!=0;
        if(!(longBreak&&planViaRest(egress,*longRest_))&&!plan(egress,shortRest_))return false;
        if(!room.standMixedNpc(id_)){path_.clear();return false;}
        feet_=egress;stool_=-1;phase_=Phase::Leaving;timer_=0.f;++breaks_;return true;
    }
public:
    bool configure(Identity id,PokerTableLayout layout,NpcPractice::Navigate navigate,
                   std::function<bool(glm::vec3)> clear,
                   std::function<bool(glm::vec3,glm::vec3)> step,
                   std::optional<glm::vec3> longRest={}){
        *this=RoamingPatron{};
        if(id.kind!=Kind::Npc||!id||!navigate||!clear||!step)return false;
        id_=id;table_=layout;navigate_=std::move(navigate);clear_=std::move(clear);step_=std::move(step);
        for(int stool:{2,3,1,0}){
            auto point=seatApproach(stool);if(!point)continue;
            const auto anchor=layout.seat(unsigned(stool)).anchor;
            const auto direction=glm::normalize(*point-anchor);
            for(float distance:{2.5f,1.8f,1.4f}){
                const auto rest=anchor+direction*distance;
                if(!clear_(rest)||!navigate_(rest,*point)||!navigate_(*point,rest))continue;
                feet_=shortRest_=rest;approach_=*point;enabled_=true;timer_=1.f;break;
            }
            if(enabled_)break;
        }
        if(enabled_&&longRest&&clear_(*longRest)&&navigate_(shortRest_,*longRest)&&navigate_(*longRest,shortRest_))
            longRest_=longRest;
        return enabled_;
    }
    std::optional<glm::vec3> neutralDeathFeet()const{
        if(!enabled_)return {};
        const auto p=phase_==Phase::Seated?approach_:feet_;
        return clear_(p)?std::optional<glm::vec3>(p):std::nullopt;
    }
    std::optional<glm::vec3> respawnFeet()const{return clear_&&clear_(shortRest_)?std::optional<glm::vec3>(shortRest_):std::nullopt;}
    bool resume(Identity who,glm::vec3 feet){
        if(who.kind!=Kind::Npc||who.id!=id_.id||who.generation<=id_.generation||!clear_||!clear_(feet))return false;
        id_=who;feet_=feet;enabled_=true;stool_=-1;idle(1.f);return true;
    }
    bool enabled()const{return enabled_;}
    glm::vec3 feet()const{return feet_;}
    Phase phase()const{return phase_;}
    int stool()const{return stool_;}
    bool hasLongRest()const{return longRest_.has_value();}
    void tick(float dt,Phase2::RoomPokerTables& room){
        if(!enabled_||!room.mixedEnabled(table_.id)||!std::isfinite(dt))return;
        if(!room.mixedNpcLive(id_)){enabled_=false;path_.clear();stool_=-1;return;}
        dt=std::clamp(dt,0.f,.10f);timer_=std::max(0.f,timer_-dt);
        if(phase_==Phase::Seated){
            if(room.mixedHumanPresent()||room.active(table_.id))timer_=12.f;
            else if(timer_<=0.f&&!leave(room))timer_=2.f;
            return;
        }
        if(phase_==Phase::Idle&&timer_<=0.f)approach(room);
        if(phase_==Phase::Approaching&&!room.permitsMixedNpcSeat(id_,target_)){idle(1.f);return;}
        if(phase_==Phase::Leaving&&room.mixedHumanPresent()&&timer_<=0.f){if(!approach(room))return;}
        if(phase_!=Phase::Approaching&&phase_!=Phase::Leaving)return;
        float remaining=dt*1.45f;animation_=std::fmod(animation_+dt*1.5f,1.f);
        while(remaining>0.f&&next_<path_.size()){
            const auto delta=path_[next_]-feet_;const float distance=glm::length(delta);
            const auto next=distance>remaining?feet_+delta*(remaining/distance):path_[next_];
            if(!step_(feet_,next)){idle(2.f);return;}
            if(distance>.001f)yaw_=std::atan2(delta.x,delta.z);
            feet_=next;if(distance>remaining)return;
            ++next_;remaining-=distance;
        }
        if(next_!=path_.size())return;
        if(phase_==Phase::Approaching){
            if(!clear_(feet_)||glm::distance(feet_,approach_)>.02f||!room.claimMixedNpc(id_,target_,feet_)){idle(2.f);return;}
            stool_=target_;feet_=table_.seat(unsigned(stool_)).anchor;
            const auto local=feet_-table_.origin;yaw_=std::atan2(-local.x,-local.z);
            phase_=Phase::Seated;timer_=12.f;path_.clear();
        }else idle(6.f);
    }
    Wire::PoseFrame frame(std::uint32_t sequence)const{
        const bool seated=phase_==Phase::Seated;
        const bool walking=phase_==Phase::Approaching||phase_==Phase::Leaving;
        Net::Pose pose{feet_.x,feet_.y,feet_.z,yaw_,seated?1.f:walking?animation_:0.f,
            std::uint8_t(seated?Net::seatedPoseMotion:walking?1:0),enabled_,{},{},0,Net::PoseScene::Interior};
        return {id_,sequence,pose,seated?table_.id:2u,seated?unsigned(stool_):4u};
    }
};
}
