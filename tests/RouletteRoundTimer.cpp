#include "RouletteRound.h"
#include <cassert>
#include <iostream>

int main() {
    namespace R=Poker3D::RouletteRound;
    R::Table host;
    std::array<R::Wallet,R::SeatCount> wallets{};
    wallets[0]={120,0}; wallets[1]={120,0};
    assert(host.open(100));
    const auto id=host.snapshot(100).roundId;
    assert(id && host.snapshot(100).phase==R::Phase::Waiting);
    assert(!host.tick(20'000) && host.snapshot(20'000).remainingMs==0);
    assert(!host.place(20'000,0,0,121,wallets[0]));
    assert(!host.place(20'000,0,R::rules.size(),1,wallets[0]));
    assert(host.snapshot(20'000).phase==R::Phase::Waiting && wallets[0].chips==120);
    assert(host.place(20'001,0,0,10,wallets[0]));
    assert(host.snapshot(20'001).remainingMs==R::BettingMs);
    assert(host.place(22'000,1,0,5,wallets[1]));
    assert(host.snapshot(22'000).remainingMs==13'001);
    assert(host.undo(22'001,0,wallets[0]));
    assert(host.snapshot(22'001).phase==R::Phase::Betting);
    assert(host.undo(22'002,1,wallets[1]));
    assert(host.snapshot(22'002).phase==R::Phase::Waiting && host.snapshot(22'002).roundId==id);
    assert(!host.tick(40'000) && host.snapshot(40'000).remainingMs==0);
    assert(wallets[0].chips==120 && wallets[1].chips==120);
    assert(host.place(45'000,0,0,2,wallets[0]));
    assert(!host.tick(59'999) && host.snapshot(59'999).remainingMs==1);
    assert(!host.undo(60'000,0,wallets[0]) && !host.place(60'000,1,1,2,wallets[1]));
    assert(host.tick(60'000) && !host.tick(60'001));
    assert(host.settle("00",wallets) && !host.settle("00",wallets));
    assert(wallets[0].chips==190 && wallets[0].tickets==3);
    assert(host.resetResult() && host.open(60'010));
    assert(host.snapshot(60'010).phase==R::Phase::Waiting);
    assert(host.cancel(wallets) && host.snapshot(60'011).phase==R::Phase::Idle);
    std::cout<<"ROULETTE_TIMER_PASS: no empty timer/spin, first accepted starts 15s, last undo re-arms, deadline and payout once\n";
}
