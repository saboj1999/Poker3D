#pragma once
#include "PokerTableLayout.h"
#include "Holdem.h"
#include "PlayerVitals.h"
#include "PrizeSession.h"
#include "InteractionBounds.h"
#include <functional>
#include <vector>

namespace Poker3D::NpcPractice {
// Local-authoritative casino patrons. IDs are independent of Steam peers;
// the explicit adapter maps each patron to a reserved solo poker stool only.
struct Id { unsigned value{}; bool operator==(const Id&)const=default; };
using Path=std::vector<glm::vec3>;
// Compatible with a future baked SDK findPath. Every waypoint is a FOOT
// position, not a view height. No network/client simulation calls this.
using Navigate=std::function<std::optional<Path>(glm::vec3,glm::vec3)>;
inline std::optional<Path> checkedLine(glm::vec3 a,glm::vec3 b,
                                      const std::function<bool(glm::vec3)>& clear) {
    const float d=glm::distance(a,b);
    const unsigned n=std::max(1u,static_cast<unsigned>(std::ceil(d/.08f)));
    for(unsigned i=0;i<=n;++i) if(!clear(glm::mix(a,b,float(i)/float(n))))return {};
    return Path{b};
}
enum class Phase { Away, Approaching, Waiting, Leaving, Dead };
struct Patron {
    Id id{};
    unsigned stool{};
    glm::vec3 seat{},approach{},away{},feet{};
    float chairYaw{},yaw{},timer{};
    Phase phase{Phase::Away};
    Path path;
    std::size_t next{};
    bool retryDelay{};
    PlayerVitals vitals;
    std::uint64_t generation=1;
    bool alive()const{return phase!=Phase::Dead;}

