#include "NpcPractice.h"
#include "WalkController.h"
#include "CasinoArrival.h"
#include "Holdem.h"
#include "RouletteSeatPose.h"
#include "BaccaratPresentation.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace NpcPractice;
using L=CasinoGameplayLayout;
int main(){
    std::vector<ChairCollisions::Box> chairs;
    PokerTableLayout table{0,L::pokerOrigins[0]};
    for(const auto origin:L::pokerOrigins)for(const auto local:PokerTableLayout::localSeats)
        chairs.push_back(ChairCollisions::poker(origin+local.anchor));
    for(unsigned t=0;t<2;++t) {
        for(unsigned i=0;i<RouletteSeatPose::anchors.size();++i)
            chairs.push_back(ChairCollisions::roulette(L::rouletteOrigins[t]+RouletteSeatPose::anchors[i],i==RouletteSeatPose::endSeat));
        for(auto p:BaccaratPresentation::seats)chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(0,t)+p));
        for(glm::vec3 p:{glm::vec3(1.46863f,0,.38925f),glm::vec3(.58073f,0,1.14069f),
                         glm::vec3(-.58073f,0,1.14069f),glm::vec3(-1.46863f,0,.38925f)})
            chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(1,t)+p));
    }
    chairs.push_back({L::chessOrigin+glm::vec3(0,.381f,0),{.43f,.381f,.38f}});
    for(float z:{.6245f,-.6245f})chairs.push_back({L::chessOrigin+glm::vec3(0,.478f,z),{.24f,.478f,.237f}});
    WalkController walk{{0,1.464f,0},L::floorHalf.x,L::floorHalf.z};
    walk.roomNavigation=L::permitsFeet;walk.roomSupport=CasinoInteriorStairs::support;
    walk.grandStations=true;walk.chairs=chairs;walk.secondTable=L::pokerOrigins[1];
    walk.crapsPreview=walk.pinballPreview=walk.pinballOnline=walk.bubblePreview=true;
    Slots::Cabinet::enabled=true;
    unsigned checks=0;
    const auto clear=[&](glm::vec3 feet){
        ++checks;auto probe=walk;
        probe.eye=feet+glm::vec3(0,PlayerColliderDebug::standingGuide,0);
        return std::abs(feet.y)<.01f&&probe.usable(probe.eye)&&probe.supportedStep(probe.eye)&&
                    std::abs(probe.eye.y-PlayerColliderDebug::standingGuide)<.02f;
    };
    const auto navigate=[&](glm::vec3 a,glm::vec3 b){return checkedLine(a,b,clear);};
    Roster roster;assert(roster.configure(table,navigate,clear));
    unsigned serviceVisits=0;
    const auto serviceTarget=roster.patrons()[1].away;
    constexpr NpcActivities::Actor serviceActor{NpcActivities::ActorKind::Patron,102};
    const std::array<unsigned,1> serviceStools{2};
    auto serviceEligible=[=](auto actor){return actor==serviceActor;};
    auto serviceArrival=[&](auto actor,glm::vec3 feet){return serviceEligible(actor)&&clear(feet)&&glm::distance(feet,serviceTarget)<.02f;};
    assert(roster.registerBreakActivity({9000,true,[&](auto)->std::optional<NpcActivities::Offer>{return NpcActivities::Offer{serviceTarget};},
        serviceEligible,serviceArrival,[&](auto a,glm::vec3 feet){if(!serviceArrival(a,feet))return false;++serviceVisits;return true;},{}},serviceStools));
    assert(!roster.allSeated()&&!roster.mayDeal());
    for(const auto& p:roster.patrons()){
        assert(p.id.value>=101&&p.stool>=1&&p.stool<=3);
        assert(table.acceptsClaim(p.stool,p.approach)&&clear(p.feet));
    }
    bool left=false,back=false,walking=false;
    const auto step=[&](bool human,bool hand){
        roster.tick(.05f,human,hand);
        for(const auto& p:roster.patrons()){
            if(!p.seated())assert(clear(p.feet));
            if(p.seated())assert(p.feet==p.seat&&p.activity);
            if(p.walking())assert(p.activity);
            walking|=p.walking();left|=p.phase==Phase::Leaving;
        }
        for(unsigned i=0;i<3;++i)for(unsigned j=i+1;j<3;++j)
            assert(glm::distance(roster.patrons()[i].feet,roster.patrons()[j].feet)>.39f);
    };
    for(int i=0;i<1500;++i)step(false,false);
    assert(left&&walking&&serviceVisits>0);
    for(int i=0;i<150;++i){step(true,false);back|=roster.allSeated();}
    assert(back&&roster.allSeated()&&roster.mayDeal());
    // Same actual solo Hold'em engine; patrons can only join after physical
    // admission, and retain their seats even when the human walks away.
    Holdem game;assert(game.startHand(824u));
    for(unsigned i=0;i<4;++i)assert(game.players[i].hole[0].rank>0);
    int actions=0;
    while(game.inHand()){
        assert(game.actor>=0);
        for(int i=0;i<700;++i)step(false,true);
        assert(roster.allSeated());
        const auto decision=game.actor?NpcPractice::decide(game,game.actor,unsigned(actions*17)%100):NpcPractice::Decision{game.toCall()?Action::Call:Action::Check,0};
        assert(game.act(game.actor,decision.action,decision.raiseTo));
        assert(++actions<40);
    }
    int total=0;for(auto p:game.players)total+=p.stack;
    assert(total==4000&&game.street==Street::Complete);
    for(int i=0;i<1200;++i)step(false,false);
    assert(left);
    for(int i=0;i<150;++i)step(true,false);
    PrizeSession inventory(3);inventory.grantStarter(1);roster.initializeInventory(inventory);
    auto victim=roster.patrons()[0];const auto bystander=roster.patrons()[1];
    ActorWorld::Registry registry;
    const auto registerWorld=[&]{
        registry.clear();
        const glm::vec3 human=victim.approach;
        assert(registry.add({{ActorHealth::Domain::LocalPlayer,1,1},1,0,ActorWorld::Authority::LocalRoom,
                            ActorWorld::Scene::Interior,human,PlayerColliderDebug::sample(true,human,0,false,true),true}));
        assert(roster.registerActors(registry));
    };
    registerWorld();
    const auto* living=registry.find({ActorHealth::Domain::PracticePatron,victim.id.value,victim.generation});
    assert(living&&living->collider&&living->inventoryOwner==victim.id.value&&living->feet==victim.seat);
    assert(!registry.add(*living)); // duplicate actor IDs refused
    assert(registry.find({ActorHealth::Domain::LocalPlayer,1,1}));
    assert(victim.seated()&&bystander.seated());
    const PrizeSession::Location first{PrizeSession::Region::Hotbar,0};
    const auto item=inventory.describe(victim.id.value,first);assert(item);
    Holdem hand;assert(hand.startHand(124u));
    const int committed=hand.players[victim.stool].committed;
    namespace AH=ActorHealth;
    const auto event=[&](unsigned id,std::uint64_t generation,std::uint64_t revision,float hp) {
        return AH::Event{{AH::Domain::PracticePatron,id,generation},revision,hp};
    };
    unsigned humans=0,departures=0;
    const auto dispatch=[&](const AH::Event& e) {
        return registry.route(e,[&](const AH::Event& accepted){return AH::dispatch(accepted,[&](const AH::Event&){++humans;return AH::Result::Updated;},
                                 [&](const AH::Event& patron){
                                     const auto result=receiveWithDeparture(roster,hand,inventory,patron);
                                     departures+=result.handChanged;return result.result;
                                 });});
    };
    assert(dispatch({{AH::Domain::LocalPlayer,1,1},1,80.f})==AH::Result::Updated&&humans==1);
    assert(dispatch(event(999,1,1,0))==AH::Result::Rejected);
    assert(dispatch(event(victim.id.value,victim.generation,0,60))==AH::Result::Rejected);
    assert(dispatch(event(victim.id.value,victim.generation+1,1,0))==AH::Result::Rejected);
    assert(dispatch(event(victim.id.value,victim.generation,1,200))==AH::Result::Rejected);
    assert(dispatch(event(victim.id.value,victim.generation,2,60))==AH::Result::Updated);
    assert(roster.find(victim.id)->vitals.health()==60.f);
    assert(dispatch(event(victim.id.value,victim.generation,1,0))==AH::Result::Rejected);
    assert(dispatch(event(victim.id.value,victim.generation,2,0))==AH::Result::Rejected);
    assert(dispatch(event(victim.id.value,victim.generation,3,0))==AH::Result::Died);
    assert(dispatch(event(victim.id.value,victim.generation,4,0))==AH::Result::Rejected);
    assert(dispatch(event(victim.id.value,victim.generation,5,100))==AH::Result::Rejected);
    assert(humans==1);
    const auto* fallen=registry.find({AH::Domain::PracticePatron,victim.id.value,victim.generation});
    assert(fallen&&!fallen->alive&&!fallen->collider);
    assert(registry.find({AH::Domain::PracticePatron,bystander.id.value,bystander.generation})->collider);
    assert(!roster.find(victim.id)->alive()&&!roster.find(victim.id)->activity&&roster.find(victim.id)->feet==victim.approach);
    assert(roster.find(bystander.id)->alive()&&roster.find(bystander.id)->vitals.health()==100.f);
    assert(departures==1&&hand.players[victim.stool].folded&&hand.players[victim.stool].committed==committed);
    assert(!roster.eligible()[victim.stool]&&roster.eligible()[bystander.stool]&&roster.mayDeal());
    // A full recipient cannot consume a source cell; a stale/remote attempt
    // cannot copy it. Successful transfer retains identity and revision.
    for(unsigned i=0;i<24;++i)assert(inventory.grantItem(1,"test-cube"));
    const auto corpse=roster.find(victim.id)->feet;
    const auto torso=corpse+glm::vec3(0,.2f,0);
    const auto eye=corpse+glm::vec3(0,1.f,.5f);
    const auto posed=[&](unsigned slot)->std::optional<glm::vec3>{return slot==victim.stool?std::optional<glm::vec3>(torso):std::nullopt;};
    const auto unhindered=[](glm::vec3,glm::vec3){return true;};
    const auto obstructed=[](glm::vec3,glm::vec3){return false;};
    const auto hit=roster.aimLoot(inventory,corpse,eye,torso-eye,posed,unhindered);
    assert(hit&&hit->id==victim.id&&hit->item.id==item->id&&hit->generation==victim.generation);
    assert(!roster.aimLoot(inventory,corpse,eye,eye-torso,posed,unhindered));
    assert(!roster.aimLoot(inventory,corpse,eye,torso-eye,posed,obstructed));
    assert(!roster.aimLoot(inventory,corpse+glm::vec3(5,0,0),eye,torso-eye,posed,unhindered));
    assert(!roster.loot(inventory,victim.id,victim.generation,1,corpse,first,item->id,item->revision));
    assert(inventory.describe(victim.id.value,first)->id==item->id);
    auto free=inventory.describe(1,first);assert(free&&inventory.remove(1,free->id));
    assert(!roster.loot(inventory,victim.id,victim.generation+1,1,corpse,first,item->id,item->revision));
    assert(!roster.loot(inventory,victim.id,victim.generation,1,corpse+glm::vec3(10,0,0),first,item->id,item->revision));
    assert(roster.loot(inventory,victim.id,victim.generation,1,corpse,first,item->id,item->revision));
    assert(!roster.loot(inventory,victim.id,victim.generation,1,corpse,first,item->id,item->revision));
    assert(!inventory.describe(victim.id.value,first));
    assert(!roster.aimLoot(inventory,corpse,eye,torso-eye,posed,unhindered));
    assert(inventory.describe(1,first)->id==item->id&&inventory.describe(1,first)->revision==item->revision+1);
    assert(inventory.describe(bystander.id.value,first));
    while(hand.inHand()){
        const int actor=hand.actor;assert(actor!=static_cast<int>(victim.stool));
        assert(hand.act(actor,hand.toCall()?Action::Call:Action::Check));
    }
    total=0;for(auto player:hand.players)total+=player.stack;assert(total==4000);
    const int parkedStack=hand.players[victim.stool].stack;
    assert(hand.startHand(321u,roster.eligible())&&hand.players[victim.stool].folded&&
           hand.players[victim.stool].hole[0].rank==0&&hand.players[victim.stool].stack==parkedStack);
    for(int i=0;i<420;++i)roster.tick(.05f,true,true);
    assert(roster.find(victim.id)->alive()&&roster.find(victim.id)->generation==victim.generation+1);
    assert(roster.find(victim.id)->vitals.health()==100.f&&!inventory.describe(victim.id.value,first));
    for(int i=0;i<150;++i)roster.tick(.05f,true,true);
    assert(roster.find(victim.id)->seated()&&roster.find(victim.id)->activity&&roster.find(victim.id)->activity!=victim.activity);
    registerWorld();
    assert(!registry.find({AH::Domain::PracticePatron,victim.id.value,victim.generation}));
    assert(registry.find({AH::Domain::PracticePatron,victim.id.value,victim.generation+1})->collider);
    assert(dispatch(event(victim.id.value,victim.generation,100,0))==AH::Result::Rejected);
    assert(dispatch(event(victim.id.value,victim.generation+1,1,75))==AH::Result::Updated);
    assert(roster.find(victim.id)->vitals.health()==75.f);
    ActorWorld::Registry replicas;
    auto copy=*registry.find({AH::Domain::PracticePatron,victim.id.value,victim.generation+1});
    copy.authority=ActorWorld::Authority::ReadOnlyReplica;
    assert(replicas.add(copy));
    unsigned calls=0;
    assert(replicas.route(event(victim.id.value,victim.generation+1,2,0),
                          [&](const AH::Event&){++calls;return AH::Result::Died;})==AH::Result::Rejected);
    assert(calls==0);
    assert(!roster.loot(inventory,victim.id,victim.generation,1,corpse,first,item->id,item->revision));
    std::cout<<"NPC lifecycle: death, departure settlement, eligibility, capacity-checked one-time loot, independent survivor, same-ID respawn PASS\n";
    // A blocked path refuses setup; no synthetic participant silently seats.
    Roster blocked;
    assert(!blocked.configure(table,[](glm::vec3,glm::vec3)->std::optional<Path>{return {};},clear));
    assert(!blocked.allSeated());
    std::cout<<"NPC practice: "<<checks<<" supported/clear checks, autonomous approach-wait-leave-return, distinct identity and path separation, "<<actions<<" legal poker actions, full ledger conservation. PASS\n";
}
