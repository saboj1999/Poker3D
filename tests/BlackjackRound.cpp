#include "Blackjack.h"
#include <cassert>
#include <initializer_list>
#include <iostream>
using R=Poker3D::BlackjackRound; using M=R::Move;using O=R::Outcome; using C=Poker3D::Card;
R::Deck rig(std::initializer_list<C> cards) {
 auto d=R::shuffled(17);std::size_t i=0;
 for(auto c:cards){auto it=std::find(d.begin()+i,d.end(),c);assert(it!=d.end());std::iter_swap(it,d.begin()+i++);}
 return d;
}
int main(){
 R g; int chips=100;
 assert(!g.start(9,chips,R::shuffled(2)) && chips==100);
 auto invalid=R::shuffled(12);invalid[1]=invalid[0];
 assert(!g.start(10,chips,invalid) && chips==100);
 assert(g.start(10,chips,rig({{14,0},{9,1},{13,0},{8,0}})));
 assert(chips==115 && g.net()==15 && g.hand(0).outcome==O::Natural);
 assert(!g.act(M::Stand,chips) && chips==115);
 assert(g.start(10,chips,rig({{10,0},{14,1},{9,0},{6,0}})));
 assert(chips==105 && g.dealerCardCount()==1 && g.dealerCard(1).rank==0);
 assert(g.act(M::Stand,chips));
 assert(g.dealerTotal()==17 && g.dealerCardCount()==2 && chips==125);
 assert(g.start(10,chips,rig({{5,0},{10,0},{6,0},{7,0},{10,1}})));
 assert(g.act(M::Double,chips) && g.hand(0).stake==20 && g.net()==20 && chips==145);
 assert(g.start(10,chips,rig({{8,0},{10,0},{8,1},{7,0},{13,0},{9,0}})));
 assert(g.act(M::Split,chips) && g.handCount()==2 && !g.legal(M::Split,chips));
 assert(g.act(M::Stand,chips) && g.active()==1);
 assert(g.act(M::Stand,chips) && g.hand(0).outcome==O::Won && g.hand(1).outcome==O::Push && chips==155);
 assert(g.start(10,chips,rig({{14,0},{10,0},{14,1},{7,0},{13,0},{9,0}})));
 assert(g.act(M::Split,chips) && g.phase()==R::Phase::Result && !g.hand(0).natural() && g.net()==20);
 assert(chips==175);
 assert(g.start(10,chips,rig({{10,0},{14,1},{8,0},{13,0}})));
 assert(g.phase()==R::Phase::Result && g.hand(0).outcome==O::Lost && chips==165);
 chips=10;
 assert(g.start(10,chips,rig({{8,0},{10,0},{8,1},{7,0},{13,0}})));
 assert(!g.act(M::Double,chips) && !g.act(M::Split,chips) && chips==0);
 g.standAndFinish(chips);assert(g.phase()==R::Phase::Result && chips==0);
 assert(g.dealerCardCount()==2);
 std::cout<<"Blackjack CPU PASS: wallet debit/payout, natural/push, soft 17, double/split, ace split, masking, rejection, settle on exit\n";
}
