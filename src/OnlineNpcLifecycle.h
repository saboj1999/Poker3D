#pragma once
#include "MixedPokerAuthority.h"
#include "ActorWorldRegistry.h"
#include <limits>

namespace Poker3D::OnlineNpcLife {
namespace M=MixedPoker;
namespace AH=ActorHealth;
namespace AW=ActorWorld;
inline bool finite(glm::vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
inline AH::Address address(M::Identity patron){return {AH::Domain::RoomPatron,patron.id,patron.generation};}
struct PublicState {
    std::uint64_t room{},revision{};
    M::Identity who{};
    float health{};
    glm::vec3 feet{};
    bool alive{};
};
inline bool valid(const PublicState& s) {
    return s.room&&s.revision&&s.who.kind==M::Kind::Npc&&s.who&&finite(s.feet)&&
        std::isfinite(s.health)&&s.health>=0&&s.health<=PlayerVitals::maximum&&s.alive==(s.health>0);
}
// Guest presentation only; constructed after host session authentication.
// Never a host mutator and no inventory details are in the public view.
class Replica {
    std::uint64_t room_{};unsigned id_{};
    std::optional<PublicState> latest_;
public:
    Replica(std::uint64_t room,unsigned id):room_(room),id_(id){}
    bool accept(PublicState s) {
        if(!valid(s)||s.room!=room_||s.who.id!=id_)return false;
        if(latest_ && (s.revision<=latest_->revision || s.who.generation<latest_->who.generation ||
                       (s.who==latest_->who && !latest_->alive && s.alive)))return false;
        latest_=s;return true;
    }
    const auto& view()const{return latest_;}
};
struct LootOffer {
    std::uint64_t room{},revision{};
    M::Identity corpse{};
    PrizeSession::Location at{};
    PrizeSession::InstanceId item{};
    std::uint64_t itemRevision{};
    PrizeKind kind=PrizeKind::Count;
};
inline bool valid(const LootOffer& o){
    if(!o.room||!o.revision||o.corpse.kind!=M::Kind::Npc||!o.corpse)return false;
    if(!o.item)return o.itemRevision==0&&o.kind==PrizeKind::Count;
    return o.itemRevision&&o.kind<PrizeKind::Count&&
        ((o.at.region==PrizeSession::Region::Hotbar&&o.at.index<PrizeSession::slotCount)||
         (o.at.region==PrizeSession::Region::Backpack&&o.at.index<PrizeSession::backpackCount));
}
struct LootIntent {
    std::uint32_t sequence{};
    M::Identity corpse{};
    PrizeSession::Location at{};
    PrizeSession::InstanceId item{};
    std::uint64_t itemRevision{};
    std::uint64_t room{};
};
// Resolved by the authoritative room from its authenticated connection,
// never supplied by a loot request.
struct HumanContext {PrizeSession::PlayerId owner{};glm::vec3 feet{};};
class Authority {
    M::Authority& table_;
    PrizeSession& inventory_;
    std::uint64_t room_{},revision_=1,healthRevision_{};
    M::Identity who_{};
    PrizeSession::PlayerId owner_{};
    PlayerVitals vitals_;
    glm::vec3 feet_{};
    float timer_{};
    bool alive_{};
    struct Seen{std::uint32_t generation{},sequence{};};
    std::array<Seen,Net::capacity> seen_{};
public:
    Authority(M::Authority& table,PrizeSession& inventory,std::uint64_t room)
        :table_(table),inventory_(inventory),room_(room){}
    // owner is a separately reserved room inventory identity, not a peer slot.
    bool attach(M::Identity who,PrizeSession::PlayerId owner,glm::vec3 feet){
        if(who_||!room_||!owner||who.kind!=M::Kind::Npc||!who||!finite(feet)||
           table_.npcIdentity()!=who||!table_.npcLifeActive())return false;
        who_=who;owner_=owner;feet_=feet;alive_=true;inventory_.grantStarter(owner_);
        return true;
    }
    PublicState snapshot()const{return {room_,revision_,who_,vitals_.health(),feet_,alive_};}
    std::uint64_t nextHealthRevision()const{return healthRevision_+1;}
    LootOffer offer()const{
        LootOffer result{room_,revision_,who_};
        if(alive_||!who_)return result;
        for(auto region:{PrizeSession::Region::Hotbar,PrizeSession::Region::Backpack}){
            const auto count=region==PrizeSession::Region::Hotbar?PrizeSession::slotCount:PrizeSession::backpackCount;
            for(std::size_t i=0;i<count;++i){
                const PrizeSession::Location at{region,i};
                if(const auto item=inventory_.describe(owner_,at)){
                    result.at=at;result.item=item->id;result.itemRevision=item->revision;
                    result.kind=PrizeCatalog::kind(item->sku);return result;
                }
            }
        }
        return result;
    }
    std::optional<AW::Snapshot> actorSnapshot(bool seated=false)const{
        if(!who_)return {};
        return AW::Snapshot{address(who_),owner_,healthRevision_,AW::Authority::LocalRoom,AW::Scene::Interior,feet_,
            PlayerColliderDebug::sample(alive_,feet_,0.f,seated,false),alive_};
    }
    bool registerActor(AW::Registry& registry,bool seated=false)const {
        const auto actor=actorSnapshot(seated);return actor&&registry.add(*actor);
    }
    // Host movement authority can publish an already-approved world position.
    bool setFeet(M::Identity who,glm::vec3 feet){
        if(who!=who_||!alive_||!finite(feet))return false;
        if(feet!=feet_){feet_=feet;++revision_;}
        return true;
    }
    AH::Result health(const AH::Event& event){
        AW::Registry registry;if(!registerActor(registry))return AH::Result::Rejected;
        return registry.route(event,[&](const AH::Event& e){
            if(e.health==0.f && !table_.suspendNpcLife(who_))return AH::Result::Rejected;
            vitals_.syncHealth(e.health);healthRevision_=e.revision;++revision_;
            if(e.health>0)return AH::Result::Updated;
            inventory_.unequip(owner_);alive_=false;timer_=20.f;
            return AH::Result::Died;
        });
    }
    // Wait for supported spawn AND publication of the old hand's result.
    template<class Spawn>
    bool tick(float dt,Spawn&& approvedSpawn){
        if(!who_||alive_||!std::isfinite(dt)||dt<=0)return false;
        timer_=std::max(0.f,timer_-std::min(dt,.1f));
        if(timer_>0||who_.generation==std::numeric_limits<std::uint32_t>::max())return false;
        const auto spawn=approvedSpawn();
        if(!spawn||!finite(*spawn))return false;
        const auto next=M::Identity::npc(who_.id,who_.generation+1);
        if(!table_.resumeNpcLife(who_,next))return false;
        who_=next;feet_=*spawn;alive_=true;vitals_.respawn();healthRevision_=0;++revision_;
        return true;
    }
    template<class ResolveHuman,class Clear>
    bool loot(M::Identity authenticated,const LootIntent& intent,ResolveHuman&& resolve,Clear&& clear) {
        if(!table_.authenticatedHuman(authenticated)||!intent.sequence||intent.room!=room_)return false;
        auto& seen=seen_.at(authenticated.id);
        if(seen.generation!=authenticated.generation)seen={authenticated.generation,0};
        if(intent.sequence<=seen.sequence)return false;
        seen.sequence=intent.sequence;
        if(!who_||alive_||intent.corpse!=who_)return false;
        const auto person=resolve(authenticated);
        if(!person||!person->owner||person->owner==owner_||!finite(person->feet)||
           glm::distance(person->feet,feet_)>1.25f||!clear(person->feet,feet_))return false;
        if(!inventory_.transferOwned(owner_,person->owner,intent.at,intent.item,intent.itemRevision))return false;
        ++revision_;return true;
    }
};
}