    bool seated()const{return phase==Phase::Waiting;}
    bool walking()const{return phase==Phase::Approaching||phase==Phase::Leaving;}
};
struct LootCandidate {
    Id id{};std::uint64_t generation{};
    PrizeSession::Location at{};
    PrizeSession::WorldTransfer item{};
};
class Roster {
    std::array<Patron,3> people_{};
    Navigate navigate_;
    bool enabled_{};
    std::function<bool(glm::vec3,glm::vec3)> liveStep_;
    std::optional<glm::vec3> excursion_;
    bool startRoute(Patron& p,glm::vec3 goal,Phase next) {
        auto route=navigate_(p.feet,goal);
        if(!route||route->empty()||glm::distance(route->back(),goal)>.01f)return false;
        p.path=std::move(*route);p.next=0;p.phase=next;p.retryDelay=false;return true;
    }
    void move(Patron& p,float dt) {
        float remaining=dt*1.45f;
        while(remaining>0.f&&p.next<p.path.size()) {
            const auto dir=p.path[p.next]-p.feet;
            const float distance=glm::length(dir);
            if(distance>.001f) {
                p.yaw=std::atan2(dir.x,dir.z);
                if(distance>remaining) {auto next=p.feet+dir*(remaining/distance); if(liveStep_&&!liveStep_(p.feet,next)){p.phase=Phase::Away;p.timer=2.f;p.retryDelay=true;p.path.clear();p.next=0;return;} p.feet=next;return;}
            }
            if(liveStep_&&!liveStep_(p.feet,p.path[p.next])){p.phase=Phase::Away;p.timer=2.f;p.retryDelay=true;p.path.clear();p.next=0;return;}
            p.feet=p.path[p.next++];remaining-=distance;
        }
        if(p.next!=p.path.size())return;
        if(p.phase==Phase::Approaching) {
            // Chair admission: only the final, approved approach within
            // existing seat reach may commit the intentionally overlapping sit pose.
            p.feet=p.seat;p.yaw=p.chairYaw;p.phase=Phase::Waiting;p.timer=18.f+4.f*float(p.stool);
        } else {
            p.phase=Phase::Away;p.timer=6.f+3.f*float(p.stool);
        }
        p.path.clear();p.next=0;
    }
public:
    bool configure(const PokerTableLayout& table,Navigate navigate,
                   const std::function<bool(glm::vec3)>& clear,
                   std::function<bool(glm::vec3,glm::vec3)> liveStep={},std::optional<glm::vec3> excursion={}) {
        enabled_=false;navigate_=std::move(navigate);liveStep_=std::move(liveStep);excursion_=excursion;
        for(unsigned i=0;i<people_.size();++i) {
            auto& p=people_[i];p={};p.id={101+i};p.stool=i+1;
            p.seat=table.seat(p.stool).anchor;
            const auto outward=glm::normalize(p.seat-table.origin);
            p.chairYaw=std::atan2(-outward.x,-outward.z);bool found=false;
            // Fan away from the table center. Every approach and retreat
            // uses the same bounded route service and existing stool reach.
            for(float length:{1.8f,1.4f,1.f}) {
                for(float angle:{0.f,.22f,-.22f,.45f,-.45f}) {
                    const glm::vec3 dir{outward.x*std::cos(angle)-outward.z*std::sin(angle),0,
                                       outward.x*std::sin(angle)+outward.z*std::cos(angle)};
                    const auto approach=p.seat+dir*.59f,away=p.seat+dir*length;
                    if(!table.acceptsClaim(p.stool,approach)||!clear(approach)||!clear(away))continue;
                    const auto path=navigate_(away,approach),back=navigate_(approach,away);
                    if(!path||!back||path->empty()||back->empty()||
                       glm::distance(path->back(),approach)>.01f||glm::distance(back->back(),away)>.01f)continue;
                    bool overlap=false;
                    for(unsigned j=0;j<i;++j) {
                        overlap|=glm::distance(people_[j].away,away)<.45f;
                        overlap|=glm::distance(people_[j].approach,approach)<.45f;
                    }
                    if(overlap)continue;
                    p.away=away;p.approach=approach;p.feet=away;
                    p.yaw=p.chairYaw;p.timer=.4f+.8f*float(i);found=true;break;
                }
                if(found)break;
            }
            if(!found)return false;
        }
        enabled_=true;return true;
    }
    bool enabled()const{return enabled_;}
    const auto& patrons()const{return people_;}
    const Patron* find(Id id)const{
        for(const auto& p:people_)if(p.id==id)return &p;
        return nullptr;
    }
    // Neutral life transition: preserve identity and inventory, cancel route.
    // Seated patrons use their already validated standing approach as body origin.
    bool observeHealth(Id id,float health) {
        if(!enabled_ || !std::isfinite(health))return false;
        for(auto& p:people_)if(p.id==id && p.alive()){
            p.vitals.syncHealth(health);
            if(p.vitals.health()>0.f)return false;
            if(p.seated())p.feet=p.approach;
            p.phase=Phase::Dead;p.timer=20.f;p.path.clear();p.next=0;p.retryDelay=false;
            return true;
        }
        return false;
    }
    std::array<bool,4> eligible()const {
        if(!enabled_)return {true,true,true,true};
        std::array<bool,4> result{true,false,false,false};
        for(const auto& p:people_)result[p.stool]=p.alive()&&p.seated();
        return result;
    }
    void initializeInventory(PrizeSession& inventory)const {
        if(!enabled_)return;
        for(const auto& p:people_)inventory.grantStarter(p.id.value);
    }
    bool loot(PrizeSession& inventory,Id id,std::uint64_t generation,
              PrizeSession::PlayerId recipient,glm::vec3 feet,PrizeSession::Location at,
              PrizeSession::InstanceId item,std::uint64_t revision)const {
        const auto* p=find(id);
        if(!enabled_ || !p || p->alive() || p->generation!=generation ||
           !std::isfinite(feet.x)||!std::isfinite(feet.y)||!std::isfinite(feet.z)||
           glm::distance(feet,p->feet)>1.25f) return false;
        return inventory.transferOwned(p->id.value,recipient,at,item,revision);
    }
    // Local interaction only: the visible corpse torso and player feet must
    // both be in range. Reuse the existing world pickup occlusion predicate.
    std::optional<LootCandidate> aimLoot(const PrizeSession& inventory,glm::vec3 feet,
        glm::vec3 eye,glm::vec3 forward,const std::function<std::optional<glm::vec3>(unsigned)>& torso,
        const std::function<bool(glm::vec3,glm::vec3)>& clear)const {
        const auto finite=[](glm::vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);};
        if(!enabled_ || !finite(feet)||!finite(eye)||!finite(forward)||glm::length(forward)<.01f)return {};
        forward=glm::normalize(forward);
        std::optional<LootCandidate> closest;float front=3.f;
        for(const auto& p:people_) {
            if(p.alive()||glm::distance(feet,p.feet)>1.25f)continue;
            const auto center=torso(p.stool);
            if(!center || !finite(*center) || !clear(eye,*center))continue;
            const InteractionBounds volume{*center,{.34f,.22f,.34f}};
            const auto hit=volume.hit(eye,forward,front);
            if(!hit || *hit>=front)continue;
            for(auto region:{PrizeSession::Region::Hotbar,PrizeSession::Region::Backpack}) {
                const auto count=region==PrizeSession::Region::Hotbar?PrizeSession::slotCount:PrizeSession::backpackCount;
                for(std::size_t i=0;i<count;++i) {
                    const PrizeSession::Location at{region,i};
                    if(auto item=inventory.describe(p.id.value,at)){closest=LootCandidate{p.id,p.generation,at,*item};front=*hit;break;}
                }
                if(front==*hit)break;
            }
        }
        return closest;
    }
    bool allSeated()const{
        return enabled_&&std::all_of(people_.begin(),people_.end(),[](const Patron& p){return p.seated();});
    }
    bool mayDeal()const{
        if(!enabled_)return true;
        // Dead patrons do not reserve seats. Keep existing wait-for-approach
        // behavior for surviving patrons; at least one must be seated.
        unsigned seated=0;
        for(const auto& p:people_)if(p.alive()){if(!p.seated())return false;++seated;}
        return seated>0;
    }
    void tick(float dt,bool humanSeated,bool handActive) {
        if(!enabled_)return;
        dt=std::clamp(dt,0.f,.10f);
        for(auto& p:people_) {
            p.timer=std::max(0.f,p.timer-dt);
            if(!p.alive()) {
                if(p.timer<=0.f) {
                    p.phase=Phase::Away;p.feet=p.away;p.yaw=p.chairYaw;p.timer=.5f;
                    p.vitals.respawn();++p.generation;
                }
                continue;
            }
            if(p.phase==Phase::Away&&(p.timer<=0.f||(humanSeated&&!p.retryDelay))) {
                if(!startRoute(p,p.approach,Phase::Approaching)){p.timer=2.f;p.retryDelay=true;}
            } else if(p.phase==Phase::Waiting) {
                // A live hand retains its assigned stool even if the human
                // stands up. Never stand mid-hand or manufacture a settlement.
                if(humanSeated||handActive)p.timer=18.f+4.f*float(p.stool);
                else if(p.timer<=0.f) {
                    p.feet=p.approach;
                    const auto goal=(excursion_&&p.stool==1)?*excursion_:p.away;
                    if(!startRoute(p,goal,Phase::Leaving)&&!startRoute(p,p.away,Phase::Leaving)) {
                        p.feet=p.seat;p.timer=2.f;
                    }
                }
            }
            if(humanSeated&&p.phase==Phase::Leaving&&p.timer<=0.f) {if(!startRoute(p,p.approach,Phase::Approaching))p.timer=2.f;}
            if(p.walking())move(p,dt);
        }
    }
};
// Existing solo opponent policy, shared with future authoritative patrons.
// It inspects only its acting stool's hole cards and the public board.
struct Decision {Action action{};int raiseTo{};};
inline Decision decide(const Holdem& game,int stool,unsigned luck) {
    const auto& p=game.players[stool];
    const auto a=p.hole[0],b=p.hole[1];
    bool strong=a.rank==b.rank||(a.rank>=12&&b.rank>=12);
    for(unsigned k=0;k<game.boardCount;++k)
        if(game.board[k].rank==a.rank||game.board[k].rank==b.rank)strong=true;
    const int call=game.toCall();
    if(strong&&luck<25&&game.canRaise()&&call<game.pot()+10)
        return {Action::Raise,std::min(game.minRaiseTo(),p.bet+p.stack)};
    if(call>15&&!strong&&luck<59)return {Action::Fold,0};
    return {call?Action::Call:Action::Check,0};
}
}
