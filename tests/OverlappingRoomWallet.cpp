#include "RoomPokerTables.h"
#include "RouletteRound.h"
#include <array>
#include <cassert>
#include <iostream>
int main() {
    using namespace Poker3D;
    using namespace Poker3D::Phase2;
    namespace RR=RouletteRound;
    using S=RoomPokerTables::Seat;
    const std::array<bool,capacity> connected{true,true,false,false};
    const auto t=RoomPokerTables::Clock::time_point{};
    RoomPokerTables room;
    RoomPokerTables::SeatMap seats{S{0,0},S{0,1}};
    const auto balance=[&](int p){return room.cashierState(p)->chips;};
    assert(room.snapshot(0).street==Street::Idle);
    room.sync(connected,seats);
    assert(!room.updateAutoStart(t,42));
    assert(room.updateAutoStart(t+std::chrono::seconds(fullRoomDelaySeconds),42));
    const int actor=room.snapshot(0).actor;
    const int other=1-actor;
    const int actorStart=balance(actor);
    const int pot=room.snapshot(actor).pot;
    const int toCall=room.snapshot(actor).toCall;
    const auto raiseMax=room.snapshot(actor).raiseToMax;
    seats[actor].reset();
    room.sync(connected,seats);
    assert(room.activeTable(actor)==0u && room.snapshot(actor).ownHole[0].rank==0);
    auto wallet=RR::Wallet{static_cast<unsigned>(actorStart),0};
    RR::Table roulette;
    assert(roulette.open(1) && roulette.place(2,actor,0,25,wallet));
    assert(room.setRouletteChips(actor,static_cast<int>(wallet.chips)));
    const auto afterDebit=room.snapshot(actor);
    assert(afterDebit.actor==actor && afterDebit.pot==pot && afterDebit.toCall==toCall &&
           afterDebit.raiseToMax==raiseMax-25 && balance(actor)==actorStart-25);
    assert(!room.setRouletteChips(actor,0) && balance(actor)==actorStart-25);
    assert(!room.submit(actor,{afterDebit.revision,Action::Call,0}));
    seats[actor]=S{0,actor}; room.sync(connected,seats);
    assert(!room.setRouletteChips(actor,actorStart-26)); // no debit seated in poker
    assert(room.submit(actor,{room.snapshot(actor).revision,Action::Call,0}));
    assert(balance(actor)==actorStart-25-toCall);
    assert(roulette.tick(2+RR::BettingMs));
    std::array<RR::Wallet,4> wallets{};
    wallets[actor].chips=static_cast<unsigned>(balance(actor));
    assert(roulette.settle("00",wallets) && !roulette.settle("00",wallets));
    assert(room.setRouletteChips(actor,static_cast<int>(wallets[actor].chips)));
    const int credited=actorStart-25-toCall+25*36;
    assert(balance(actor)==credited);
    assert(room.snapshot(actor).players[actor].stack==credited);
    assert(room.submit(other,{room.snapshot(other).revision,Action::Fold,0}));
    assert(balance(actor)==credited+pot+toCall);

    RoomPokerTables allin;
    allin.sync(connected,seats);
    assert(!allin.updateAutoStart(t,42));
    assert(allin.updateAutoStart(t+std::chrono::seconds(fullRoomDelaySeconds),42));
    const auto before=allin.snapshot(actor);
    assert(before.actor==actor && allin.submit(actor,{before.revision,Action::Raise,before.raiseToMax}));
    assert(allin.cashierState(actor)->chips==0);
    assert(allin.setRouletteChips(actor,80)); // wallet-only; remains all-in
    const auto decision=allin.snapshot(other);
    assert(decision.actor==other && !decision.canRaise);
    assert(allin.submit(other,{decision.revision,Action::Call,0}));
    assert(!allin.active() && allin.snapshot(actor).street==Street::Complete);
    const auto paid=allin.snapshot(actor).players[actor].payout;
    assert(allin.cashierState(actor)->chips==80+paid);
    assert(allin.cashierState(actor)->chips+allin.cashierState(other)->chips==2080);
    std::cout<<"Overlapping wallet: accepted away wager, no last-chip debit, current poker limits, reseated payout, no all-in resurrection, exact conservation.\n";
}
