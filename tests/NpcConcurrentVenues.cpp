#include "LiveNpcPopulation.h"
#include "MixedPatronRoamingFixture.h"
#include "CasinoTableRoom.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace M=MixedPoker;namespace N=NpcPopulation;namespace CR=CasinoRoom;namespace CW=CasinoTableWire;namespace B=Baccarat;
int main(int argc,char** argv){assert(argc==2);const PokerTableLayout poker{1,CasinoGameplayLayout::pokerOrigins[1]};M::RoamingFixture fixture;assert(fixture.setup(M::Identity::npc(101,1),poker,argv[1]));auto mesh=NpcNavigation::load(argv[1]);assert(mesh);
 auto clear=[&](glm::vec3 p){return NpcNavigation::clear(fixture.walk,p);};auto step=[&](glm::vec3 a,glm::vec3 b){return NpcNavigation::segment(fixture.walk,a,b);};auto nav=NpcNavigation::provider(fixture.walk,mesh);
 Phase2::RoomPokerTables room(2);assert(room.enableMixed(poker));Phase2::RoomPokerTables::SeatMap humanSeats{};humanSeats[0]=Phase2::RoomPokerTables::Seat{1,0};room.sync({true,true,false,false},humanSeats,{1,1,0,0});
 CR::Host bac(room,1);assert(bac.connect(1));CR::Replica local;CR::Time time=0;constexpr auto key=CW::npcBaccaratKey;
 auto request=[&](CW::Action action,unsigned choice,unsigned amount=0){auto state=bac.snapshot(1,key,time);assert(state);local.accept(1,*state);auto i=local.intent(key,action,choice,amount);assert(i);return bac.consume(1,*i,time,[](unsigned,CW::Key,unsigned){return true;});};assert(request(CW::Action::Claim,0)==CW::Result::Accepted);
 N::LiveRoam population;assert(population.configure(8,room.npcWallets(),nav,clear,step,fixture.patron.feet()));for(const auto& f:population.all())assert(room.mixedAuthority()->registerNpc(f.npc));
 const auto pAnchor=poker.seat(2).anchor,pApproach=pAnchor+glm::normalize(pAnchor-poker.origin)*.59f;const auto bCenter=CasinoGameplayLayout::cardTableOrigin(0,1),bAnchor=bCenter+BaccaratPresentation::seats[2],bApproach=bAnchor+glm::normalize(bAnchor-bCenter)*.59f;
 assert(population.enableGame({pApproach,pAnchor,poker.origin,[&](auto who){return room.permitsMixedNpcSeat(M::Identity::npc(who.id,who.generation),2);},[&](auto who,auto feet){return room.claimMixedNpc(M::Identity::npc(who.id,who.generation),2,feet);},[&](auto){return room.active(1);},[&](auto who){return room.standMixedNpc(M::Identity::npc(who.id,who.generation));},1,2,{},{},[&]{return room.mixedHumanPresent();}}));
 assert(population.enableGame({bApproach,bAnchor,bCenter,[&](auto who){return bac.canClaimRegisteredBaccarat({who.id,who.generation},2);},[&](auto who,auto feet){return clear(feet)&&glm::distance(feet,bApproach)<.02f&&bac.claimRegisteredBaccarat({who.id,who.generation},2,time,true);},[&](auto who){return bac.baccaratPatronBusy({who.id,who.generation});},[&](auto who){return bac.standBaccaratPatron({who.id,who.generation});},M::Wire::baccaratSeatTable,2,{},{},[&]{return true;}}));
 M::Identity pWho{},bWho{};bool simultaneousRoutes=false;unsigned ticks=0;
 for(;ticks<2500&&(!pWho||!bWho);++ticks){population.tick(.1f);auto p=population.gameActor(1),b=population.gameActor(M::Wire::baccaratSeatTable);if(p&&b&&*p!=*b)simultaneousRoutes=true;pWho={};bWho={};for(const auto& f:population.all()){if(f.table==1)pWho=f.npc;if(f.table==M::Wire::baccaratSeatTable)bWho=f.npc;}}
 assert((simultaneousRoutes&&pWho&&bWho&&pWho!=bWho&&room.mixedNpcStool(pWho)==2&&bac.seatedBaccaratPatron()==B::NpcOwner{bWho.id,bWho.generation}));
 auto pLease=room.npcWallets().active({pWho.id,pWho.generation}),bLease=room.npcWallets().active({bWho.id,bWho.generation});assert(pLease&&bLease&&pLease->venue==NpcWallet::Venue::Poker2&&bLease->venue==NpcWallet::Venue::Baccarat2);
 auto now=Phase2::HostTable::Clock::time_point{};room.updateAutoStart(now,82);now+=std::chrono::seconds(15);assert(room.updateAutoStart(now,82)&&room.active(1));
 assert(request(CW::Action::Bet,0,20)==CW::Result::Accepted);const B::NpcOwner bOwner{bWho.id,bWho.generation};assert(bac.betBaccaratPatron(bOwner,bac.baccaratRound(),1,B::Choice::Banker,20,time)&&bac.baccaratPatronBusy(bOwner));
 population.tick(.1f);assert(room.active(1)&&bac.baccaratPatronBusy(bOwner)&&population.gameActor(1)==pWho.id&&population.gameActor(M::Wire::baccaratSeatTable)==bWho.id);
 auto pBefore=*room.npcWallets().balance(pLease->actor)+room.cashierState(0)->chips; // excludes in-hand escrow, conserved check below uses preexisting start 2000
 (void)pBefore;
 for(unsigned i=0;i<100&&room.active(1);++i){const auto v=*room.mixedView(0);const auto who=v.handParticipants[v.poker.actor];if(who.kind==M::Kind::Human)assert(room.submit(0,{v.poker.revision,v.poker.toCall?Action::Call:Action::Check,0},1));now+=std::chrono::milliseconds(700);room.updateAutoStart(now,82,{true,true,true,true});population.tick(.1f);}
 assert(!room.active(1));room.markResultPublished(1,room.mixedView(0)->poker.handId);assert(room.cashierState(0)->chips+*room.npcWallets().balance(pLease->actor)==2000);
 const std::array<B::Card,4> cards{{{7,0},{9,1},{10,2},{10,3}}};unsigned drawn=0;auto deal=[&]{return B::deal([&]{return cards.at(drawn++);});};auto bj=[] {return CR::BJ::Rules::shuffled(31);};time+=B::Rules{}.bettingMs+1;bac.update(time,deal,bj);assert(!bac.baccaratPatronBusy(bOwner)&&drawn==4&&room.npcWallets().balance(bLease->actor)==1019);
 for(unsigned i=0;i<30;++i)population.tick(.1f);assert(population.gameActor(1)==pWho.id&&population.gameActor(M::Wire::baccaratSeatTable)==bWho.id&&room.npcWallets().owns(*pLease)&&room.npcWallets().owns(*bLease));
 // Independent idle actor gives a short nonverbal response, without movement or wallet changes.
 NpcWallet::Registry socialAccounts;N::LiveRoam social;assert(social.configure(1,socialAccounts,nav,clear,step,{999,999,999}));auto before=social.all().front();const glm::vec3 start{before.pose.x,before.pose.y,before.pose.z};social.tick(.1f,{},[&](auto p)->std::optional<glm::vec3>{return p+glm::vec3(1,0,0);});auto after=social.all().front();assert(after.pose.motion==0&&glm::distance(start,glm::vec3(after.pose.x,after.pose.y,after.pose.z))<.001f&&std::abs(after.pose.yaw-glm::radians(90.f))<.001f&&socialAccounts.balance({after.npc.id,after.npc.generation})==1000);
 std::cout<<"Actual NPC engagement PASS: distinct simultaneous Poker2/Baccarat2 routes, leases, active real rounds, exact conserved results, seats retained after round, human-facing social idle; "<<ticks<<" host ticks.\n";
}
