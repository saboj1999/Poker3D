#pragma once
#include "NpcPopulation.h"
#include "CasinoGameplayLayout.h"
#include "MixedPokerWire.h"
#include <charconv>

namespace Poker3D::NpcPopulation {
// Experimental additional patrons: fully host-driven walking, separate room
// ledgers. The current actual table adapters accept only their designated
// NPF9 patron; these actors never claim phantom seats or invent play results.
inline constexpr std::array<unsigned,8> roamingIds{102,104,105,106,107,108,109,110};
inline bool roamingId(unsigned id){return std::find(roamingIds.begin(),roamingIds.end(),id)!=roamingIds.end();}
inline unsigned configuredCount(const char* text){if(!text)return 10;unsigned count{};const auto end=text+std::char_traits<char>::length(text);
    const auto r=std::from_chars(text,end,count);return r.ec==std::errc{}&&r.ptr==end&&count>=2&&count<=10?count:10;}
class LiveRoam {
    struct Walker {Actor actor;glm::vec3 a{},b{};bool nextB=true,gameTarget=false,sawRound=false;};
public:
    struct GamePort {
        glm::vec3 approach{},anchor{},center{};
        std::function<bool(NpcWallet::Key)> available;
        std::function<bool(NpcWallet::Key,glm::vec3)> claim;
        std::function<bool(NpcWallet::Key)> busy,release;
    };
private:
    std::vector<Walker> walkers_;
    std::optional<GamePort> game_;std::optional<unsigned> gameActor_;std::size_t gameCursor_{};float gameRetry_=0.f;
    NpcActivities::Navigate route_;std::function<bool(glm::vec3,glm::vec3)> step_;std::size_t cursor_{};
    static constexpr glm::vec3 origin=CasinoGameplayLayout::shellOrigin;
public:
    bool configure(unsigned count,NpcWallet::Registry& accounts,NpcActivities::Navigate route,
        const std::function<bool(glm::vec3)>& clear,std::function<bool(glm::vec3,glm::vec3)> step,glm::vec3 reservedRest){
        if(!walkers_.empty()||count>roamingIds.size()||!route||!clear||!step)return false;
        route_=std::move(route);step_=std::move(step);
        const std::array<glm::vec3,8> centers{{origin+glm::vec3{0,0,15.3f},origin+glm::vec3{36.6f,0,-19},
            origin+glm::vec3{-36,5.44f,-19},origin+glm::vec3{36,5.44f,-19},origin+glm::vec3{-36,0,3},
            origin+glm::vec3{26,0,6},origin+glm::vec3{0,0,-25},origin+glm::vec3{-22,0,-16}}};
        std::vector<Walker> next;
        for(unsigned i=0;i<count;++i)if(accounts.containsId(roamingIds[i]))return false;
        for(const auto center:centers){
            if(next.size()>=count)break;
            bool found=false;
            for(float x:{0.f,-1.5f,1.5f,-3.f,3.f,-4.5f,4.5f}){
                if(found)break;for(float z:{0.f,-1.5f,1.5f,-3.f,3.f}){
                    if(found)break;const auto a=center+glm::vec3{x,0,z};
                    if(!clear(a)||glm::distance(a,reservedRest)<1.5f)continue;
                    for(auto d:{glm::vec3{2.6f,0,0},glm::vec3{-2.6f,0,0},glm::vec3{0,0,2.6f},glm::vec3{0,0,-2.6f}}){
                        const auto b=a+d;if(!clear(b)||!step_(a,b)||glm::distance(b,reservedRest)<1.5f)continue;
                        bool overlap=false;for(const auto& w:next)for(auto p:{a,b})for(auto q:{w.a,w.b})overlap|=glm::distance(p,q)<3.f;
                        if(overlap)continue;
                        auto out=route_(a,b),back=route_(b,a);if(!out||!back||out->empty()||back->empty()||glm::distance(out->back(),b)>.01f||glm::distance(back->back(),a)>.01f)continue;
                        Walker w{};w.actor.who={roamingIds[next.size()],1};w.actor.inventoryOwner=UINT64_MAX-w.actor.who.id;w.actor.feet=w.a=a;w.b=b;w.actor.retry=.4f+float(next.size())*.3f;next.push_back(std::move(w));found=true;break;
                    }
                }
            }
        }
        if(next.size()!=count)return false; // no partial hidden enrollment
        for(auto& w:next)if(!accounts.ensure(w.actor.who,1000))return false;
        walkers_=std::move(next);return true;
    }
    unsigned size()const{return static_cast<unsigned>(walkers_.size());}
    bool enableGame(GamePort port){if(!port.available||!port.claim||!port.busy||!port.release||!step_||!step_(port.approach,port.approach))return false;
        game_=std::move(port);return true;}
    std::optional<unsigned> gameActor()const{return gameActor_;}
    void tick(float dt){if(!std::isfinite(dt)||dt<=0.f||walkers_.empty())return;dt=std::min(dt,.1f);
        gameRetry_=std::max(0.f,gameRetry_-dt);
        for(auto& w:walkers_){auto& a=w.actor;
            if(a.phase==Phase::Seated&&game_){
                const bool busy=game_->busy(a.who);if(busy)w.sawRound=true;a.seatedFor+=dt;
                if(!busy&&(w.sawRound||a.seatedFor>=15.f)&&step_(game_->approach,game_->approach)&&game_->release(a.who)){
                    a.feet=game_->approach;a.phase=Phase::Idle;a.retry=1.f;w.gameTarget=w.sawRound=false;gameActor_.reset();gameRetry_=1.f;++a.revision;
                }continue;
            }
            if(a.phase!=Phase::Walking){a.retry=std::max(0.f,a.retry-dt);continue;}
            float left=dt*1.45f;
            while(left>0.f&&a.next<a.route.size()){
                const auto delta=a.route[a.next]-a.feet;const float d=glm::length(delta);const auto p=d>left?a.feet+delta*(left/d):a.route[a.next];
                if(!step_(a.feet,p)){a.phase=Phase::Idle;a.retry=2.f;a.route.clear();if(w.gameTarget){w.gameTarget=false;gameActor_.reset();gameRetry_=1.f;}++a.revision;break;}
                bool overlap=false;for(const auto& other:walkers_)if(other.actor.who!=a.who)overlap|=glm::distance(other.actor.feet,p)<.45f;
                if(overlap)break;
                if(d>.001f)a.yaw=std::atan2(delta.x,delta.z);
                a.feet=p;++a.revision;if(d>left)break;left-=d;++a.next;
            }
            if(a.phase==Phase::Walking&&a.next==a.route.size()){
                if(w.gameTarget&&game_&&game_->claim(a.who,a.feet)){
                    a.phase=Phase::Seated;a.feet=game_->anchor;a.seatedFor=0.f;w.sawRound=false;
                    const auto towards=game_->center-a.feet;a.yaw=std::atan2(towards.x,towards.z);
                }else{a.phase=Phase::Idle;a.retry=2.f+float(a.who.id%5)*.5f;
                    if(w.gameTarget){w.gameTarget=false;gameActor_.reset();gameRetry_=1.f;}else w.nextB=!w.nextB;
                }a.route.clear();++a.revision;
            }
        }
        unsigned budget=2;
        // Rotate real candidates; never acquire a wallet/seat until arrival.
        if(game_&&!gameActor_&&gameRetry_<=0.f){
            for(std::size_t i=0;i<walkers_.size();++i){auto& w=walkers_[gameCursor_++%walkers_.size()];auto& a=w.actor;
                if(a.phase!=Phase::Idle||!game_->available(a.who))continue;
                --budget;auto p=route_(a.feet,game_->approach);
                if(p&&!p->empty()&&p->size()<=4096&&glm::distance(p->back(),game_->approach)<=.01f){
                    a.route=std::move(*p);a.next=0;a.phase=Phase::Walking;w.gameTarget=true;gameActor_=a.who.id;++a.revision;
                }else gameRetry_=1.f;break;
            }
        }
        for(std::size_t i=0;i<walkers_.size()&&budget;++i){auto& w=walkers_[cursor_++%walkers_.size()];auto& a=w.actor;
            if(a.phase!=Phase::Idle||a.retry>0.f)continue;--budget;const auto goal=w.nextB?w.b:w.a;auto p=route_(a.feet,goal);
            if(!p||p->empty()||p->size()>4096||glm::distance(p->back(),goal)>.01f){a.retry=2.f;continue;}
            a.route=std::move(*p);a.next=0;a.phase=Phase::Walking;++a.revision;
        }
    }
    std::vector<MixedPoker::Wire::PoseFrame> all()const{
        std::vector<MixedPoker::Wire::PoseFrame> out;for(const auto& w:walkers_){const auto& a=w.actor;
            Net::Pose pose{a.feet.x,a.feet.y,a.feet.z,a.yaw,0.f,std::uint8_t(a.phase==Phase::Seated?Net::seatedPoseMotion:a.phase==Phase::Walking?1:0),true};pose.scene=Net::PoseScene::Interior;
            out.push_back({MixedPoker::Identity::npc(a.who.id,a.who.generation),a.revision,pose,a.phase==Phase::Seated?MixedPoker::Wire::baccaratSeatTable:2u,a.phase==Phase::Seated?2u:4u});}return out;
    }
    struct PeerCursor{std::array<float,8> last{};PeerCursor(){last.fill(-1000.f);}};
    std::vector<MixedPoker::Wire::PoseFrame> collect(glm::vec3 viewer,float now,PeerCursor& cursor)const{
        auto frames=all();std::vector<std::pair<float,std::size_t>> due;
        for(std::size_t i=0;i<frames.size();++i){const auto& p=frames[i].pose;const auto d=glm::distance(viewer,glm::vec3(p.x,p.y,p.z));const auto age=now-cursor.last[i];
            if(age>=(d<=20.f?.1f:d<=60.f?.5f:2.f))due.push_back({age,i});}
        std::sort(due.begin(),due.end(),[](auto a,auto b){return a.first!=b.first?a.first>b.first:a.second<b.second;});
        std::vector<MixedPoker::Wire::PoseFrame> out;for(auto [age,i]:due){(void)age;if(out.size()==4)break;cursor.last[i]=now;out.push_back(frames[i]);}return out;
    }
};
// Separate actor-addressed typed message; no generic seat or life authority
// can be smuggled through this limited standing/walking visual channel.
class LiveReplica {
    std::map<unsigned,MixedPoker::Wire::PoseFrame> frames_;
    MixedPoker::Wire::BaccaratSeatReplica seat_;
public:
    bool receive(std::string_view b){MixedPoker::Wire::BaccaratSeatOwner owner;
        if(MixedPoker::Wire::decodeBaccaratSeatOwner(b,owner)){
            if(!seat_.observe(owner))return false;
            for(auto i=frames_.begin();i!=frames_.end();)if(i->second.table==MixedPoker::Wire::baccaratSeatTable&&!seat_.authorizes(i->second.npc))i=frames_.erase(i);else ++i;
            return true;
        }
        MixedPoker::Wire::PoseFrame f;if(!MixedPoker::Wire::decodeRoamer(b,f)||
            (f.table==MixedPoker::Wire::baccaratSeatTable&&!seat_.authorizes(f.npc)))return false;
        auto i=frames_.find(f.npc.id);if(i!=frames_.end()&&i->second.sequence>=f.sequence)return false;frames_[f.npc.id]=f;return true;}
    const auto& all()const{return frames_;}
    bool seatedOwner(MixedPoker::Identity who)const{return seat_.authorizes(who);}
    void clear(){frames_.clear();seat_={};}
};
}
