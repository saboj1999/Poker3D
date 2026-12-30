#include "OnlineNpcLifecycle.h"
#include "OnlineItemRoom.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace M=MixedPoker;
namespace L=OnlineNpcLife;
namespace AH=ActorHealth;
namespace AW=ActorWorld;
int main(){
    Phase2::RoomBankroll wallets;
    for(unsigned i=0;i<4;++i)wallets.resetPeer(i,1000);
    constexpr PokerTableLayout layout{1,{-33.5f,0,-14.85f}};
    M::Authority table(wallets,layout);
    constexpr auto patron=M::Identity::npc(101,1),host=M::Identity::human(0,1),guest=M::Identity::human(1,1);
    assert(table.connectHuman(0,1)&&table.connectHuman(1,1));
    assert(table.enrollNpc(patron,1000));
    assert(table.claimHuman(0,1,0)&&table.claimHuman(1,1,1));
    const auto corpse=layout.seat(2).anchor;
    assert(table.claimNpc(patron,2,corpse));
    OnlineItemRoom hostItems,guestItems;hostItems.begin(true);guestItems.begin(false);
    auto& inventory=*hostItems.hostNpcInventory();const auto epoch=hostItems.hostNpcEpoch();
    constexpr PrizeSession::PlayerId npcOwner=10001,hostOwner=20001,guestOwner=20002;
    L::Authority life(table,inventory,epoch);
    hostItems.setPatronActor([&]()->std::optional<RoomActors::Entry>{
        auto actor=life.actorSnapshot();if(!actor)return {};
        Net::Pose pose{actor->feet.x,actor->feet.y,actor->feet.z,0,0,0,actor->alive};pose.scene=Net::PoseScene::Interior;
        return RoomActors::Entry{*actor,pose,{}};
    });
    hostItems.setResolvedPatronHealth([&](const AH::Event& result){return life.health(result);});
    guestItems.setResolvedPatronHealth([&](const AH::Event& result){return life.health(result);});
    const auto health=[&](const AH::Event& result){return hostItems.receiveResolvedActorHealth({epoch,result});};
    assert(life.attach(patron,npcOwner,corpse)&&!life.attach(patron,npcOwner,corpse));
    struct VirtualRoom {
        Net::Room poses_{};
        bool peerReady(unsigned slot)const{return slot<2;}
        std::uint64_t authenticatedPeer(unsigned slot)const{return peerReady(slot)?20001+slot:0;}
        const auto& poses()const{return poses_;}
    } room;
    for(unsigned i=0;i<2;++i){const auto at=layout.seat(i).anchor;
        room.poses_[i]={at.x,at.y,at.z,0,0,0,true};room.poses_[i].scene=Net::PoseScene::Interior;}
    auto actorsBefore=hostItems.collectRoomActors(room);
    const auto* human=actorsBefore.legacy(0);const auto* npc=actorsBefore.find(L::address(patron));
    assert(human&&npc&&!npc->legacyPeer&&npc->pose.x==corpse.x&&human->actor.address.domain==AH::Domain::RoomHuman);
    assert(!actorsBefore.add(*npc)); // duplicate stable identity
    RoomActors::Collection malformed;auto bad=*npc;bad.pose.x=std::numeric_limits<float>::quiet_NaN();
    assert(!malformed.add(bad));
    bad=*npc;bad.legacyPeer=1;assert(!malformed.add(bad)); // NPC cannot masquerade as peer slot
    const auto guestActor=actorsBefore.legacy(1)->actor.address;
    const auto humanAddress=human->actor.address;
    auto stale=humanAddress;stale.generation++;
    unsigned routed=0;
    assert(actorsBefore.route({stale,1,50},[&](const auto&){++routed;return AH::Result::Updated;})==AH::Result::Rejected);
    assert(actorsBefore.route({humanAddress,1,50},[&](const auto&){++routed;return AH::Result::Updated;})==AH::Result::Updated);
    assert(actorsBefore.route({humanAddress,1,50},[&](const auto&){++routed;return AH::Result::Updated;})==AH::Result::Rejected&&routed==1);
    RoomActors::Collection readOnly;auto remoteActor=*npc;remoteActor.actor.authority=AW::Authority::ReadOnlyReplica;
    assert(readOnly.add(remoteActor));
    assert(readOnly.route({L::address(patron),1,0},[&](const auto&){++routed;return AH::Result::Died;})==AH::Result::Rejected&&routed==1);
    const PrizeSession::Location first{PrizeSession::Region::Hotbar,0};
    const auto item=inventory.describe(npcOwner,first);assert(item);
    L::Replica remote(epoch,101),otherRoom(epoch+1,101);
    assert(remote.accept(life.snapshot())&&!remote.accept(life.snapshot())&&!otherRoom.accept(life.snapshot()));
    assert(table.begin(121u)&&table.active());
    const int initialCommit=table.completedGame().players[2].committed;
    auto total=[&]{int n=table.npcBalance()+table.completedGame().pot();for(auto x:wallets.chips)n+=x;return n;};
    assert(total()==5000);
    auto event=[&](M::Identity who,std::uint64_t rev,float hp){return AH::Event{L::address(who),rev,hp};};
    assert(guestItems.receiveResolvedActorHealth({epoch,event(patron,1,0)})==AH::Result::Rejected);
    assert(hostItems.receiveResolvedActorHealth({epoch+1,event(patron,1,0)})==AH::Result::Rejected);
    assert(hostItems.receiveResolvedActorHealth({epoch,{{AH::Domain::RoomHuman,20001,1},1,0}})==AH::Result::Rejected);
    assert(health(event(patron,1,65.f))==AH::Result::Updated);
    const auto wound=life.snapshot();assert(remote.accept(wound));
    assert(health(event(patron,1,0))==AH::Result::Rejected);
    assert(health(event(M::Identity::npc(999,1),2,0))==AH::Result::Rejected);
    assert(health(event(M::Identity::npc(101,2),2,0))==AH::Result::Rejected);
    assert(health(event(patron,2,0))==AH::Result::Died);
    const auto dead=life.snapshot();assert(remote.accept(dead)&&!remote.accept(wound));
    assert(!table.npcLifeActive()&&!table.claimNpc(patron,2,corpse)&&!table.tickNpc(1));
    const auto actorsDead=hostItems.collectRoomActors(room);
    assert(actorsDead.find(L::address(patron))&&!actorsDead.find(L::address(patron))->actor.alive&&
           !actorsDead.find(L::address(patron))->actor.collider&&actorsDead.legacy(0)->actor.alive);
    assert(table.completedGame().players[2].folded&&table.completedGame().players[2].committed==initialCommit);
    assert(total()==5000);
    assert(health(event(patron,3,0))==AH::Result::Rejected);
    AW::Registry actors;assert(life.registerActor(actors));
    assert(!actors.find(L::address(patron))->collider);
    auto view=table.snapshotHuman(0,1).value();
    assert(view.physicalStools[2]==-1 && view.handParticipants[2]==patron);
    auto forged=dead;forged.revision++;forged.alive=true;forged.health=100;
    assert(!remote.accept(forged)); // same-life revival is invalid
    // Host identity/position/ownership are resolved independently of loot request.
    const auto resolve=[&](M::Identity who)->std::optional<L::HumanContext>{
        if(who.kind!=M::Kind::Human)return {};
        return L::HumanContext{who.id==0?hostOwner:guestOwner,corpse};
    };
    const auto clear=[](glm::vec3,glm::vec3){return true;};
    const auto blocked=[](glm::vec3,glm::vec3){return false;};
    L::LootIntent loot{1,patron,first,item->id,item->revision,epoch};
    auto otherRoomLoot=loot;otherRoomLoot.room=epoch+1;assert(!life.loot(guest,otherRoomLoot,resolve,clear));
    assert(!life.loot(patron,loot,resolve,clear));
    assert(!life.loot(guest,loot,resolve,blocked));
    assert(!life.loot(guest,loot,resolve,clear)); // same sequence already rejected
    for(unsigned i=0;i<24;++i)assert(inventory.grantItem(guestOwner,"test-cube"));
    ++loot.sequence;assert(!life.loot(guest,loot,resolve,clear));
    assert(inventory.describe(npcOwner,first)->id==item->id);
    auto free=inventory.describe(guestOwner,first);assert(free&&inventory.remove(guestOwner,free->id));
    ++loot.sequence;assert(life.loot(guest,loot,resolve,clear));
    assert(!life.loot(guest,loot,resolve,clear)&&!life.loot(host,loot,resolve,clear));
    assert(!inventory.describe(npcOwner,first));
    assert(inventory.describe(guestOwner,first)->id==item->id);
    assert(table.disconnectHuman(1,1)&&table.connectHuman(1,2));
    hostItems.departed(1);
    auto newActors=hostItems.collectRoomActors(room);
    assert(!newActors.find(guestActor)&&newActors.legacy(1)->actor.address.generation!=guestActor.generation);
    assert(newActors.route({guestActor,100,0},[&](const auto&){++routed;return AH::Result::Died;})==AH::Result::Rejected&&routed==1);
    constexpr auto reunited=M::Identity::human(1,2);
    assert(!life.loot(guest,loot,resolve,clear));
    loot.sequence=1;assert(!life.loot(reunited,loot,resolve,clear)); // no stale corpse item after reconnect
    unsigned actions=0;
    while(table.active()){
        const auto state=table.snapshotHuman(0,1).value();
        const auto actor=state.handParticipants[state.poker.actor];
        assert(actor.kind==M::Kind::Human&&actor.id==0);
        assert(table.submitHuman(actor.id,actor.generation,{state.poker.revision,state.poker.toCall?Action::Call:Action::Check,0}));
        assert(++actions<40&&total()==5000);
    }
    assert(total()==5000);
    const int savedChips=table.npcBalance();
    auto spawn=[&]()->std::optional<glm::vec3>{return corpse+glm::vec3(0,0,1.5f);};
    for(unsigned i=0;i<250;++i)assert(!life.tick(.1f,spawn)); // result has not been published
    table.markResultPublished(table.snapshotHuman(0,1)->poker.handId);
    assert(!life.tick(.1f,[]()->std::optional<glm::vec3>{return {};}));
    assert(life.tick(.1f,spawn));
    const auto revived=life.snapshot();assert(remote.accept(revived)&&!remote.accept(dead));
    assert(revived.who==M::Identity::npc(101,2)&&revived.alive&&revived.health==100);
    assert(table.npcBalance()==savedChips&&total()==5000&&!inventory.describe(npcOwner,first));
    assert(!table.claimNpc(patron,2,corpse)&&table.claimNpc(revived.who,2,corpse));
    assert(health(event(patron,100,0))==AH::Result::Rejected);
    assert(health(event(revived.who,1,90))==AH::Result::Updated);
    assert(!life.loot(reunited,loot,resolve,clear));
    assert(table.npcLifeActive()&&table.begin(122u));
    const auto reopened=table.snapshotHuman(0,1).value();
    assert(std::find(reopened.handParticipants.begin(),reopened.handParticipants.end(),revived.who)!=reopened.handParticipants.end());
    std::cout<<"Online NPC authority: safe mixed-hand departure, one-time authenticated loot/reconnect, no mint, result-fenced respawn, stale life/guest snapshots PASS\n";
}
