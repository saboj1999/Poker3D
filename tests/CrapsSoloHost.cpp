#include "CrapsSoloHost.h"
#include "SoloExternalPokerWallet.h"
#include <cassert>
#include <iostream>
// Source-only stand-in with the production HoldemPlay wallet method names.
// Use actual SoloExternalPokerWallet arithmetic, no renderer/native claim.
struct Wallet {
 Poker3D::SoloExternalPokerWallet wallet;
 struct Prizes {int n=17;int tickets(){return n;}} prizes;
 int chips=1000;bool active=false,reject=false;
 int localStack()const{return wallet.balance(chips);}
 bool handActive()const{return active;}
 Prizes& soloPrizes(){return prizes;}
 bool applyRouletteBalance(int next,int tickets){
  if(reject)return false;
  if(!wallet.set(chips,next,active,false))return false;
  prizes.n=tickets;return true;
 }
};
int main(){
 using namespace Poker3D::CrapsRound;
 Wallet w;Poker3D::CrapsSolo::Host<Wallet> s(w);
 assert(!s.claim(false)&&s.claim(true)&&!s.claim(true));
 assert(s.place(s.state().version(),Side::Pass,100,true,0)==Status::Applied&&w.localStack()==900);
 assert(s.reservedGross()==200&&s.busy());
 unsigned rolls=0;auto draw=[&]{++rolls;return Dice{2,2};};
 assert(s.roll(s.state().version(),true,0,draw)==Status::Applied&&s.state().point()==4);
 assert(s.undo(s.state().version(),true,0)==Status::Locked);
 s.leave();assert(s.busy()&&s.reservedGross()==200);
 assert(s.roll(s.state().version(),true,0,draw)==Status::Unavailable&&rolls==1);
 assert(s.claim(true));
 const auto v=s.state().version();w.reject=true;
 assert(s.roll(v,true,0,draw)==Status::Unavailable&&s.state().version()==v&&w.localStack()==900);
 w.reject=false;
 assert(s.roll(v,true,0,draw)==Status::Applied&&w.localStack()==1100&&w.prizes.n==17);
 assert(s.roll(v,true,0,draw)==Status::Stale);
 assert(s.place(s.state().version(),Side::Pass,25,true,1000000)==Status::BalanceLimit);
 w.active=true;assert(s.place(s.state().version(),Side::Pass,25,true,0)==Status::Unavailable);
 w.active=false;assert(s.place(s.state().version(),Side::DontPass,25,true,0)==Status::Applied);
 assert(s.cancel(0)==Status::Applied&&w.localStack()==1100&&w.prizes.n==17);
 s.leave();assert(!s.busy());
 std::cout<<"Craps solo wallet adapter PASS (real wallet arithmetic, test owner API stand-in): point lock, away escrow, rejected commit rollback, stale, exclusive poker, no ticket changes\n";
}
