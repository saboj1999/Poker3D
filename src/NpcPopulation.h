#pragma once
#include "NpcActivities.h"
#include "NpcWalletRegistry.h"
#include <tuple>

namespace Poker3D::NpcPopulation {
// Host-only population scheduler. Actual game adapters own claim/settle;
// reservations here are soft planning holds, not table or wallet authority.
struct Config {
    unsigned population=10,pathsPerTick=2,poseBudgetPerPeer=4;
    float speed=1.45f,nearDistance=20.f,farDistance=60.f;
    static constexpr unsigned maxPopulation=12; // 16 ActorWorld slots minus 4 humans
    bool valid()const{return population<=maxPopulation&&pathsPerTick>=1&&pathsPerTick<=4&&
        poseBudgetPerPeer>=1&&poseBudgetPerPeer<=maxPopulation&&std::isfinite(speed)&&speed>0.f&&speed<=3.f&&
        std::isfinite(nearDistance)&&nearDistance>=1.f&&std::isfinite(farDistance)&&farDistance>nearDistance;}
};
struct Seat {NpcWallet::Venue venue{};unsigned table{},stool{};bool operator==(const Seat&)const=default;};
struct Goal {Seat seat;glm::vec3 approach;};
enum class Phase:std::uint8_t {Idle,Walking,Seated,Dead};
struct Actor {
    NpcWallet::Key who;std::uint64_t inventoryOwner{};glm::vec3 feet{};float yaw{},retry{},seatedFor{};
    Phase phase=Phase::Idle;std::optional<Goal> goal;NpcActivities::Path route;std::size_t next{};
    unsigned choices{};std::uint32_t revision=1;
};
struct Adapter {
    NpcActivities::Navigate route;
    std::function<bool(glm::vec3,glm::vec3)> step;
    std::function<bool(NpcWallet::Key,Seat)> available;
    std::function<bool(NpcWallet::Key,Seat,glm::vec3)> claim;
    std::function<bool(NpcWallet::Key,Seat)> settled;
    std::function<bool(NpcWallet::Key,Seat)> release;
    std::function<bool(NpcWallet::Key)> suspend;
};
struct Pose {NpcWallet::Key who;glm::vec3 feet;float yaw;Phase phase;std::optional<Seat> seat;std::uint32_t revision;};
class Roster {
    Config cfg_;NpcWallet::Registry& wallets_;Adapter service_;std::vector<Actor> actors_;
    std::vector<Goal> goals_;std::size_t cursor_{};
    static bool finite(glm::vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
    Actor* find(NpcWallet::Key who){for(auto& a:actors_)if(a.who==who)return &a;return nullptr;}
    bool reserved(Seat seat,const Actor& a)const{for(const auto& other:actors_)if(other.who!=a.who&&other.goal&&other.goal->seat==seat)return true;return false;}
    void idle(Actor& a){a.phase=Phase::Idle;a.goal.reset();a.route.clear();a.next=0;a.retry=.5f+float(a.who.id%5)*.2f;++a.revision;}
    bool plan(Actor& a){
        if(goals_.empty()||!wallets_.available(a.who))return false;
        const auto offset=(std::size_t(a.who.id)+a.choices++)%goals_.size();
        // At most one expensive route per planning slot. A failed route is
        // retried on a different deterministic goal in a future tick.
        for(std::size_t j=0;j<goals_.size();++j){const auto& g=goals_[(offset+j)%goals_.size()];
            if(reserved(g.seat,a)||!service_.available(a.who,g.seat))continue;
            auto p=service_.route(a.feet,g.approach);
            if(!p||p->empty()||p->size()>4096||!finite(p->back())||glm::distance(p->back(),g.approach)>.01f)return false;
            float total=0.f;auto last=a.feet;for(auto v:*p){if(!finite(v))return false;total+=glm::distance(last,v);last=v;}
            if(!std::isfinite(total)||total>cfg_.speed*90.f)return false;
            a.goal=g;a.route=std::move(*p);a.next=0;a.phase=Phase::Walking;++a.revision;return true;
        }
        return false;
    }
    void walk(Actor& a,float dt){
        if(!a.goal||!service_.available(a.who,a.goal->seat)){idle(a);return;}
        float left=dt*cfg_.speed;
        while(left>0.f&&a.next<a.route.size()){
            auto delta=a.route[a.next]-a.feet;const float d=glm::length(delta);
            const auto next=d>left?a.feet+delta*(left/d):a.route[a.next];
            if(!service_.step(a.feet,next)){idle(a);return;}
            if(d>.001f)a.yaw=std::atan2(delta.x,delta.z);
            a.feet=next;++a.revision;
            if(d>left)return;
            ++a.next;left-=d;
        }
        if(a.next!=a.route.size())return;
        if(!service_.claim(a.who,a.goal->seat,a.feet)){idle(a);return;}
        a.phase=Phase::Seated;a.seatedFor=0.f;a.route.clear();++a.revision;
    }
public:
    Roster(Config cfg,NpcWallet::Registry& wallet,Adapter adapter):cfg_(cfg),wallets_(wallet),service_(std::move(adapter)){}
    bool configure(std::span<const Goal> goals,std::span<const glm::vec3> spawns,int initial=1000){
        if(!actors_.empty()||!cfg_.valid()||spawns.size()!=cfg_.population||goals.size()>128||
           !service_.route||!service_.step||!service_.available||!service_.claim||!service_.settled||!service_.release||!service_.suspend||initial<0||initial>sharedChipLimit)return false;
        for(std::size_t i=0;i<goals.size();++i){if(!finite(goals[i].approach)||goals[i].seat.venue>NpcWallet::Venue::Bar||goals[i].seat.stool>63)return false;
            for(std::size_t j=0;j<i;++j)if(goals[i].seat==goals[j].seat)return false;}
        for(unsigned i=0;i<cfg_.population;++i){if(!finite(spawns[i])||wallets_.containsId(101+i))return false;
            for(unsigned j=0;j<i;++j)if(glm::distance(spawns[i],spawns[j])<.45f)return false;}
        goals_.assign(goals.begin(),goals.end());
        for(unsigned i=0;i<cfg_.population;++i){NpcWallet::Key who{101+i,1};if(!wallets_.ensure(who,initial))return false;
            Actor a{};a.who=who;a.inventoryOwner=UINT64_MAX-who.id;a.feet=spawns[i];a.retry=.15f*float(i);actors_.push_back(std::move(a));}
        return true;
    }
    const auto& actors()const{return actors_;}
    void tick(float dt){if(!std::isfinite(dt)||dt<=0.f||actors_.empty())return;dt=std::min(dt,.1f);
        for(auto& a:actors_){if(a.phase==Phase::Walking)walk(a,dt);
            else if(a.phase==Phase::Seated){a.seatedFor+=dt;if(a.seatedFor>=5.f&&a.goal&&service_.settled(a.who,a.goal->seat)&&service_.release(a.who,a.goal->seat))idle(a);}
            else if(a.phase==Phase::Idle)a.retry=std::max(0.f,a.retry-dt);}
        unsigned budget=cfg_.pathsPerTick;for(std::size_t i=0;i<actors_.size()&&budget;++i){auto& a=actors_[cursor_++%actors_.size()];
            if(a.phase!=Phase::Idle||a.retry>0.f)continue;--budget;if(!plan(a))a.retry=1.f;}
    }
    bool suspend(NpcWallet::Key who){auto* a=find(who);if(!a||a->phase==Phase::Dead||!service_.suspend(who))return false;
        a->phase=Phase::Dead;a->goal.reset();a->route.clear();a->next=0;++a->revision;return true;}
    bool renew(NpcWallet::Key prior,NpcWallet::Key next,glm::vec3 feet){auto* a=find(prior);if(!a||a->phase!=Phase::Dead||!finite(feet)||
        !service_.step(feet,feet)||!wallets_.renew(prior,next))return false;
        a->who=next;a->feet=feet;idle(*a);return true;}
    // Per-peer publication: near actors get priority, then oldest unsent,
    // then ID. Keep a slow far heartbeat; no human slot IDs are generated.
    struct PeerCursor {std::array<float,Config::maxPopulation> last{};std::array<std::uint32_t,Config::maxPopulation> rev{},gen{};
        PeerCursor(){last.fill(-1000.f);}};
    std::vector<Pose> collect(glm::vec3 viewer,float now,PeerCursor& cursor)const{
        if(!finite(viewer)||!std::isfinite(now))return {};
        struct Candidate{std::size_t i;float age;bool lifecycle;};std::vector<Candidate> due;
        for(std::size_t i=0;i<actors_.size();++i){const auto& a=actors_[i];const float d=glm::distance(viewer,a.feet),age=now-cursor.last[i];
            const bool lifecycle=cursor.rev[i]==0||cursor.gen[i]!=a.who.generation||(a.phase==Phase::Dead&&cursor.rev[i]!=a.revision);
            const float interval=d<=cfg_.nearDistance?.10f:d<=cfg_.farDistance?.5f:2.f;
            if(lifecycle||age>=interval)due.push_back({i,age,lifecycle});}
        std::sort(due.begin(),due.end(),[](auto a,auto b){return std::tuple{!a.lifecycle,-a.age,a.i}<std::tuple{!b.lifecycle,-b.age,b.i};});
        std::vector<Pose> out;for(auto c:due){if(out.size()>=cfg_.poseBudgetPerPeer)break;const auto& a=actors_[c.i];
            cursor.last[c.i]=now;cursor.rev[c.i]=a.revision;cursor.gen[c.i]=a.who.generation;out.push_back({a.who,a.feet,a.yaw,a.phase,a.phase==Phase::Seated&&a.goal?std::optional<Seat>(a.goal->seat):std::nullopt,a.revision});}
        return out;
    }
};
// Shared mesh/rig identity is a constant; only transform, animation phase and
// gray tint vary per actor. Consumers must reuse resources, not clone meshes.
// Read-only consumer keyed by full actor address; the actual negotiated wire
// layer must authenticate the host before passing a frame to this adapter.
class Replica {
    std::array<std::optional<Pose>,Config::maxPopulation> entries_{};
public:
    bool observe(const Pose& p,bool authenticatedHost){
        if(!authenticatedHost||p.who.id<101||p.who.id>=101+Config::maxPopulation||!p.who.generation||!p.revision||
           !std::isfinite(p.feet.x)||!std::isfinite(p.feet.y)||!std::isfinite(p.feet.z)||!std::isfinite(p.yaw)||
           p.phase>Phase::Dead||bool(p.seat)!=(p.phase==Phase::Seated)||
           (p.seat&&(p.seat->venue>NpcWallet::Venue::Bar||p.seat->stool>63)))return false;
        auto& cell=entries_[p.who.id-101];
        if(cell&&(p.who.generation<cell->who.generation||(p.who.generation==cell->who.generation&&(p.revision<=cell->revision||(cell->phase==Phase::Dead&&p.phase!=Phase::Dead)))))return false;
        if(p.seat)for(const auto& other:entries_)if(other&&other->who.id!=p.who.id&&other->seat==p.seat)return false;
        cell=p;return true;
    }
    const auto& entries()const{return entries_;}
    // Renderer consumes only visible per-instance poses. Mesh/rig handles
    // remain shared; the caller may further cull against camera frustum.
    std::vector<Pose> visible(glm::vec3 camera,float maxDistance)const{
        std::vector<Pose> out;
        if(!std::isfinite(camera.x)||!std::isfinite(camera.y)||!std::isfinite(camera.z)||!std::isfinite(maxDistance)||maxDistance<=0.f)return out;
        for(const auto& p:entries_)if(p&&glm::distance(camera,p->feet)<=maxDistance)out.push_back(*p);
        return out;
    }
    void clear(){entries_={};}
};
inline constexpr unsigned sharedAvatarRig=1;
inline float grayTint(unsigned id){return .35f+.05f*float(id%10);}
}
