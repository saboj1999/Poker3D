#include "BlackjackSoloClock.h"
#include "BaccaratRules.h"
#include <cassert>
#include <iostream>
int main(){
    using Poker3D::BlackjackRound;
    using Poker3D::BlackjackSoloClock;
    auto deck=BlackjackRound::shuffled(31);
    auto nextPosition=deck.begin();
    for(auto c:std::initializer_list<Poker3D::Card>{{5,0},{10,0},{6,0},{6,1},{10,1}}){
        const auto where=std::find(nextPosition,deck.end(),c);
        assert(where!=deck.end());
        std::iter_swap(nextPosition++,where);
    }
    unsigned deals=0;
    const auto next=[&]{++deals;return deck;};
    int wallet=1000;BlackjackRound hand;BlackjackSoloClock play;
    play.seated(0,hand);
    assert(play.seconds(1)==15 && play.open());
    assert(!play.tick(15000,wallet,hand,next).dealt && !play.open() && deals==0); // Empty window.
    assert(play.accept(15200,10,wallet,hand) && wallet==990 && play.pending()==10);
    assert(!play.accept(15201,10,wallet,hand));
    play.left(16000);
    assert(!play.tick(30199,wallet,hand,next).dealt);
    assert(play.tick(30200,wallet,hand,next).dealt && deals==1 &&
           hand.phase()==BlackjackRound::Phase::Playing && play.pending()==0 && wallet==990);
    assert(hand.dealerCardCount()==1 && hand.dealerCard(1).rank==0);
    play.seated(36000,hand);
    assert(!play.tick(45999,wallet,hand,next).settled);
    play.left(47000);
    assert(!play.tick(76999,wallet,hand,next).settled);
    assert(play.tick(77000,wallet,hand,next).settled && hand.phase()==BlackjackRound::Phase::Result);
    const int settled=wallet;
    assert(!play.tick(80000,wallet,hand,next).settled && wallet==settled && deals==1);
    using namespace Poker3D::Baccarat;
    Table t(Rules{.bettingMs=5000});
    unsigned bDeals=0;int bWallet=100;
    auto w=[&](std::int64_t n){bWallet+=static_cast<int>(n);return true;};
    auto bank=[&]{++bDeals;Deal d;d.winner=Choice::Banker;return d;};
    assert(t.openEmpty(0) && t.seconds(1)==5);
    t.advance(5000,w,bank); assert(t.stage()==Stage::Waiting && bDeals==0);
    assert(t.bet(Choice::Banker,20,6000,w) && t.seconds(6001)==5);
    t.advance(11000,w,bank);t.advance(11001,w,bank);
    assert(t.paid() && t.returned()==39 && bWallet==119 && bDeals==1);
    std::cout<<"Solo casino timing PASS: fresh fifteen-second blackjack windows, empty expiry, one accepted debit, masked deal, rejoin before 30s, exactly-once away Stand and payout.\n";
}
