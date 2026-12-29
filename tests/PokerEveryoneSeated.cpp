#include "RoomPokerTables.h"
#include "RouletteRound.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::Phase2;
using namespace std::chrono_literals;
int main() {
    const auto now=RoomPokerTables::Clock::time_point{};
    using Seat=RoomPokerTables::Seat;
    for(int size=2;size<=4;++size) for(unsigned table=0;table<2;++table) {
        RoomPokerTables room(2);
        RoomPokerTables::SeatMap seats{};
        std::array<bool,capacity> peers{};
        for(int p=0;p<size;++p) {peers[p]=true;seats[p]=Seat{table,p};}
        room.sync(peers,seats);
        assert(!room.updateAutoStart(now,42));
        assert(room.snapshot(0,table).countdownSeconds==5 && !room.active(table));
        assert(!room.updateAutoStart(now+4999ms,42));
        assert(room.snapshot(size-1,table).countdownSeconds==1);
        assert(room.updateAutoStart(now+5s,42));
        const auto snap=room.snapshot(0,table);
        assert(room.active(table) && !room.active(1-table) && snap.handId==1 && snap.countdownSeconds==0);
        assert(!room.updateAutoStart(now+5s,43) && room.snapshot(0,table).handId==1);
        // Fold down to one player, then confirm there is also a gap between hands.
        while(room.active(table)) {
            const auto state=room.snapshot(0,table);
            assert(room.submit(state.actor,{state.revision,Action::Fold,0},table));
        }
        assert(!room.updateAutoStart(now+6s,43));
        assert(room.snapshot(0,table).countdownSeconds==5);
        seats[size-1].reset();
        room.sync(peers,seats);
        assert(!room.updateAutoStart(now+8s,43) && room.snapshot(0,table).countdownSeconds==3);
        assert(!room.updateAutoStart(now+10999ms,43) && room.snapshot(0,table).countdownSeconds==1);
        const bool restarted=room.updateAutoStart(now+11s,43);
        assert(restarted==(size>2) && room.snapshot(0,table).countdownSeconds==0);
        if(restarted) assert(!room.snapshot(size-1,table).players[size-1].inHand);
        else {
            seats[size-1]=Seat{table,size-1};
            room.sync(peers,seats);
            assert(!room.updateAutoStart(now+12s,43) && room.snapshot(0,table).countdownSeconds==5);
        }
    }
    RoomPokerTables partial(2);
    partial.sync({true,true,true,false},{Seat{0,0},Seat{0,1},std::nullopt,std::nullopt});
    assert(!partial.updateAutoStart(now,42) && partial.snapshot(0).countdownSeconds==15);
    partial.sync({true,true,true,false},{Seat{0,0},Seat{0,1},Seat{0,2},std::nullopt});
    assert(!partial.updateAutoStart(now+2s,42) && partial.snapshot(0).countdownSeconds==5);
    partial.peerDisconnected(2);
    assert(!partial.updateAutoStart(now+6s,42) && partial.snapshot(0).countdownSeconds==1);
    assert(partial.updateAutoStart(now+7s,42) && partial.snapshot(0).countdownSeconds==0);
    RouletteRound::Table roulette;
    RouletteRound::Wallet wallet{1000,0};
    assert(roulette.open(100) && roulette.snapshot(900).phase==RouletteRound::Phase::Waiting);
    assert(roulette.place(1000,0,0,5,wallet));
    assert(roulette.place(1000,1,1,5,wallet) && roulette.place(1000,2,2,5,wallet));
    assert(roulette.snapshot(1000).remainingMs==15000);
    assert(!roulette.tick(15999) && roulette.tick(16000));
    std::cout<<"PASS: both poker tables keep initial 5-second and fold result 5-second deadlines when a player stands or disconnects, skip the deal below minimum, and leave roulette at 15 seconds.\n";
}
