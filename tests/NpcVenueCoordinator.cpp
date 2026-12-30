#include "NpcVenueCoordinator.h"
#include "MixedPatronRoamingFixture.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using Room=Phase2::RoomPokerTables;
namespace M=MixedPoker;namespace CR=CasinoRoom;namespace A=NpcActivities;namespace B=Baccarat;namespace CW=CasinoTableWire;
int main(int argc,char** argv){
    assert(argc==2);
    constexpr M::Identity identity=M::Identity::npc(101,1);
    constexpr NpcWallet::Key key{identity.id,identity.generation};
    constexpr B::NpcOwner bOwner{identity.id,identity.generation};
    const PokerTableLayout pokerTable{1,CasinoGameplayLayout::pokerOrigins[1]};
    Room room(2);assert(room.enableMixed(pokerTable));
    auto& accounts=room.npcWallets();assert(accounts.balance(key)==1000);
    CR::Host baccarat(room,1);assert(baccarat.configureSharedBaccaratPatron(bOwner,9999));
    assert(accounts.balance(key)==1000&&baccarat.sharedBaccaratPatronBalance(bOwner)==1000);
    assert(!accounts.ensure({identity.id,2},1000));
    const std::array<bool,4> connected{true,false,false,false};
    const std::array<std::uint32_t,4> generations{1,0,0,0};
    Room::SeatMap seats{};seats[0]=Room::Seat{1,0};room.sync(connected,seats,generations);
    M::RoamingFixture fixture;assert(fixture.setup(identity,pokerTable,argv[1])&&fixture.usingCache);
    auto mesh=NpcNavigation::load(argv[1]);assert(mesh);
    const auto baseRoute=NpcNavigation::provider(fixture.walk,mesh);
    const auto clear=[&](glm::vec3 feet){return NpcNavigation::clear(fixture.walk,feet);};
    const auto pokerAnchor=pokerTable.seat(2).anchor;
    const auto pokerApproach=pokerAnchor+glm::normalize(pokerAnchor-pokerTable.origin)*.59f;
    const auto bacOrigin=CasinoGameplayLayout::cardTableOrigin(0,1);
    const auto bacAnchor=bacOrigin+BaccaratPresentation::seats[2];
    const auto bacApproach=bacAnchor+glm::normalize(bacAnchor-bacOrigin)*.59f;
    const auto bacNear=[&](glm::vec3 p,unsigned chair){
        const auto anchor=bacOrigin+BaccaratPresentation::seats.at(chair);
        return std::abs(p.y-anchor.y)<=.42f&&glm::distance(glm::vec2(p.x,p.z),glm::vec2(anchor.x,anchor.z))<=1.25f;
    };
    assert(clear(pokerApproach)&&clear(bacApproach)&&bacNear(bacApproach,2));
    // Prefer direct live path, then actual validated intermediate room/rest
    // waypoints. Each piece is still the same installed graph/controller.
    const auto rest=fixture.patron.feet();
    const auto corridor=CasinoGameplayLayout::shellOrigin+glm::vec3{-36,0,0};
    const auto aisle=bacOrigin+glm::vec3{-5,0,1.5f};
    const A::Navigate navigate=[&](glm::vec3 a,glm::vec3 b)->std::optional<A::Path>{
        if(auto p=baseRoute(a,b))return p;
        for(auto mid:{rest,corridor}){
            auto p=baseRoute(a,mid),q=baseRoute(mid,b);
            if(p&&q){p->insert(p->end(),q->begin(),q->end());return p;}
        }
        for(auto order:{std::array<glm::vec3,2>{rest,corridor},std::array<glm::vec3,2>{corridor,rest}}){
            auto p=baseRoute(a,order[0]),q=baseRoute(order[0],order[1]),t=baseRoute(order[1],b);
            if(p&&q&&t){p->insert(p->end(),q->begin(),q->end());p->insert(p->end(),t->begin(),t->end());return p;}
        }
        for(auto order:{std::array<glm::vec3,3>{rest,corridor,aisle},std::array<glm::vec3,3>{aisle,corridor,rest}}){
            auto p=baseRoute(a,order[0]),q=baseRoute(order[0],order[1]),t=baseRoute(order[1],order[2]),u=baseRoute(order[2],b);
            if(p&&q&&t&&u){p->insert(p->end(),q->begin(),q->end());p->insert(p->end(),t->begin(),t->end());p->insert(p->end(),u->begin(),u->end());return p;}
        }
        return {};
    };
    CR::Time bacNow=10;
    NpcVenue::Coordinator coordinator(room,baccarat,identity);
    assert(coordinator.configure(pokerTable,2,pokerApproach,2,bacApproach,clear,bacNear,[&]{return bacNow;}));
    constexpr std::array<A::ActivityId,2> choices{NpcVenue::Coordinator::poker,NpcVenue::Coordinator::baccarat};
    auto feet=rest;unsigned steps=0;float walked=0.f;
    auto follow=[&](const A::Start& plan){
        for(auto p:plan.path){
            const auto from=feet;const auto distance=glm::distance(from,p);
            const unsigned n=std::max(1u,unsigned(std::ceil(distance/.07f)));
            for(unsigned i=1;i<=n;++i){
                const auto next=glm::mix(from,p,float(i)/float(n));
                assert(NpcNavigation::segment(fixture.walk,feet,next));
                walked+=glm::distance(feet,next);feet=next;++steps;
            }
        }
        assert(coordinator.arrive(plan.ticket,feet)==A::Result::Accepted);
        assert(coordinator.arrive(plan.ticket,feet)==A::Result::AlreadyCommitted);
    };
    auto first=coordinator.begin(choices,0,feet,navigate);assert(first&&first->ticket.activity==choices[0]);
    assert(!accounts.active(key)&&room.mixedNpcStool(identity)<0);
    assert(coordinator.arrive(first->ticket,feet)==A::Result::NotArrived&&!accounts.active(key));
    follow(*first);assert(room.mixedNpcStool(identity)==2);
    const auto pokerLease=*accounts.active(key);assert(pokerLease.venue==NpcWallet::Venue::Poker2);
    assert(!baccarat.claimBaccaratPatron(bOwner,2,bacNow,true)&&!accounts.acquire(key,NpcWallet::Venue::Bar));
    auto zero=Room::Clock::time_point{};room.updateAutoStart(zero,82);
    assert(room.updateAutoStart(zero+std::chrono::seconds(15),82)&&room.active(1));
    assert(!coordinator.finish(first->ticket)&&!coordinator.interrupt(first->ticket));
    auto now=zero+std::chrono::seconds(15);unsigned ticks=0;
    for(;ticks<80&&room.active(1);++ticks){
        const auto view=*room.mixedView(0);const auto actor=view.handParticipants[view.poker.actor];
        if(actor.kind==M::Kind::Human)assert(room.submit(0,{view.poker.revision,view.poker.toCall?Action::Call:Action::Check,0},1));
        now+=std::chrono::milliseconds(700);room.updateAutoStart(now,82,{true,true,true,true});
    }
    assert(!room.active(1)&&ticks>0);
    const int afterPoker=*accounts.balance(key);
    assert(afterPoker+room.cashierState(0)->chips==2000&&!coordinator.finish(first->ticket));
    room.markResultPublished(1,room.mixedView(0)->poker.handId);
    assert(coordinator.finish(first->ticket)&&!accounts.active(key)&&!accounts.adjust(pokerLease,100));
    // Release human poker seat and retain the same human room bankroll.
    seats[0].reset();room.sync(connected,seats,generations);
    assert(baccarat.connect(0));CR::Replica guest;
    constexpr CW::Key bacKey{CW::Game::Baccarat,1};
    auto request=[&](CW::Action action,unsigned choice,unsigned amount=0){
        auto s=baccarat.snapshot(0,bacKey,bacNow);assert(s);guest.accept(0,*s);
        auto intent=guest.intent(bacKey,action,choice,amount);assert(intent);
        return baccarat.consume(0,*intent,bacNow,[](unsigned,CW::Key,unsigned){return true;});
    };
    assert(request(CW::Action::Claim,0)==CW::Result::Accepted);
    const auto beforeWalk=walked;
    auto second=coordinator.begin(choices,1,feet,navigate);assert(second&&second->ticket.activity==choices[1]);
    assert(!accounts.active(key)&&!baccarat.baccaratPatronChair(bOwner));
    assert(coordinator.arrive(second->ticket,feet)==A::Result::NotArrived);
    follow(*second);assert(walked-beforeWalk>10.f&&baccarat.baccaratPatronChair(bOwner)==2);
    const auto bacLease=*accounts.active(key);assert(bacLease.venue==NpcWallet::Venue::Baccarat2&&bacLease!=pokerLease);
    assert(!room.claimMixedNpc(identity,2,pokerApproach)&&accounts.balance(key)==afterPoker);
    const auto round=baccarat.baccaratRound();
    assert(baccarat.betBaccaratPatron(bOwner,round,1,B::Choice::Banker,40,bacNow));
    assert(!baccarat.betBaccaratPatron(bOwner,round,1,B::Choice::Banker,40,bacNow)&&accounts.balance(key)==afterPoker-40);
    assert(!coordinator.finish(second->ticket)&&!accounts.renew(key,{identity.id,2}));
    const int humanBefore=room.cashierState(0)->chips;
    if(humanBefore>=20)assert(request(CW::Action::Bet,0,20)==CW::Result::Accepted);
    const std::array<B::Card,4> cards{{{7,0},{9,1},{10,2},{10,3}}};
    unsigned drawn=0;auto deal=[&]{return B::deal([&]{return cards.at(drawn++);});};
    auto bj=[] {return CR::BJ::Rules::shuffled(31);};
    bacNow+=B::Rules{}.bettingMs+1;baccarat.update(bacNow,deal,bj);
    assert(drawn==4&&accounts.balance(key)==afterPoker+38&&!baccarat.baccaratPatronBusy(bOwner));
    baccarat.update(bacNow+1,deal,bj);assert(drawn==4&&accounts.balance(key)==afterPoker+38);
    assert(coordinator.finish(second->ticket)&&!accounts.active(key)&&!accounts.adjust(bacLease,78));
    assert(room.cashierState(0)->chips==humanBefore-(humanBefore>=20?20:0));
    // Return to Poker on the very same actor account; no reset or second mint.
    auto third=coordinator.begin(choices,0,feet,navigate);assert(third&&third->ticket.activity==choices[0]);
    follow(*third);assert(accounts.balance(key)==afterPoker+38&&!accounts.renew(key,{identity.id,2}));
    assert(coordinator.finish(third->ticket));
    const auto saved=*accounts.balance(key);assert(accounts.renew(key,{identity.id,2}));
    assert(!accounts.balance(key)&&accounts.balance({identity.id,2})==saved&&!accounts.adjust(bacLease,100));
    assert(accounts.ensure({identity.id,2},1000)&&accounts.balance({identity.id,2})==saved);
    std::cout<<"Shared NPC venue PASS: one actor initial 1000 -> poker "<<afterPoker<<" -> baccarat "<<saved
             <<" -> returned poker unchanged; "<<ticks<<" poker ticks, "<<steps<<" supported incremental steps, "<<walked
             <<"m actual two-way routes, busy/duplicate/stale/settlement/generation gates.\n";
}
