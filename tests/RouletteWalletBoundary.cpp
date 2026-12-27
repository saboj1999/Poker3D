#include "RouletteWire.h"
#include "RoomPokerTables.h"
#include "RouletteSelectorLayout.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace R=RouletteRound;
namespace W=RouletteWire;
struct Station {R::Table round{}; W::HostGate gate;};
int main() {
 static_assert(R::chipLimit==Phase2::maxChips && R::chipLimit==CashierRules{}.maxBalance);
 const auto cap=R::chipLimit;
 // Solo: 900k +175k net would overflow; denial before debit/round mutation.
 R::Table solo; R::Wallet w{900000,0}; assert(solo.open(1));
 assert(!solo.place(2,0,0,5000,w)&&w.chips==900000&&solo.snapshot(2).phase==R::Phase::Waiting);
 assert(solo.place(2,0,0,1000,w)&&w.chips==899000);
 assert(solo.undo(3,0,w)&&w.chips==900000);
 R::Table direct; w={825000,0}; assert(direct.open(1)&&direct.place(2,0,0,5000,w));
 assert(direct.tick(15002));std::array<R::Wallet,R::SeatCount> soloWallet{w};
 assert(direct.settle("00",soloWallet)&&soloWallet[0].chips==cap&&soloWallet[0].tickets==3);
 assert(!direct.settle("00",soloWallet));
 // Independently spinning tables sharing one account. Exact same invariant
 // on the pure solo table and on the host gate/room ledger.
 for(bool reverse:{false,true}) {
   std::array<Station,2> stations{};Phase2::RoomPokerTables room(2);
   room.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
   assert(room.setRouletteChips(0,650000));
   auto read=[&] { return R::Wallet{static_cast<unsigned>(room.cashierState(0)->chips),0}; };
   auto commit=[&](R::Wallet balance) {
     std::array<std::optional<int>,R::SeatCount> next{};next[0]=int(balance.chips);
     assert(room.commitRouletteBalances(next));
     const auto cash=*room.cashierState(0);
     assert(CashierWire::decodeState(CashierWire::encodeState(cash))==cash);
     Phase2::Snapshot copy;assert(Phase2::decodeSnapshot(Phase2::encodeSnapshot(room.snapshot(0)),copy));
   };
   auto action=[&](unsigned t,unsigned seq,W::Action a,R::ClockMs now,unsigned seat=W::noSeat,unsigned zone=W::noSeat,unsigned chip=0){
     auto& s=stations[t];auto balance=read();
     auto cmd=W::command(seq,s.round.snapshot(now).roundId,a,seat,zone,chip,t);
     const auto result=s.gate.apply(0,cmd,{true,true,true,!W::canSitAtRoulette(stations,0,t)},now,s.round,balance,W::otherExposure(stations,0,t));
     if(result==W::Result::Accepted)commit(balance);
     return result;
   };
   assert(action(0,1,W::Action::Sit,1,0)==W::Result::Accepted&&stations[0].round.open(1));
   assert(action(0,2,W::Action::Place,2,W::noSeat,0,8)==W::Result::Accepted);
   assert(action(0,3,W::Action::Stand,3)==W::Result::Accepted);
   assert(action(1,1,W::Action::Sit,4,0)==W::Result::Accepted&&stations[1].round.open(4));
   assert(action(1,2,W::Action::Place,5,W::noSeat,0,8)==W::Result::Accepted);
   const auto before=read();
   assert(action(1,3,W::Action::Place,6,W::noSeat,0,0)==W::Result::Denied);
   assert(stations[1].gate.acknowledged(0)==3&&read().chips==before.chips);
   assert(action(1,4,W::Action::Undo,7)==W::Result::Accepted&&read().chips==645000);
   assert(action(1,5,W::Action::Place,8,W::noSeat,0,8)==W::Result::Accepted);
   assert(action(1,6,W::Action::Stand,9)==W::Result::Accepted);
   assert(!W::availableForOtherGame(stations,0,9));
   assert(stations[0].round.tick(15002)&&stations[1].round.tick(15008));
   for(unsigned t:{reverse?1u:0u,reverse?0u:1u}) {
     std::array<R::Wallet,R::SeatCount> balances{read()};
     auto copy=stations[t].round;
     assert(copy.settle("00",balances));commit(balances[0]);stations[t].round=copy;
   }
   assert(read().chips==cap&&W::availableForOtherGame(stations,0,15008));
   std::array<std::optional<int>,4> invalid{};invalid[0]=1;invalid[1]=int(cap)+1;
   assert(!room.commitRouletteBalances(invalid)&&read().chips==cap&&room.cashierState(1)->chips==1000);
 }
 // Refunds release exposure; no stale reservation after result/cancel.
 R::Table a,b; w={650000,0};assert(a.open(1)&&b.open(1));
 assert(a.place(2,0,0,5000,w)&&b.place(2,0,0,5000,w,a.exposure(0)));
 std::array<R::Wallet,R::SeatCount> balances{w};
 assert(b.cancel(balances)&&a.cancel(balances)&&balances[0].chips==650000);
 assert(a.exposure(0).chips==0&&b.exposure(0).chips==0);
 R::Table tickets;w={10000,R::ticketLimit-2};assert(tickets.open(1)&&!tickets.place(2,0,0,1,w));
 W::State state;state.serial=1;state.wallet.chips=cap;
 assert(W::decodeState(W::encode(state)));state.wallet.chips=cap+1;
 assert(W::decodeState(W::encode(state))->wallet.chips==cap+1);
 state.wallet.chips=R::ticketLimit;assert(W::decodeState(W::encode(state))->wallet.chips==R::ticketLimit);
 state.wallet.chips=R::ticketLimit+1u;assert(W::encode(state).empty());
 // Inherited legacy non-roulette over-cap balance must never strand a
 // recipient's acknowledged sequence. It is visible and not wagerable.
 Phase2::RoomPokerTables legacy(2);legacy.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
 assert(legacy.setRouletteChips(0,1075000));
 R::Wallet inherited{static_cast<unsigned>(legacy.cashierState(0)->chips),0};
 assert(inherited.chips==1075000 && CashierWire::encodeState(*legacy.cashierState(0)).empty());
 R::Table legacyTable;W::HostGate legacyGate;W::Replica replica;W::Admission yes{true,true,true,false};
 assert(legacyGate.apply(0,W::command(1,0,W::Action::Sit,0),yes,1,legacyTable,inherited)==W::Result::Accepted);
 assert(legacyTable.open(1));
 assert(legacyGate.apply(0,W::command(2,1,W::Action::Place,W::noSeat,0,8),yes,2,legacyTable,inherited)==W::Result::Denied);
 assert(legacyGate.acknowledged(0)==2 && inherited.chips==1075000 && legacyTable.snapshot(2).staked[0]==0);
 auto snapshot=[&](unsigned serial){return W::encode(W::makeState(serial,0,legacyTable.snapshot(serial+2),legacyTable,legacyGate,inherited,{}));};
 assert(replica.accept(snapshot(1),0)&&replica.current()->acknowledged==2&&replica.current()->wallet.chips==1075000);
 assert(!RouletteSelector::affordable(8,inherited.chips)&&RouletteSelector::status(8,true,false,inherited.chips)=="Balance limit");
 assert(legacyGate.apply(0,W::command(3,0,W::Action::Stand),yes,3,legacyTable,inherited)==W::Result::Accepted);
 assert(replica.accept(snapshot(2),0)&&replica.current()->acknowledged==3&&replica.current()->seat[0]==W::noSeat);
 // A different seated player's refund must work even with an unrelated
 // over-cap observer in the same room.
 std::array<R::Wallet,R::SeatCount> observers{};observers[0]=inherited;observers[1]={10000,0};
 assert(legacyTable.place(4,1,0,5000,observers[1]));
 assert(legacyTable.cancel(observers)&&observers[0].chips==1075000&&observers[1].chips==10000);

 assert(W::encode(W::command(1,1,W::Action::Place,W::noSeat,256,8)).empty());
 assert(W::encode(W::command(1,0,W::Action::Sit,256)).empty());
 std::cout<<"PASS exact 1M shared wire, 900k overexposure denial, cap payout, 2-table order, undo/refund, atomic invalid batch, ticket limit, legacy observation/denial/ack\n";
}
