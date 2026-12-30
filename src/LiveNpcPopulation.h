#pragma once
#include "NpcPopulation.h"
#include "CasinoGameplayLayout.h"
#include "MixedPokerWire.h"
#include "RoomActorCollection.h"
#include <charconv>

namespace Poker3D::NpcPopulation {
// Experimental additional patrons: fully host-driven walking, separate room
// ledgers and life state. Registered game admission, not the visual roster,
// owns seating and escrow; no parallel game outcomes are invented.
inline constexpr std::array<unsigned,8> roamingIds{102,104,105,106,107,108,109,110};
inline bool roamingId(unsigned id){return std::find(roamingIds.begin(),roamingIds.end(),id)!=roamingIds.end();}
inline unsigned configuredCount(const char* text){if(!text)return 10;unsigned count{};const auto end=text+std::char_traits<char>::length(text);
    const auto r=std::from_chars(text,end,count);return r.ec==std::errc{}&&r.ptr==end&&count>=2&&count<=10?count:10;}
class LiveRoam {
    struct Walker {Actor actor;glm::vec3 a{},b{};bool nextB=true,sawRound=false,wasBusy=false;std::optional<unsigned> gameTarget,lastVenue;unsigned rounds{};float idleAtTable{},stalled{},socialCooldown{},greetFor{},animation{},gameCooldown{};PlayerVitals vitals;std::uint64_t healthRevision{},lifeRevision=1;float corpseTimer{};std::function<bool(NpcWallet::Key,NpcWallet::Key)> resumeLife;};
public:
    struct GamePort {
        glm::vec3 approach{},anchor{},center{};
        std::function<bool(NpcWallet::Key)> available;
        std::function<bool(NpcWallet::Key,glm::vec3)> claim;
        std::function<bool(NpcWallet::Key)> busy,release;
        unsigned table=MixedPoker::Wire::baccaratSeatTable,stool=2;
        std::function<bool(NpcWallet::Key)> suspend;
        std::function<bool(NpcWallet::Key,NpcWallet::Key)> resume;
        std::function<bool()> company; // actual human presence, not hidden card state
    };
private:
    std::vector<GamePort> games_;std::map<unsigned,float> venueRetry_;std::size_t gameCursor_{},venueCursor_{};
    const GamePort* port(unsigned table)const{for(const auto& g:games_)if(g.table==table)return &g;return nullptr;}
    const GamePort* port(const Walker& w)const{return w.gameTarget?port(*w.gameTarget):nullptr;}
    void releasePlan(Walker& w,float retry){if(w.gameTarget){venueRetry_[*w.gameTarget]=retry;w.lastVenue=w.gameTarget;w.gameCooldown=3.f+float(w.actor.who.id%5)*.5f;}w.gameTarget.reset();w.sawRound=w.wasBusy=false;w.rounds=0;w.idleAtTable=w.stalled=0.f;}
    std::vector<Walker> walkers_;
    NpcActivities::Navigate route_;std::function<bool(glm::vec3,glm::vec3)> step_;std::function<bool(glm::vec3)> clear_;std::size_t cursor_{};
    std::function<bool(NpcWallet::Key,NpcWallet::Key)> renew_;
    NpcWallet::Registry* wallets_{};PrizeSession* inventory_{};std::uint64_t room_{};
    struct Seen{std::uint32_t generation{},sequence{};};std::array<Seen,Net::capacity> seen_{};
    Walker* find(MixedPoker::Identity who){for(auto& w:walkers_)if(who==MixedPoker::Identity::npc(w.actor.who.id,w.actor.who.generation))return &w;return nullptr;}
    const Walker* find(MixedPoker::Identity who)const{for(const auto& w:walkers_)if(who==MixedPoker::Identity::npc(w.actor.who.id,w.actor.who.generation))return &w;return nullptr;}
    static MixedPoker::Identity identity(const Walker& w){return MixedPoker::Identity::npc(w.actor.who.id,w.actor.who.generation);}
    OnlineNpcLife::PublicState state(const Walker& w)const{return {room_,w.lifeRevision,identity(w),w.vitals.health(),w.actor.feet,w.actor.phase!=Phase::Dead};}
    OnlineNpcLife::LootOffer offer(const Walker& w)const{
        OnlineNpcLife::LootOffer result{room_,w.lifeRevision,identity(w)};
        if(!inventory_||w.actor.phase!=Phase::Dead)return result;
        for(auto region:{PrizeSession::Region::Hotbar,PrizeSession::Region::Backpack}){
            const auto count=region==PrizeSession::Region::Hotbar?PrizeSession::slotCount:PrizeSession::backpackCount;
            for(std::size_t i=0;i<count;++i){
                const PrizeSession::Location at{region,i};
                if(const auto item=inventory_->describe(w.actor.inventoryOwner,at)){
                    result.at=at;result.item=item->id;result.itemRevision=item->revision;result.kind=PrizeCatalog::kind(item->sku);return result;
                }
            }
        }
        return result;
    }
    static constexpr glm::vec3 origin=CasinoGameplayLayout::shellOrigin;
public:
    bool configure(unsigned count,NpcWallet::Registry& accounts,NpcActivities::Navigate route,
        const std::function<bool(glm::vec3)>& clear,std::function<bool(glm::vec3,glm::vec3)> step,glm::vec3 reservedRest){
        if(!walkers_.empty()||count>roamingIds.size()||!route||!clear||!step)return false;
        route_=std::move(route);step_=std::move(step);clear_=clear;wallets_=&accounts;
        const std::array<glm::vec3,8> centers{{origin+glm::vec3{0,0,15.3f},origin+glm::vec3{36.6f,0,-19},
            origin+glm::vec3{-36,5.44f,-19},origin+glm::vec3{36,5.44f,-19},CasinoGameplayLayout::cardTableOrigin(0,1)+glm::vec3{0,0,4.f},
            origin+glm::vec3{26,0,6},origin+glm::vec3{0,0,-25},CasinoGameplayLayout::pokerOrigins[1]+glm::vec3{0,0,4.f}}};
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
        if(port.table!=1&&port.table!=MixedPoker::Wire::baccaratSeatTable)return false;
        if(std::any_of(games_.begin(),games_.end(),[&](const auto& g){return g.table==port.table;}))return false;
        venueRetry_[port.table]=0.f;games_.push_back(std::move(port));return true;}
    bool disableGame(unsigned table){if(gameActor(table))return false;const auto n=games_.size();std::erase_if(games_,[&](const auto& p){return p.table==table;});venueRetry_.erase(table);return games_.size()!=n;}
    std::optional<unsigned> gameActor(unsigned table)const{for(const auto& w:walkers_)if(w.gameTarget==table)return w.actor.who.id;return{};}
    std::optional<unsigned> gameActor()const{for(const auto& w:walkers_)if(w.gameTarget)return w.actor.who.id;return{};}
    void setGenerationRenewal(std::function<bool(NpcWallet::Key,NpcWallet::Key)> renew){renew_=std::move(renew);}
    bool attachLife(PrizeSession& inventory,std::uint64_t room){
        if(!room||inventory_||!wallets_)return false;
        inventory_=&inventory;room_=room;
        for(const auto& w:walkers_)inventory_->grantStarter(w.actor.inventoryOwner);
        return true;
    }
    std::vector<OnlineNpcLife::PublicState> states()const{
        std::vector<OnlineNpcLife::PublicState> out;if(room_)for(const auto& w:walkers_)out.push_back(state(w));return out;
    }
    std::optional<OnlineNpcLife::LootOffer> offer(MixedPoker::Identity who)const{
        const auto* w=find(who);return w&&room_?std::optional<OnlineNpcLife::LootOffer>(offer(*w)):std::nullopt;
    }
    std::uint64_t nextHealthRevision(MixedPoker::Identity who)const{const auto* w=find(who);return w?w->healthRevision+1:0;}
    bool registerActors(ActorWorld::Registry& registry)const{
        for(const auto& w:walkers_){
            const auto& a=w.actor;const bool alive=a.phase!=Phase::Dead;
            if(!registry.add({OnlineNpcLife::address(identity(w)),a.inventoryOwner,w.healthRevision,
                ActorWorld::Authority::LocalRoom,ActorWorld::Scene::Interior,a.feet,
                PlayerColliderDebug::sample(alive,a.feet,0.f,a.phase==Phase::Seated,false),alive}))return false;
        }
        return true;
    }
    std::vector<RoomActors::Entry> actorEntries()const {
        std::vector<RoomActors::Entry> out;
        if(!inventory_||!room_)return out;
        ActorWorld::Registry registry;if(!registerActors(registry))return out;
        const auto frames=all();
        for(const auto& current:registry.snapshots())if(current){
            const auto& actor=*current;
            Net::Pose pose{actor.feet.x,actor.feet.y,actor.feet.z,0,0,0,false};
            pose.scene=Net::PoseScene::Interior;
            if(actor.alive){
                const auto id=MixedPoker::Identity::npc(unsigned(actor.address.id),unsigned(actor.address.generation));
                const auto frame=std::find_if(frames.begin(),frames.end(),[&](const auto& f){return f.npc==id;});
                if(frame==frames.end())continue;
                pose=frame->pose;
            }
            out.push_back({actor,pose,{}});
        }
        return out;
    }
    ActorHealth::Result health(const ActorHealth::Event& event){
        using R=ActorHealth::Result;
        if(!inventory_||!room_||event.actor.domain!=ActorHealth::Domain::RoomPatron)return R::Rejected;
        ActorWorld::Registry registry;if(!registerActors(registry))return R::Rejected;
        return registry.route(event,[&](const ActorHealth::Event& current){
            auto* w=find(MixedPoker::Identity::npc(unsigned(current.actor.id),unsigned(current.actor.generation)));
            if(!w)return R::Rejected;
            // An admitted venue removes physical/action rights before committing
            // death. Its existing settlement owns the exact old-generation lease.
            if(current.health==0.f)if(const auto lease=wallets_->active(w->actor.who)){
                const auto table=lease->venue==NpcWallet::Venue::Poker2?1u:
                    lease->venue==NpcWallet::Venue::Baccarat2?MixedPoker::Wire::baccaratSeatTable:0u;
                const auto* game=port(*w);
                if(!table||!game||game->table!=table||w->actor.phase!=Phase::Seated||!game->suspend||!game->suspend(w->actor.who))return R::Rejected;
                w->resumeLife=game->resume;
            }
            w->vitals.syncHealth(current.health);w->healthRevision=current.revision;++w->lifeRevision;
            if(current.health>0.f)return R::Updated;
            auto& a=w->actor;releasePlan(*w,1.f);w->greetFor=0.f;a.phase=Phase::Dead;a.goal.reset();a.route.clear();a.next=0;++a.revision;
            w->corpseTimer=20.f;inventory_->unequip(a.inventoryOwner);return R::Died;
        });
    }
    template<class Resolve,class Clear>
    bool loot(MixedPoker::Identity authenticated,const OnlineNpcLife::LootIntent& intent,Resolve&& resolve,Clear&& clear){
        if(!inventory_||!room_||intent.room!=room_||!intent.sequence||
           authenticated.kind!=MixedPoker::Kind::Human||!authenticated)return false;
        const auto person=resolve(authenticated);if(!person||!person->owner)return false;
        auto& seen=seen_[authenticated.id];
        if(authenticated.generation<seen.generation)return false;
        if(seen.generation!=authenticated.generation)seen={authenticated.generation,0};
        if(intent.sequence<=seen.sequence)return false;seen.sequence=intent.sequence;
        auto* w=find(intent.corpse);
        if(!w||w->actor.phase!=Phase::Dead||person->owner==w->actor.inventoryOwner||
           !OnlineNpcLife::finite(person->feet)||glm::distance(person->feet,w->actor.feet)>1.25f||!clear(person->feet,w->actor.feet))return false;
        if(!inventory_->transferOwned(w->actor.inventoryOwner,person->owner,intent.at,intent.item,intent.itemRevision))return false;
        ++w->lifeRevision;return true;
    }
    using Nearby=std::function<std::optional<glm::vec3>(glm::vec3)>;
    void tick(float dt,const std::function<bool(glm::vec3)>& occupied={},const Nearby& nearby={}){
        if(!std::isfinite(dt)||dt<=0.f||walkers_.empty())return;dt=std::min(dt,.1f);
        for(auto& [table,retry]:venueRetry_){(void)table;retry=std::max(0.f,retry-dt);}
        for(auto& w:walkers_){auto& a=w.actor;
            w.gameCooldown=std::max(0.f,w.gameCooldown-dt);w.socialCooldown=std::max(0.f,w.socialCooldown-dt);w.greetFor=std::max(0.f,w.greetFor-dt);
            if(a.phase==Phase::Dead){
                w.corpseTimer=std::max(0.f,w.corpseTimer-dt);
                if(w.corpseTimer<=0.f&&inventory_&&a.who.generation!=UINT32_MAX){
                    const auto spawn=w.a;bool blocked=occupied&&occupied(spawn);
                    for(const auto& other:walkers_)if(other.actor.who!=a.who)blocked|=glm::distance(spawn,other.actor.feet)<.8f;
                    const NpcWallet::Key next{a.who.id,a.who.generation+1};
                    if(!blocked&&clear_(spawn)&&(w.resumeLife?w.resumeLife(a.who,next):renew_?renew_(a.who,next):wallets_->renew(a.who,next))){
                        a.who=next;a.feet=spawn;a.phase=Phase::Idle;a.retry=.5f;a.route.clear();a.next=0;a.revision=1;
                        w.resumeLife={};w.vitals.respawn();w.healthRevision=0;++w.lifeRevision;w.nextB=true;
                    }
                }
                continue;
            }
            const auto* game=port(w);
            if(a.phase==Phase::Seated&&game){
                const bool busy=game->busy(a.who);a.seatedFor+=dt;
                if(busy){w.sawRound=w.wasBusy=true;w.idleAtTable=0.f;}
                else{if(w.wasBusy){++w.rounds;w.wasBusy=false;}w.idleAtTable+=dt;}
                const bool company=game->company&&game->company();
                // Keep company for two to four completed hands, not one blink.
                // An empty table is abandoned after a bounded patient dwell.
                // A busy/settling account is never removed or moved by planning.
                const unsigned target=2u+a.who.id%3u;
                const bool done=company?(w.rounds>=target||w.idleAtTable>=40.f):w.idleAtTable>=(w.sawRound?8.f:25.f+float(a.who.id%5)*3.f);
                if(!busy&&done&&step_(game->approach,game->approach)&&game->release(a.who)){
                    a.feet=game->approach;a.phase=Phase::Idle;a.retry=2.f+float(a.who.id%4)*.7f;releasePlan(w,.8f);++a.revision;
                }continue;
            }
            if(a.phase!=Phase::Walking){
                a.retry=std::max(0.f,a.retry-dt);
                // Small nonverbal interaction: face a nearby real visitor and
                // pause briefly. No fake conversation, seat or wallet request.
                if(a.phase==Phase::Idle&&!w.gameTarget&&nearby&&w.socialCooldown<=0.f){
                    if(auto p=nearby(a.feet);p&&glm::distance(*p,a.feet)>.15f&&glm::distance(*p,a.feet)<2.f&&std::abs(p->y-a.feet.y)<.35f){
                        const auto d=*p-a.feet;a.yaw=std::atan2(d.x,d.z);w.greetFor=1.35f+float(a.who.id%3)*.3f;w.socialCooldown=15.f+float(a.who.id%5);++a.revision;
                    }
                }continue;
            }
            float left=dt*1.45f;bool moved=false;
            while(left>0.f&&a.next<a.route.size()){
                const auto delta=a.route[a.next]-a.feet;const float d=glm::length(delta);const auto p=d>left?a.feet+delta*(left/d):a.route[a.next];
                if(!step_(a.feet,p)){a.phase=Phase::Idle;a.retry=2.f;a.route.clear();releasePlan(w,1.f);++a.revision;break;}
                bool overlap=false;for(const auto& other:walkers_)if(other.actor.who!=a.who&&other.actor.phase!=Phase::Dead)overlap|=glm::distance(other.actor.feet,p)<.45f;
                if(overlap)break;
                if(d>.001f){a.yaw=std::atan2(delta.x,delta.z);moved=true;}
                a.feet=p;++a.revision;if(d>left)break;left-=d;++a.next;
            }
            if(moved)w.animation=std::fmod(w.animation+dt*1.5f,1.f);
            if(a.phase==Phase::Walking&&a.next<a.route.size()){
                w.stalled=moved?0.f:w.stalled+dt;
                if(w.stalled>=3.f){a.phase=Phase::Idle;a.retry=1.f+float(a.who.id%5)*.6f;a.route.clear();if(!w.gameTarget)w.nextB=!w.nextB;releasePlan(w,.8f);++a.revision;}
            }
            if(a.phase==Phase::Walking&&a.next==a.route.size()){
                if(game&&w.gameTarget&&game->available(a.who)&&game->claim(a.who,a.feet)){
                    a.phase=Phase::Seated;a.feet=game->anchor;a.seatedFor=0.f;w.sawRound=w.wasBusy=false;w.rounds=0;w.idleAtTable=w.stalled=0.f;
                    const auto towards=game->center-a.feet;a.yaw=std::atan2(towards.x,towards.z);
                }else{a.phase=Phase::Idle;a.retry=2.f+float(a.who.id%5)*.5f;
                    if(w.gameTarget)releasePlan(w,.8f);else w.nextB=!w.nextB;
                }a.route.clear();++a.revision;
            }
        }
        unsigned budget=2;
        // One outstanding route/seat per actual venue, not one global NPC.
        // Prioritize occupied tables; choose a nearby eligible candidate with
        // rotating tie order and disfavor its last venue to keep faces changing.
        if(!games_.empty()){
            std::vector<const GamePort*> order;for(unsigned k=0;k<games_.size();++k)order.push_back(&games_[(venueCursor_+k)%games_.size()]);
            ++venueCursor_;std::stable_sort(order.begin(),order.end(),[](auto a,auto b){return bool(a->company&&a->company())>bool(b->company&&b->company());});
            for(const auto* game:order){if(!budget||gameActor(game->table)||venueRetry_[game->table]>0.f)continue;
                struct Candidate{float distance;Walker* walker;};std::vector<Candidate> candidates;
                for(std::size_t i=0;i<walkers_.size();++i){auto& w=walkers_[(gameCursor_+i)%walkers_.size()];auto& a=w.actor;
                    if(a.phase!=Phase::Idle||w.gameCooldown>0.f||w.greetFor>0.f||w.gameTarget||!game->available(a.who))continue;
                    const float cost=glm::distance(a.feet,game->approach)+(w.lastVenue==game->table?15.f:0.f);
                    candidates.push_back({cost,&w});}
                std::stable_sort(candidates.begin(),candidates.end(),[](auto a,auto b){return a.distance<b.distance;});
                bool planned=false;for(auto candidate:candidates){if(!budget)break;--budget;auto& w=*candidate.walker;auto& a=w.actor;
                    auto p=route_(a.feet,game->approach);if(!p||p->empty()||p->size()>4096||glm::distance(p->back(),game->approach)>.01f){w.gameCooldown=2.f;continue;}
                    a.route=std::move(*p);a.next=0;a.phase=Phase::Walking;w.gameTarget=game->table;w.stalled=0.f;++a.revision;++gameCursor_;planned=true;break;}
                if(!planned)venueRetry_[game->table]=.6f;
            }
        }
        for(std::size_t i=0;i<walkers_.size()&&budget;++i){auto& w=walkers_[cursor_++%walkers_.size()];auto& a=w.actor;
            if(a.phase!=Phase::Idle||a.retry>0.f||w.greetFor>0.f||w.gameTarget)continue;--budget;const auto goal=w.nextB?w.b:w.a;auto p=route_(a.feet,goal);
            if(!p||p->empty()||p->size()>4096||glm::distance(p->back(),goal)>.01f){a.retry=2.f;continue;}
            a.route=std::move(*p);a.next=0;a.phase=Phase::Walking;w.stalled=0.f;++a.revision;
        }
    }
    std::vector<MixedPoker::Wire::PoseFrame> all()const{
        std::vector<MixedPoker::Wire::PoseFrame> out;for(const auto& w:walkers_){const auto& a=w.actor;if(a.phase==Phase::Dead)continue;
            Net::Pose pose{a.feet.x,a.feet.y,a.feet.z,a.yaw,a.phase==Phase::Walking?w.animation:0.f,std::uint8_t(a.phase==Phase::Seated?Net::seatedPoseMotion:a.phase==Phase::Walking?1:0),true};pose.scene=Net::PoseScene::Interior;
            const auto* game=port(w);out.push_back({MixedPoker::Identity::npc(a.who.id,a.who.generation),a.revision,pose,a.phase==Phase::Seated&&game?game->table:2u,a.phase==Phase::Seated&&game?game->stool:4u});}return out;
    }
    struct PeerCursor{std::array<float,8> last{};std::array<std::uint32_t,8> generation{};std::array<bool,8> alive{};std::array<std::uint64_t,8> lifeRevision{};
        PeerCursor(){last.fill(-1000.f);}};
    struct Update {OnlineNpcLife::PublicState life;OnlineNpcLife::LootOffer offer;std::optional<MixedPoker::Wire::PoseFrame> pose;};
    std::vector<Update> collectUpdates(glm::vec3 viewer,float now,PeerCursor& cursor)const{
        auto frames=all();std::vector<std::pair<float,std::size_t>> due;
        for(std::size_t i=0;i<walkers_.size();++i){
            const auto& w=walkers_[i];const auto life=state(w);const auto age=now-cursor.last[i];
            const bool transition=cursor.generation[i]!=life.who.generation||cursor.alive[i]!=life.alive||
                (!life.alive&&cursor.lifeRevision[i]!=life.revision);
            const auto distance=glm::distance(viewer,life.feet);
            if(transition||age>=(distance<=20.f?.1f:distance<=60.f?.5f:2.f))due.push_back({transition?age+10000.f:age,i});
        }
        std::sort(due.begin(),due.end(),[](auto a,auto b){return a.first!=b.first?a.first>b.first:a.second<b.second;});
        std::vector<Update> out;for(auto [age,i]:due){(void)age;if(out.size()==4)break;
            const auto& w=walkers_[i];const auto life=state(w);
            std::optional<MixedPoker::Wire::PoseFrame> pose;
            for(const auto& f:frames)if(f.npc==life.who){pose=f;break;}
            out.push_back({life,offer(w),pose});cursor.last[i]=now;cursor.generation[i]=life.who.generation;cursor.alive[i]=life.alive;cursor.lifeRevision[i]=life.revision;
        }
        return out;
    }
    std::vector<MixedPoker::Wire::PoseFrame> collect(glm::vec3 viewer,float now,PeerCursor& cursor)const{
        std::vector<MixedPoker::Wire::PoseFrame> out;for(const auto& update:collectUpdates(viewer,now,cursor))if(update.pose)out.push_back(*update.pose);return out;
    }
};
// Separate actor-addressed typed message; no generic seat or life authority
// can be smuggled through this limited standing/walking visual channel.
class LiveReplica {
    std::map<unsigned,MixedPoker::Wire::PoseFrame> frames_;
    MixedPoker::Wire::BaccaratSeatReplica seat_;
    std::map<unsigned,OnlineNpcLife::Replica> lives_;
    std::map<unsigned,OnlineNpcLife::LootOffer> offers_;
    std::uint64_t room_{};
    MixedPoker::Identity pokerOwner_{};std::uint32_t pokerRevision_{};
public:
    void observePokerView(const MixedPoker::View& view){
        if(view.poker.revision<pokerRevision_)return;pokerRevision_=view.poker.revision;pokerOwner_={};
        for(unsigned i=0;i<view.participants.size();++i)if(view.physicalStools[i]==2&&view.participants[i].kind==MixedPoker::Kind::Npc&&roamingId(view.participants[i].id))pokerOwner_=view.participants[i];
        for(auto i=frames_.begin();i!=frames_.end();)if(i->second.table==1&&i->second.npc!=pokerOwner_)i=frames_.erase(i);else ++i;
    }
    bool receive(std::string_view b){MixedPoker::Wire::BaccaratSeatOwner owner;
        if(MixedPoker::Wire::decodeBaccaratSeatOwner(b,owner)){
            if(!seat_.observe(owner))return false;
            for(auto i=frames_.begin();i!=frames_.end();)if(i->second.table==MixedPoker::Wire::baccaratSeatTable&&!seat_.authorizes(i->second.npc))i=frames_.erase(i);else ++i;
            return true;
        }
        MixedPoker::Wire::PoseFrame f;OnlineNpcLife::PublicState life;OnlineNpcLife::LootOffer offer;
        if(MixedPoker::Wire::decodeLife(b,life)&&roamingId(life.who.id)){
            if(room_&&room_!=life.room)return false;room_=life.room;
            auto [it,inserted]=lives_.try_emplace(life.who.id,life.room,life.who.id);
            if(!it->second.accept(life))return false;
            offers_.erase(life.who.id);
            auto frame=frames_.find(life.who.id);
            if(!life.alive||(frame!=frames_.end()&&frame->second.npc!=life.who))frames_.erase(life.who.id);
            return true;
        }
        if(MixedPoker::Wire::decodeLootOffer(b,offer)&&roamingId(offer.corpse.id)){
            const auto it=lives_.find(offer.corpse.id);
            if(it==lives_.end()||!it->second.view()||it->second.view()->room!=offer.room||
               it->second.view()->who!=offer.corpse||it->second.view()->revision!=offer.revision)return false;
            offers_[offer.corpse.id]=offer;return true;
        }
        if(!MixedPoker::Wire::decodeRoamer(b,f)||(f.table==MixedPoker::Wire::baccaratSeatTable&&!seat_.authorizes(f.npc))||
            (f.table==1&&(f.npc!=pokerOwner_||glm::distance(glm::vec3(f.pose.x,f.pose.y,f.pose.z),PokerTableLayout{1,CasinoGameplayLayout::pokerOrigins[1]}.seat(2).anchor)>.06f)))return false;
        const auto lifeIt=lives_.find(f.npc.id);
        if(lifeIt==lives_.end()||!lifeIt->second.view()||!lifeIt->second.view()->alive||lifeIt->second.view()->who!=f.npc)return false;
        auto i=frames_.find(f.npc.id);if(i!=frames_.end()&&i->second.npc==f.npc&&i->second.sequence>=f.sequence)return false;
        frames_[f.npc.id]=f;return true;
    }
    const auto& all()const{return frames_;}
    const auto& lives()const{return lives_;}
    const auto& offers()const{return offers_;}
    bool seatedOwner(MixedPoker::Identity who)const{return seat_.authorizes(who);}
    bool pokerOwner(MixedPoker::Identity who)const{return who&&pokerOwner_==who;}
    void clear(){frames_.clear();lives_.clear();offers_.clear();room_=0;seat_={};pokerOwner_={};pokerRevision_=0;}
};
}
