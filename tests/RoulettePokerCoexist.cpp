#include "RoomPokerTables.h"
#include "RouletteWire.h"
#include "SoloExternalPokerWallet.h"
#include <cassert>
#include <chrono>
#include <iostream>
namespace R=Poker3D::RouletteRound;
namespace W=Poker3D::RouletteWire;
namespace P=Poker3D::Phase2;
using namespace std::chrono_literals;
void run(bool rouletteFirst) {
    P::RoomPokerTables room(2),control(2);
    using Seat=P::RoomPokerTables::Seat;
    P::RoomPokerTables::SeatMap seated{Seat{0,0},Seat{0,1}},standing=seated;
    standing[0].reset();
    constexpr std::array<bool,4> peers{true,true,false,false};
    auto start=P::RoomPokerTables::Clock::time_point{};
    for(auto* r:{&room,&control}) {
        r->sync(peers,seated);
        assert(!r->updateAutoStart(start,42) && r->updateAutoStart(start+5s,42));
    }
    room.sync(peers,standing);
    assert(room.activeTable(0)==0u && room.permitsSeatClaim(0,Seat{0,0})&&!room.permitsSeatClaim(0,Seat{1,0}));
    const auto balance=[&] {return room.cashierState(0)->chips;};
    assert(!room.rouletteDebitAllowed(0,0) && room.rouletteDebitAllowed(0,balance()-5));
    R::Wallet w{static_cast<unsigned>(balance()),16};
    R::Table r; W::HostGate gate;
    assert(gate.apply(0,W::command(1,0,W::Action::Sit,0),{true,true,true,false},1,r,w)==W::Result::Accepted);
    assert(r.open(1));
    const R::Exposure reserved{room.pendingPokerChipCeiling(0),3};
    assert(reserved.chips==R::chipLimit/2);
    assert(!R::fits({R::chipLimit/2,16},reserved,0,5000));
    assert(!R::fits({1000,R::ticketLimit-5},reserved,0,5,3));
    assert(gate.apply(0,W::command(2,1,W::Action::Place,W::noSeat,0,1),{true,true,true,false},2,r,w,reserved)==W::Result::Accepted);
    auto commit=[&](int value){std::array<std::optional<int>,4> next{};next[0]=value;return room.commitRouletteBalances(next);};
    assert(commit(int(w.chips)) && room.snapshot(0).pot==control.snapshot(0).pot);
    auto before=balance();
    std::array<std::optional<int>,4> invalid{before+1,0,std::nullopt,std::nullopt};
    assert(!room.commitRouletteBalances(invalid) && balance()==before);
    assert(gate.apply(0,W::command(3,0,W::Action::Stand),{true,true,true,false},3,r,w)==W::Result::Accepted);
    room.sync(peers,seated);
    auto poker=[&](P::RoomPokerTables& h) {
        const auto s=h.snapshot(0);
        assert(h.submit(s.actor,{s.revision,Poker3D::Action::Fold,0}) && !h.active());
    };
    auto roulette=[&] {
        assert(r.tick(15002));
        std::array<R::Wallet,4> wallets{{{static_cast<unsigned>(balance()),16}}};
        assert(r.settle("00",wallets) && wallets[0].tickets==19);
        assert(commit(int(wallets[0].chips)));
        assert(!r.settle("00",wallets));
    };
    if(rouletteFirst) {roulette();poker(room);}
    else {
        poker(room);
        const std::array<bool,4> pending{true,false,false,false};
        assert(!room.updateAutoStart(start+20s,42,pending)&&!room.updateAutoStart(start+100s,42,pending));
        assert(room.snapshot(0).countdownSeconds==0);
        roulette();
    }
    poker(control);
    assert(balance()==control.cashierState(0)->chips+175);
    assert(!room.updateAutoStart(start+100s,42) && room.snapshot(0).countdownSeconds==5);
}
int main() {
    run(false);run(true);
    Poker3D::SoloExternalPokerWallet w;
    int stack=100;
    assert(!w.set(stack,0,true,false)&&stack==100);
    assert(w.set(stack,185,true,false)&&stack==100&&w.balance(stack)==185);
    assert(w.set(stack,150,true,false)&&stack==100&&w.balance(stack)==150);
    assert(w.set(stack,20,true,false)&&stack==20&&w.balance(stack)==20);
    stack=0; // an actual poker all-in, not a roulette side effect
    assert(w.set(stack,300,true,false)&&stack==0&&w.balance(stack)==300);
    stack=120; // poker payout; separately parked 300 must not disappear
    w.release(stack);
    assert(stack==420&&w.balance(stack)==420);
    std::cout<<"PASS: standing/dealt poker can stake roulette; return/credit exact; both payout orders, atomic rejects, next-hand freeze, solo all-in isolation, cap and ticket headroom.\n";
}
