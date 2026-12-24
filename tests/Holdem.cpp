#include "Holdem.h"
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <set>

using namespace Poker3D;
static void check(bool pass, const char* what) {
    if(!pass) { std::cerr << what << '\n'; std::exit(1); }
}
static int chips(const Holdem& g) {
    int n=g.pot();
    for(const auto& p : g.players) n+=p.stack;
    return n;
}
int main() {
    Holdem g;
    check(g.startHand(41) && g.dealer==0 && g.actor==3, "four-way opening order");
    check(g.players[1].bet==5 && g.players[2].bet==10 && chips(g)==4000, "5/10 blinds");
    check(!g.startHand(1) && !g.act(0,Action::Call) && !g.act(3,Action::Check), "reject invalid acts");
    check(g.minRaiseTo()==20 && !g.act(3,Action::Raise,19), "minimum preflop raise");
    check(g.act(3,Action::Call) && g.act(0,Action::Call) && g.act(1,Action::Call),
          "preflop callers clockwise");
    check(g.actor==2 && g.act(2,Action::Check), "big blind gets option");
    check(g.street==Street::Flop && g.boardCount==3 && g.actor==1, "flop and first postflop actor");
    const std::array<Street,3> streets{Street::Flop,Street::Turn,Street::River};
    for(unsigned s=0;s<streets.size();++s) {
        check(g.street==streets[s] && g.boardCount==s+3 && g.actor==1, "3/1/1 board progression");
        for(int i : {1,2,3,0}) check(g.act(i,Action::Check), "postflop clockwise checks");
        check(chips(g)==4000, "conserve chips through street");
    }
    check(g.showdown && g.street==Street::Complete && g.actor==-1, "showdown completed");
    check(std::accumulate(g.payouts.begin(),g.payouts.end(),0)==40,"showdown pot paid");
    std::set<unsigned> unique;
    const auto addCard=[&](Card c){unique.insert(c.suit*13+c.rank-2);};
    for(auto c:g.board) addCard(c);
    for(const auto& p:g.players) for(auto c:p.hole) addCard(c);
    check(unique.size()==13,"no duplicate dealt cards");
    check(g.startHand(41) && g.dealer==1 && g.actor==0, "dealer rotates");
    check(g.act(0,Action::Fold) && g.act(1,Action::Fold) && g.act(2,Action::Fold) &&
          !g.showdown && g.payouts[3]==15 && chips(g)==4000, "fold awards without revealing board");

    Holdem headsUp;
    headsUp.players[1].stack=0; headsUp.players[3].stack=0;
    check(headsUp.startHand(2) && headsUp.dealer==0 && headsUp.actor==0 &&
          headsUp.players[0].bet==5 && headsUp.players[2].bet==10,"heads-up button posts small blind");
    check(headsUp.act(0,Action::Call) && headsUp.act(2,Action::Check) &&
          headsUp.actor==2 && headsUp.street==Street::Flop,"heads-up big blind acts first postflop");

    Holdem shortRaise;
    shortRaise.players[0].stack=40;
    check(shortRaise.startHand(3) && shortRaise.act(3,Action::Raise,30) &&
          shortRaise.act(0,Action::Raise,40), "allow short all-in");
    check(shortRaise.act(1,Action::Call) && shortRaise.act(2,Action::Call) &&
          shortRaise.actor==3 && !shortRaise.canRaise() &&
          !shortRaise.act(3,Action::Raise,60) && shortRaise.act(3,Action::Call),
          "short raise does not reopen prior raiser");

    Holdem side;
    for(int i=0;i<4;++i) side.players[i].stack=std::array{30,60,100,100}[i];
    check(side.startHand(1) && side.act(3,Action::Raise,100) && side.act(0,Action::Call) &&
          side.act(1,Action::Call) && side.act(2,Action::Call),"four-way different-size all-ins");
    check(side.showdown && side.boardCount==5 && chips(side)==290, "all-in runs board and conserves chips");
    // Seed 1: 9-9-5-4-2 board. Seat 0's nines and fours win the
    // main pot; seat 1's nines and twos win the first side pot;
    // seat 2's ace kicker wins the last side pot against seat 3.
    check(side.payouts==std::array{120,90,80,0},"distinct winners for all three side-pot layers");
    const Card a{14,0}, b{2,1}, c{3,2}, d{4,0}, e{5,1}, f{6,2}, k{13,3};
    check(Holdem::rankSeven({a,b,c,d,e,f,k}) > Holdem::rankSeven({a,b,c,d,e,{9,0},k}),"six-high straight outranks wheel");
    check(Holdem::rankSeven({a,b,c,d,e,{9,0},k}) > Holdem::rankSeven({a,b,c,{2,0},e,{9,0},k}),"wheel is recognized");
    check(Holdem::rankSeven({{a,{14,1},{14,2},{13,0},{13,1},{13,2},{3,0}}}) >
          Holdem::rankSeven({{{13,3},{13,0},{13,1},{14,1},{14,2},{12,2},{3,0}}}),"two triples use the better full house");
    std::cout << "Holdem focused rules checks passed.\n";
}
