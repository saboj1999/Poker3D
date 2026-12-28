#include "BubbleSolo.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
struct Wallet{int chips=1000;struct P{int tickets(){return 17;}} p;
 int localStack()const{return chips;}bool handActive()const{return false;}P& soloPrizes(){return p;}
 bool applyRouletteBalance(int n,int t){assert(t==17);chips=n;return true;}};
int main(){
 using namespace BubbleSolo;
 Wallet w;Machine m(w);unsigned draws=0;Dice d{3,3};auto draw=[&]{draws++;return d;};
 assert(m.enter(2,0,true));assert(m.view().phase==Phase::Waiting);m.tick(3000,draw);assert(!draws);
 auto v=m.state().version();assert(m.add(3001,v,Bet::Pass,5)==Status::Applied&&w.chips==995);
 assert(m.view().phase==Phase::Betting&&m.view().seconds==15&&!m.view().settledDice);
 m.tick(18000,draw);assert(m.view().phase==Phase::Betting);
 m.tick(18001,draw);assert(m.view().phase==Phase::Shooter&&m.view().shooter==2);
 assert(m.add(18002,m.state().version(),Bet::Field,5)==Status::Locked);
 assert(!m.shoot(1,18003));assert(m.shoot(2,18004));assert(!m.shoot(2,18005));
 m.tick(18903,draw);assert(!draws&&!m.view().settledDice);
 m.tick(18904,draw);assert(draws==1&&m.view().settledDice&&m.view().line==LineEvent::PointSet&&m.state().point()==6);
 m.tick(21404,draw);assert(m.view().phase==Phase::Betting&&m.state().hasWagers());
 m.leave(21405);assert(m.busy());m.tick(36404,draw);assert(m.view().phase==Phase::Rolling);m.tick(37304,draw);
 assert(draws==2&&m.view().line==LineEvent::PointMade&&w.chips==1005&&!m.state().hasWagers());
 assert(!m.busy());m.tick(39804,draw);assert(m.view().phase==Phase::Waiting);
 assert(m.enter(0,39805,true));assert(m.add(39806,m.state().version(),Bet::Field,5)==Status::Applied);
 d={3,3};m.tick(54806,draw);assert(m.view().phase==Phase::Rolling&&!m.view().shooter);
 m.tick(55706,draw);assert(w.chips==1000&&m.state().point()==6&&!m.state().hasWagers());
 m.tick(58206,draw);assert(m.freePoint(58207));m.tick(73207,draw);m.tick(74107,draw);
 assert(w.chips==1000&&m.view().line==LineEvent::PointMade&&!m.state().point()&&draws==4);
 assert(w.p.tickets()==17);
 Wallet w2;Machine m2(w2);unsigned n2=0;auto draw2=[&]{++n2;return Dice{3,3};};
 assert(m2.enter(0,0,true));assert(m2.add(1,m2.state().version(),Bet::Field,5)==Status::Applied);
 m2.tick(15001,draw2);m2.tick(15901,draw2);m2.tick(18401,draw2);
 assert(m2.freePoint(18402));m2.leave(18403);assert(m2.busy());m2.tick(33402,draw2);m2.tick(34302,draw2);
 assert(m2.view().phase==Phase::Result&&n2==2&&w2.chips==995&&!m2.busy());

 std::cout<<"Bubble electronic solo phase PASS: first-bet timer, locked wager gates, selected shooter/auto timeout, actual settlement, away single admitted roll, empty-point no debit, public result only after ledger commit.\n";
}
