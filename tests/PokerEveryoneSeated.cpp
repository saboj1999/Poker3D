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
        assert(room.updateAutoStart(now,42));
        const auto snap=room.snapshot(0,table);
        assert(room.active(table) && !room.active(1-table) && snap.handId==1 && snap.countdownSeconds==0);
        assert(!room.updateAutoStart(now,43) && room.snapshot(0,table).handId==1);
        RoomPokerTables::SeatMap unused{};
        room.sync(peers,unused);
        assert(!room.updateAutoStart(now+1ms,43));
    }
    RoomPokerTables partial(2);
    partial.sync({true,true,true,false},{Seat{0,0},Seat{0,1},std::nullopt,std::nullopt});
    assert(!partial.updateAutoStart(now,42) && partial.snapshot(0).countdownSeconds==15);
    partial.sync({true,true,true,false},{Seat{0,0},Seat{0,1},Seat{1,0},std::nullopt});
    assert(!partial.updateAutoStart(now+1s,42) && partial.snapshot(0).countdownSeconds==14);
    partial.sync({true,true,true,false},{Seat{0,0},Seat{0,1},Seat{0,2},std::nullopt});
    assert(partial.updateAutoStart(now+2s,42) && partial.snapshot(0).countdownSeconds==0);
    RoomPokerTables single;
    single.sync({true,false,false,false},{Seat{0,0},std::nullopt,std::nullopt,std::nullopt});
    assert(!single.updateAutoStart(now,42));
    RouletteRound::Table roulette;
    RouletteRound::Wallet wallet{1000,0};
    assert(roulette.open(100) && roulette.snapshot(900).phase==RouletteRound::Phase::Waiting);
    assert(roulette.place(1000,0,0,5,wallet));
    assert(roulette.place(1000,1,1,5,wallet) && roulette.place(1000,2,2,5,wallet));
    assert(roulette.snapshot(1000).remainingMs==15000);
    assert(!roulette.tick(15999) && roulette.tick(16000));
    std::cout<<"PASS: 2-4 connected on either poker table deal immediately; split/standing rooms wait; roulette keeps 15 seconds.\n";
}
