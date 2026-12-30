// Opt-in compatibility probe, never part of the game build. Old release
// compiles and reports HOLD; coordinated normal helper source enables real
// host ledger verification.
#include "RecoveryImpossibleIntegration.h"
#include "RoomPokerTables.h"
#include "SoloExternalPokerWallet.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace I=Poker3D::RecoveryImpossible;
template<class Room> void checkRoom(Room& room){
 if constexpr(requires(Room&r){r.creditRecoveryChips(0u,5000,true);}){
  room.sync({true,true,false,false},typename Room::SeatMap{});
  auto initial=*room.cashierState(0);unsigned n=1;
  while(room.cashierState(1)->money){auto c=std::min(room.cashierState(1)->money,cashierMaxLots);assert(room.submitCashier(1,{n++,ExchangeDirection::BuyChips,c},true)==ExchangeResult::Applied);}
  assert(room.setRouletteChips(1,0));assert(!I::creditHost(room,1,4999,true));assert(I::creditHost(room,1,5000,true));assert(room.cashierState(1)->money==0&&room.cashierState(1)->chips==5000);assert(room.cashierState(0)->money==initial.money&&room.cashierState(0)->chips==initial.chips);assert(!I::creditHost(room,1,5000,true));std::cout<<"PASS actual provisioned RoomPokerTables trusted 5000 chip bridge / observer unchanged / repeat blocked\n";
 }else std::cout<<"HOLD: ordinary current release lacks trusted creditRecoveryChips helper; no activation\n";
}
template<class Solo> void checkSolo(){
 if constexpr(requires(Solo&w,int&stack){w.creditRecoveryChips(stack,5000,false,true);}){
  struct Adapter{Solo wallet;int stack=100;int localStack(){return stack;}bool creditRecoveryChips(int amount,bool impossible){return wallet.creditRecoveryChips(stack,amount,false,impossible);}} a;
  assert(!I::creditSolo(a,100,4999,true));assert(I::creditSolo(a,100,5000,true));assert(a.stack==5100);assert(!I::creditSolo(a,100,5000,true));std::cout<<"PASS actual provisioned solo poker wallet bridge; exact 5000 chips\n";
 }else std::cout<<"HOLD: ordinary current release solo authoritative helper absent\n";
}
int main(){Phase2::RoomPokerTables room;checkRoom(room);checkSolo<SoloExternalPokerWallet>();}
