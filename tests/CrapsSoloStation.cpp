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

 // Actual standing key edges reach every new category, using denomination
 // multiples, precise live balances, partial resolution and return-to-walk.
 Wallet w2;CrapsSolo::Station expanded(w2);D next{2,2};unsigned rolls=0;
 auto run=[&](K k={},bool permit=true){expanded.update(k,permit,0,true,0,[&]{++rolls;return next;});};
 auto tap=[&](K k){run();run(k);};
 run({.enter=true});tap({.right=true});tap({.right=true});tap({.right=true});
 assert(expanded.selected()==CrapsSolo::Bet::Field);tap({.place=true});assert(w2.localStack()==995);
 tap({.roll=true});assert(expanded.state().point()==4&&w2.localStack()==1005&&rolls==1);
 tap({.left=true});assert(expanded.selected()==CrapsSolo::Bet::Come);tap({.place=true});
 next={3,3};tap({.roll=true});assert(expanded.state().come(6)==5&&w2.localStack()==1000);
 tap({.right=true});tap({.right=true});assert(expanded.selected()==CrapsSolo::Bet::Place4);
 tap({.place=true});assert(expanded.state().amount(CrapsSolo::Bet::Place4)==25&&w2.localStack()==975);
 tap({.enter=true});assert(!expanded.active()&&expanded.busy());tap({.enter=true});assert(expanded.active());
 next={2,2};tap({.roll=true});assert(!expanded.state().point()&&w2.localStack()==1020);
 next={3,3};tap({.roll=true});assert(expanded.state().come(6)==0&&w2.localStack()==1030);
 tap({.remove=true});assert(w2.localStack()==1055&&!expanded.state().hasWagers());
 tap({.enter=true});assert(!expanded.active()&&!expanded.busy()&&w2.prizes.value==17);
 // Field-only loss establishes a point; no wager is necessary to
 // finish it, even after leave/reclaim. Idle come-out consumes no RNG.
 Wallet w3;CrapsSolo::Station free(w3);D freeDice{3,3};unsigned freeDraws=0;
 auto f=[&](K k={}){free.update(k,true,0,true,0,[&]{++freeDraws;return freeDice;});};
 auto ftap=[&](K k){f();f(k);};
 f({.enter=true});ftap({.roll=true});assert(!freeDraws);
 ftap({.right=true});ftap({.right=true});ftap({.right=true});ftap({.place=true});ftap({.roll=true});
 assert(freeDraws==1&&free.state().point()==6&&!free.state().hasWagers()&&w3.localStack()==995);
 ftap({.enter=true});assert(!free.active()&&!free.busy());ftap({.enter=true});assert(free.active());
 assert(free.notice()=="ENTER: free point roll");
 freeDice={2,3};ftap({.roll=true});assert(free.state().point()==6&&freeDraws==2&&w3.localStack()==995);
 freeDice={3,3};ftap({.roll=true});assert(free.state().point()==0&&freeDraws==3&&w3.localStack()==995&&free.notice()=="No bets settled");
 ftap({.roll=true});assert(freeDraws==3&&w3.localStack()==995&&w3.prizes.value==17);
 // Posted rules are available with zero stake and cannot trigger money actions.
 Wallet w4;CrapsSolo::Station posted(w4);unsigned postedDraws=0;
 auto pr=[&](K k={}){posted.update(k,true,0,true,0,[&]{++postedDraws;return D{2,2};});};
 pr({.enter=true});pr();pr({.pass=true,.roll=true,.rules=true});
 assert(posted.rulePage()==1&&w4.localStack()==1000&&!postedDraws);
 pr();pr({.left=true,.place=true});assert(posted.rulePage()==CrapsSolo::rulePageCount);
 pr();pr({.roll=true,.right=true});assert(posted.rulePage()==1&&!postedDraws);
 for(unsigned i=2;i<=CrapsSolo::rulePageCount;++i){pr();pr({.right=true});assert(posted.rulePage()==i);}
 pr();pr({.place=true,.rules=true});assert(!posted.rulePage()&&w4.localStack()==1000);
 pr({.place=true});assert(w4.localStack()==1000); // held through close
 pr();pr({.pass=true});assert(w4.localStack()==995);
 pr();pr({.rules=true});assert(posted.rulePage()==1);
 pr();pr({.leave=true});assert(!posted.active()&&!posted.rulePage()&&posted.busy());
 pr();pr({.enter=true});assert(posted.active()&&!posted.rulePage()&&w4.prizes.value==17);
 // Global R replay stays fenced until a focused physical release.
 CrapsSolo::RuleReplayFence replay;assert(replay.allow(false,true,true)); // flag-off ordinary R unchanged
 assert(!replay.allow(true,true,true));assert(!replay.allow(false,true,true));
 assert(!replay.allow(false,false,false));assert(!replay.allow(false,true,true));
 assert(!replay.allow(false,true,false));assert(replay.allow(false,true,true));
 std::cout<<"Craps solo standing controls PASS: neutral entry and release, edge-only actions, ambiguous key rejection, point lock, leave/resume escrow, wrong stand leave, exact win and push, unchanged tickets\n";
}
