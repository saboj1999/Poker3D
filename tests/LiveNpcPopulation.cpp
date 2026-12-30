#include "LiveNpcPopulation.h"
#include "OnlineItemRoom.h"
#include "MixedPatronRoamingFixture.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(int argc,char** argv){
    assert(argc==2);MixedPoker::RoamingFixture fixture;const PokerTableLayout table{1,CasinoGameplayLayout::pokerOrigins[1]};
    assert(fixture.setup(MixedPoker::Identity::npc(101,1),table,argv[1]));
    auto mesh=NpcNavigation::load(argv[1]);assert(mesh);
    auto clear=[&](glm::vec3 p){return NpcNavigation::clear(fixture.walk,p);};
    auto step=[&](glm::vec3 a,glm::vec3 b){return NpcNavigation::segment(fixture.walk,a,b);};
    NpcWallet::Registry wallets;assert(wallets.ensure({101,1},1000)&&wallets.ensure({103,1},1000));
    NpcPopulation::LiveRoam live;assert(live.configure(8,wallets,NpcNavigation::provider(fixture.walk,mesh),clear,step,fixture.patron.feet()));
    OnlineItemRoom hostItems;hostItems.begin(true);
    auto& inventory=*hostItems.hostNpcInventory();const auto epoch=hostItems.hostNpcEpoch();
    assert(live.attachLife(inventory,epoch));
    hostItems.setAdditionalPatronActors([&]{return live.actorEntries();});
    hostItems.setResolvedPatronHealth([&](const ActorHealth::Event& event){return live.health(event);});
    const auto health=[&](const ActorHealth::Event& event){return hostItems.receiveResolvedActorHealth({epoch,event});};
    auto initial=live.all();std::array<float,8> motion{};NpcPopulation::LiveReplica guest;NpcPopulation::LiveRoam::PeerCursor cursor;
    unsigned packets=0;for(unsigned i=0;i<600;++i){live.tick(.1f);auto now=live.all();assert(now.size()==8);
        for(unsigned j=0;j<now.size();++j){auto a=initial[j].pose,b=now[j].pose;glm::vec3 from(a.x,a.y,a.z),to(b.x,b.y,b.z);
            assert(clear(to)&&glm::distance(from,to)<=.146f&&now[j].npc==initial[j].npc&&now[j].table==2);
            motion[j]+=glm::distance(from,to);assert(wallets.balance({now[j].npc.id,1})==1000&&!wallets.active({now[j].npc.id,1}));}
        initial=now;
        auto updates=live.collectUpdates({0,0,0},float(i)*.1f,cursor);assert(updates.size()<=4);packets+=unsigned(updates.size());
        for(auto& u:updates){guest.receive(MixedPoker::Wire::encodeLife(u.life));
            assert(u.pose);const auto b=MixedPoker::Wire::encodeRoamer(*u.pose);assert(!b.empty());guest.receive(b);}

    }
    for(auto d:motion)assert(d>10.f);assert(guest.all().size()==8);
    auto invalid=live.all().front();invalid.npc.id=101;assert(MixedPoker::Wire::encodeRoamer(invalid).empty());
    invalid=live.all().front();invalid.table=1;invalid.stool=2;assert(MixedPoker::Wire::encodeRoamer(invalid).empty());
    using AH=ActorHealth::Result;namespace W=MixedPoker::Wire;
    const auto victim=live.states().front();const auto oldPose=live.all().front();
    const auto event=[&](std::uint64_t rev,float hp){return ActorHealth::Event{OnlineNpcLife::address(victim.who),rev,hp};};
    assert(health(event(1,60.f))==AH::Updated&&health(event(1,0.f))==AH::Rejected);
    assert(health(event(2,0.f))==AH::Died&&health(event(3,0.f))==AH::Rejected);
    const auto dead=live.states().front();assert(!dead.alive&&live.all().size()==7);
    RoomActors::Collection typed;
    for(const auto& actor:live.actorEntries())assert(typed.add(actor));
    auto corpse=typed.find(OnlineNpcLife::address(victim.who));assert(corpse&&!corpse->actor.alive&&!corpse->actor.collider&&!corpse->pose.active&&!corpse->legacyPeer);
    assert(guest.receive(W::encodeLife(dead))&&!guest.receive(W::encodeLife(victim))&&!guest.receive(W::encodeRoamer(oldPose)));
    assert(!guest.all().contains(victim.who.id));
    const auto offer=*live.offer(victim.who);assert(offer.item&&guest.receive(W::encodeLootOffer(offer)));
    const auto owner=UINT64_MAX-victim.who.id;
    auto resolve=[&](MixedPoker::Identity who)->std::optional<OnlineNpcLife::HumanContext>{
        if(who!=MixedPoker::Identity::human(1,1))return {};return OnlineNpcLife::HumanContext{20001,dead.feet};
    };
    const auto clearLoot=[](glm::vec3,glm::vec3){return true;};
    OnlineNpcLife::LootIntent request{1,victim.who,offer.at,offer.item,offer.itemRevision,epoch};
    assert(live.loot(MixedPoker::Identity::human(1,1),request,resolve,clearLoot));
    assert(!live.loot(MixedPoker::Identity::human(1,1),request,resolve,clearLoot)&&!inventory.describe(owner,offer.at));
    assert(inventory.describe(20001,offer.at)->id==offer.item);
    for(unsigned i=0;i<220;++i)live.tick(.1f,[](glm::vec3){return true;});
    assert(live.states().front().feet==dead.feet&&!live.states().front().alive);
    for(unsigned i=0;i<10&&!live.states().front().alive;++i)live.tick(.1f);
    const auto revived=live.states().front();assert(revived.alive&&revived.who.id==victim.who.id&&revived.who.generation==2&&revived.health==100);
    assert(wallets.balance({revived.who.id,2})==1000&&!inventory.describe(owner,offer.at));
    assert(health(event(100,0))==AH::Rejected&&guest.receive(W::encodeLife(revived))&&!guest.receive(W::encodeLife(dead)));
    assert(guest.receive(W::encodeRoamer(live.all().front()))&&guest.all().size()==8);
    // Neutral venue-owned lifecycle contract; actual venue authorities are
    // exercised by the production Steam fixture. Keep exact lease through
    // deferred settlement, never re-admit the corpse or mint a new balance.
    for(auto venue:{NpcWallet::Venue::Poker2,NpcWallet::Venue::Baccarat2}){
        NpcWallet::Registry ledger;NpcPopulation::LiveRoam seated;
        assert(seated.configure(1,ledger,[](glm::vec3,glm::vec3 b){return std::optional<std::vector<glm::vec3>>{{b}};},
            [](glm::vec3){return true;},[](glm::vec3,glm::vec3){return true;},{999,999,999}));
        PrizeSession items(3);assert(seated.attachLife(items,99));const auto life=seated.states().front();
        const auto who=NpcWallet::Key{life.who.id,life.who.generation};
        std::optional<NpcWallet::Lease> lease;unsigned departures=0;bool settled=false;
        const auto venueTable=venue==NpcWallet::Venue::Poker2?1u:W::baccaratSeatTable;
        assert(seated.enableGame({life.feet,life.feet,life.feet+glm::vec3(0,0,1),
            [&](auto a){return ledger.available(a);},
            [&](auto a,glm::vec3){lease=ledger.acquire(a,venue);return lease&&ledger.adjust(*lease,-20);},
            [](auto){return true;},[](auto){return false;},venueTable,2,
            [&](auto a){if(!lease||lease->actor!=a||!ledger.owns(*lease))return false;++departures;return true;},
            [&](auto a,auto next){return settled&&lease&&lease->actor==a&&ledger.release(*lease)&&ledger.renew(a,next);}
        }));
        for(unsigned t=0;t<20&&!lease;++t)seated.tick(.1f);
        assert(lease&&ledger.balance(who)==980);
        const auto fall=ActorHealth::Event{OnlineNpcLife::address(life.who),1,0.f};
        assert(seated.health(fall)==AH::Died&&seated.health(fall)==AH::Rejected&&departures==1);
        assert(seated.all().empty()&&!seated.states().front().alive&&!seated.gameActor()&&ledger.owns(*lease));
        assert(seated.disableGame(venueTable));
        for(unsigned t=0;t<230;++t)seated.tick(.1f);
        assert(!seated.states().front().alive&&ledger.owns(*lease)&&ledger.adjust(*lease,40));
        settled=true;seated.tick(.1f);
        assert(seated.states().front().alive&&seated.states().front().who.generation==2&&
            ledger.balance({who.id,2})==1020&&!ledger.adjust(*lease,40)&&seated.health(fall)==AH::Rejected);
    }
    std::cout<<"Extra lifecycle PASS: independent route cancellation, one-time corpse loot, blocked spawn retry, new generation, stale life/pose rejection.\n";
    std::cout<<"Live extra population PASS: eight independently walking validated routes, distinct wallets, "<<packets<<" bounded typed snapshots.\n";
}
