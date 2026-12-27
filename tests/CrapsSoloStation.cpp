#include "CrapsSoloStation.h"
#include "SoloExternalPokerWallet.h"
#include <cassert>
#include <iostream>
struct Wallet {
 Poker3D::SoloExternalPokerWallet ledger;
 struct Prizes {int value=17;int tickets(){return value;}} prizes;
 int chips=1000;bool hand=false;
 int localStack()const{return ledger.balance(chips);}
 bool handActive()const{return hand;}
 Prizes& soloPrizes(){return prizes;}
 bool applyRouletteBalance(int next,int tickets){
  if(!ledger.set(chips,next,hand,false))return false;
  prizes.value=tickets;return true;
 }
};
int main(){
 using namespace Poker3D;
 Wallet w; CrapsSolo::Station station(w);
 using K=CrapsSolo::Keys; using D=CrapsRound::Dice;
 unsigned draws=0; D dice{2,2};
 auto step=[&](K keys={},bool allowed=true,std::optional<unsigned> near=0,bool aimed=true){
  station.update(keys,allowed,near,aimed,0,[&]{++draws;return dice;});
 };
 step({.enter=true},false);assert(!station.active());
 step();step({.enter=true,.pass=true});assert(station.active()&&w.localStack()==1000&&station.consumeEnter());
 step({.enter=true,.pass=true});assert(w.localStack()==1000);
 step();step({.increase=true});assert(station.amount()==10);
 step();step({.pass=true,.roll=true});assert(w.localStack()==1000&&draws==0);
 step();step({.pass=true});assert(w.localStack()==990&&station.busy());
 step({.pass=true});assert(w.localStack()==990);
 step();step({.roll=true});assert(draws==1&&station.state().point()==4);
 step();step({.undo=true});assert(w.localStack()==990);
 step();step({.enter=true});assert(!station.active()&&station.busy()&&station.consumeEnter());
 step({.enter=true});assert(!station.active()&&station.consumeEnter());
 step({},true,std::nullopt);assert(!station.consumeEnter()&&station.busy());
 step({.enter=true},true,0,false);assert(!station.active());
 step();step({.enter=true});assert(station.active());
 step();step({.roll=true});assert(w.localStack()==1010&&draws==2&&station.notice()=="Win +10");
 step();step({},true,1);assert(!station.active()&&!station.busy());
 step({.enter=true},true,1);assert(station.active());
 step({},true,1);step({.dont=true},true,1);assert(w.localStack()==1000);
 step({},false,1);assert(!station.active()&&station.busy());
 step({.enter=true},true,1);assert(station.active());
 dice={6,6};step({},true,1);step({.roll=true},true,1);assert(w.localStack()==1010&&station.notice()=="Even / push");
 assert(w.prizes.value==17);
 std::cout<<"Craps solo standing controls PASS: neutral entry and release, edge-only actions, ambiguous key rejection, point lock, leave/resume escrow, wrong stand leave, exact win and push, unchanged tickets\n";
}
