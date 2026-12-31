#include "CashierAccess.h"
#include "RoomPokerTables.h"
#include "CashierWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using Room=Phase2::RoomPokerTables;
namespace A=CashierAccess;namespace Q=ServiceQueues;namespace C=CasinoInteriorStairs;
using D=ExchangeDirection;using R=ExchangeResult;
int main(){
 const auto zero=Room::Clock::time_point{};
 const std::array<bool,4> connected{true,true,true,true};
 const std::array<std::uint32_t,4> gens{1,1,1,1};
 unsigned exchanges=0,denials=0;
 for(bool mixed:{false,true})for(unsigned buyer:{0u,1u}){
  Room ledger(2); Room::SeatMap claims{};
  unsigned a=2,b=3;
  if(mixed){const PokerTableLayout layout{1,{-33.5f,0,-14.85f}};
      assert(ledger.enableMixed(layout)&&ledger.claimMixedNpc(MixedPoker::Identity::npc(101,1),2,layout.seat(2).anchor));
      // one human with NPC; other two humans remain standing
      claims[a]=Room::Seat{1,0};
  }else{claims[a]=Room::Seat{0,0};claims[b]=Room::Seat{0,1};}
  unsigned table=mixed?1:0;
  ledger.sync(connected,claims,gens);
  ledger.updateAutoStart(zero,44);
  assert(ledger.updateAutoStart(zero+std::chrono::seconds(15),44));
  assert(ledger.active(table)&&!ledger.activeTable(buyer));
  const auto tableView=ledger.snapshot(a,table);
  auto beforeA=*ledger.cashierState(a),beforeB=*ledger.cashierState(b);
  const auto beforeOther=*ledger.cashierState(1-buyer);
  unsigned seq=0;
  auto send=[&](unsigned p,CashierRequest req,glm::vec3 feet,bool busy=false,unsigned motion=0,bool outside=false){
   Net::Pose pose{};pose.x=feet.x;pose.y=feet.y;pose.z=feet.z;pose.motion=motion;pose.active=true;pose.scene=outside?Net::PoseScene::Exterior:Net::PoseScene::Interior;
   auto wire=CashierWire::decodeRequest(CashierWire::encodeRequest(req));assert(wire&&*wire==req);
   // host direct local eye; guest authenticated standing pose; other game
   // escrow is intentionally still enforced by actual caller boolean.
   auto site=p==0&&!motion&&!outside?A::reachable(true,feet+glm::vec3(0,C::eyeHeight,0)):A::peerSite(true,pose);
   return ledger.submitCashier(int(p),*wire,A::permits(site,*wire)&&!busy);
  };
  for(unsigned site=0;site<7;++site){
   bool reserve=site>=5;auto feet=reserve?Q::reserve.at(1.8f,0,A::reserveTellers[site-5]):Q::main.at(1.8f,0,Q::cashTellers[site]);
   auto eye=feet+glm::vec3(0,C::eyeHeight,0);
   auto target=reserve?Q::reserve.at(Q::reserveFront,1.27f,A::reserveTellers[site-5]):Q::main.at(Q::mainFront,1.27f,Q::cashTellers[site]);
   assert(A::aim(true,eye,glm::normalize(target-eye),eye)==(reserve?A::Site::Reserve:A::Site::Ground));
   assert(ledger.cashierState(buyer)->money==5000&&ledger.cashierState(buyer)->chips==1000);
   CashierRequest buy{++seq,D::BuyChips,5000};
   auto result=send(buyer,buy,feet);
#ifdef EXPECT_BASELINE_FAILURE
   assert(result==R::Unavailable);std::cout<<"Baseline reproduced at valid cashier: money5000 chips1000, other "<<(mixed?"mixed NPC+human":"human")<<" poker active, viewer "<<buyer<<", window "<<site<<" -> Unavailable\n";
   continue;
#else
   assert(result==R::Applied);
   assert(ledger.cashierState(buyer)->money==0&&ledger.cashierState(buyer)->chips==6000);
   assert(send(buyer,buy,feet)==R::AlreadyApplied&&ledger.cashierState(buyer)->chips==6000);
   assert(send(buyer,{buy.sequence,D::BuyChips,4000},feet)==R::StaleRequest);
   assert(send(buyer,{++seq,D::SellChips,5000},feet)==R::Applied);
   assert(ledger.cashierState(buyer)->money==5000&&ledger.cashierState(buyer)->chips==1000);
   auto wrong=reserve?Q::reserve.at(.5f,0,A::reserveTellers[site-5]):Q::main.at(.5f,0,Q::cashTellers[site]);
   CashierRequest stale{++seq,D::BuyChips,100};
   assert(send(buyer,stale,wrong)==R::Unavailable);
   assert(send(buyer,stale,feet)==R::Unavailable);
   assert(send(buyer,{++seq,D::BuyChips,100},feet,true)==R::Unavailable);
   assert(send(buyer,{++seq,D::BuyChips,100},feet,false,4)==R::Unavailable);
   assert(send(buyer,{++seq,D::BuyChips,100},feet,false,0,true)==R::Unavailable);
   assert(send(buyer,{++seq,D::BuyChips,5100},feet)==R::InsufficientMoney);
   assert(send(buyer,{++seq,D::SellChips,1100},feet)==R::InsufficientChips);
   if(reserve){assert(send(buyer,{++seq,D::BuyChips,137},feet)==R::Unavailable);++denials;}
   assert(ledger.cashierState(buyer)->money==5000&&ledger.cashierState(buyer)->chips==1000);
   assert(*ledger.cashierState(1-buyer)==beforeOther&&*ledger.cashierState(a)==beforeA&&*ledger.cashierState(b)==beforeB);
   // Only private wallet changed. No poker state changes or leak.
   assert(Phase2::encodeSnapshot(ledger.snapshot(a,table))==Phase2::encodeSnapshot(tableView));
   exchanges+=2;denials+=7;
#endif
  }
#ifndef EXPECT_BASELINE_FAILURE
  auto feet=Q::main.at(1.8f,0,Q::cashTellers[0]);
  auto aWallet=*ledger.cashierState(a);
  // Own physical seat + hand denies even if forged reached/geometry input.
  auto denied=send(a,{1,D::BuyChips,100},feet);
  assert(denied==R::ChipsCommitted);
  assert(ledger.cashierState(a)->money==aWallet.money&&ledger.cashierState(a)->chips==aWallet.chips);
  claims[a].reset();ledger.sync(connected,claims,gens);
  assert(ledger.activeTable(a)==table);
  denied=send(a,{2,D::SellChips,100},feet);
  assert(denied==R::ChipsCommitted);
  assert(ledger.cashierState(a)->money==aWallet.money&&ledger.cashierState(a)->chips==aWallet.chips);
  denials+=2;
#endif
 }
#ifndef EXPECT_BASELINE_FAILURE
 std::cout<<"PASS "<<exchanges<<" accepted exact buys/sells, "<<denials<<" denied invalid/unsafe requests, all 5 Main+2 Reserve, host and guest, ordinary and mixed NPC+human parallel hands, exact independent poker ledger and snapshots\n";
#endif
}
