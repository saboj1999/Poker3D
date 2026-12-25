#include "RouletteWire.h"
#include <array>
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace R=RouletteRound;
namespace W=RouletteWire;
struct Station { R::Table round{}; W::HostGate gate; };
int main() {
    std::array<Station,2> stations{};
    R::Wallet wallet{1000,0};
    auto apply=[&](unsigned table,unsigned seq,W::Action action,R::ClockMs now,unsigned seat=W::noSeat,unsigned zone=W::noSeat,unsigned chip=0){
        auto& s=stations[table];
        auto cmd=W::command(seq,s.round.snapshot(now).roundId,action,seat,zone,chip,table);
        return s.gate.apply(0,cmd,{true,true,true,!W::canSitAtRoulette(stations,0,table)},now,s.round,wallet);
    };
    assert(apply(0,1,W::Action::Sit,1,0)==W::Result::Accepted && stations[0].round.open(1));
    assert(apply(0,2,W::Action::Place,25,W::noSeat,0,1)==W::Result::Accepted && wallet.chips==995);
    assert(apply(1,1,W::Action::Sit,26,0)==W::Result::Denied);
    assert(stations[0].round.tick(15025));
    assert(apply(0,3,W::Action::Stand,15026)==W::Result::Accepted);
    assert(apply(0,4,W::Action::Sit,15027,2)==W::Result::Accepted);
    assert(stations[0].round.snapshot(15027).staked[0]==5);
    assert(apply(0,5,W::Action::Stand,15028)==W::Result::Accepted);
    assert(apply(1,2,W::Action::Sit,15029,1)==W::Result::Accepted && stations[1].round.open(15029));
    assert(apply(1,3,W::Action::Place,15030,W::noSeat,1,1)==W::Result::Accepted);
    assert(stations[0].round.snapshot(15030).staked[0]==5 && stations[1].round.snapshot(15030).staked[0]==5);
    assert(apply(1,4,W::Action::Undo,15031)==W::Result::Accepted && wallet.chips==995);
    assert(stations[1].round.snapshot(15031).staked[0]==0);
    std::array<R::Wallet,R::SeatCount> wallets{wallet};
    assert(stations[0].round.settle("00",wallets) && !stations[0].round.settle("00",wallets));
    assert(wallets[0].chips==1175 && wallets[0].tickets==3);
    std::cout<<"PASS: mid-spin chair change, simultaneous table stakes, explicit undo, one away payout.\n";
}
