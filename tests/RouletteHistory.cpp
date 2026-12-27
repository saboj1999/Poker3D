
#include "RouletteHistory.h"
#include "RouletteWire.h"
#include <cassert>
#include <iostream>

int main() {
    namespace R=Poker3D::RouletteRound;
    namespace W=Poker3D::RouletteWire;
    namespace H=Poker3D::RouletteHistory;
    R::Table round;
    H::History history;
    W::HostGate host;
    std::array<R::Wallet,R::SeatCount> balance{};
    balance[0]={1000,0};
    constexpr W::Admission nearSeat{true,true,true,false};
    auto cmd=[&](unsigned sequence,W::Action action,std::uint64_t roundId,unsigned seat=W::noSeat,unsigned zone=W::noSeat) {
        const auto wire=W::encode(W::command(sequence,roundId,action,seat,zone));
        const auto request=W::decodeCommand(wire);
        assert(request);
        return *request;
    };
    auto send=[&](W::Command c,R::ClockMs t){ return host.apply(0,c,nearSeat,t,round,balance[0]);};
    assert(send(cmd(1,W::Action::Sit,0,0),0)==W::Result::Accepted);
    assert(history.pockets()==H::empty && H::label(0)=="0" && H::label(37)=="00");
    const std::array<const char*,10> landed{"2","17","4","9","21","2","33","8","0","00"};
    for(unsigned i=0;i<landed.size();++i) {
        const R::ClockMs start=20'000*i+1;
        assert(round.open(start));
        const auto waiting=round.snapshot(start+1000);
        assert(waiting.phase==R::Phase::Waiting && waiting.remainingMs==0 && !history.append(waiting));
        auto frame=W::makeState(2*i+1,1,waiting,round,host,balance[1],{},history.pockets(),0,history.outcome());
        assert(W::decodeState(W::encode(frame))->history==history.pockets());
        auto place=cmd(i+2,W::Action::Place,waiting.roundId,W::noSeat,0);
        assert(send(place,start+1000)==W::Result::Accepted);
        assert(round.snapshot(start+1000).remainingMs==R::BettingMs);
        assert(!round.tick(start+1000+R::BettingMs-1));
        assert(round.tick(start+1000+R::BettingMs));
        assert(round.settle(landed[i],balance));
        const auto result=round.snapshot(start+1000+R::BettingMs);
        assert(history.append(result) && !history.append(result) && !round.settle(landed[i],balance));
        assert(history.pockets()[0]==result.pocket);
        const auto won=W::makeState(2*i+2,1,result,round,host,balance[1],{},history.pockets(),0,history.outcome());
        const auto packet=W::encode(won);
        W::Replica late;
        assert(late.accept(packet,1) && !late.accept(packet,2));
        assert(late.current()->history==history.pockets() && late.current()->outcome.round==history.outcome().round && late.current()->outcome.pocket==history.outcome().pocket);
        assert(round.resetResult());
    }
    constexpr H::Pockets expected{37,0,8,33,2,21,9,4};
    assert(history.pockets()==expected);
    auto next=round.snapshot(250000);
    assert(next.phase==R::Phase::Idle);
    auto idle=W::makeState(999,3,next,round,host,balance[3],{},history.pockets(),0,history.outcome());
    W::Replica lateIdle;
    assert(lateIdle.accept(W::encode(idle),3) && lateIdle.current()->history==expected && lateIdle.current()->outcome.round==history.outcome().round && lateIdle.current()->outcome.pocket==history.outcome().pocket);
    idle.history[1]=R::noPocket;
    assert(W::encode(idle).empty()); // rejects a gap in the replicated list
    auto legacy=W::encode(W::makeState(999,3,next,round,host,balance[3],{},history.pockets(),0,history.outcome()));
    legacy[3]=0x12;
    assert(!W::decodeState(legacy));
    std::cout<<"ROULETTE_HISTORY_PASS: ten settlements, newest eight (00 then 0), no duplicates, late join ready during Result or Idle.\n";
}
