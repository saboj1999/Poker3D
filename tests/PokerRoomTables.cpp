#include "../src/RoomPokerTables.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::Phase2;
using namespace std::chrono_literals;
int main() {
    RoomPokerTables room(2);
    const auto t=RoomPokerTables::Clock::time_point{};
    using S=RoomPokerTables::Seat;
    RoomPokerTables::SeatMap seats{S{0,0},S{0,1},S{1,0},S{1,1}};
    const std::array<bool,capacity> connected{true,true,true,true};
    room.sync(connected,seats);
    assert(!room.updateAutoStart(t,42));
    assert(room.snapshot(0,0).countdownSeconds==15 && room.snapshot(2,1).countdownSeconds==15);
    seats[1].reset(); room.sync(connected,seats);
    assert(room.snapshot(0,0).countdownSeconds==0);
    assert(!room.updateAutoStart(t+14999ms,42));
    assert(room.updateAutoStart(t+15s,42));
    assert(!room.active(0) && room.active(1));
    seats[1]=S{0,1}; room.sync(connected,seats);
    assert(!room.updateAutoStart(t+15s,42));
    assert(room.snapshot(0,0).countdownSeconds==15);
    assert(countdownNotice(room.snapshot(2,0)).empty());
    seats[2].reset(); room.sync(connected,seats);
    assert(room.activeTable(2)==1u && !room.permitsSeatClaim(2,S{0,2}));
    assert(room.permitsSeatClaim(2,S{1,0}));
    seats[2]=S{1,0}; room.sync(connected,seats);
    assert(!room.updateAutoStart(t+29999ms,42));
    assert(room.updateAutoStart(t+30s,43) && room.active(0) && room.active(1));
    assert(!room.updateAutoStart(t+30s,43));
    const auto a=room.snapshot(0,0), b=room.snapshot(2,1);
    assert(a.players[0].inHand && a.players[1].inHand && !a.players[2].inHand && !a.players[3].inHand);
    assert(!b.players[0].inHand && !b.players[1].inHand && b.players[2].inHand && b.players[3].inHand);
    assert(room.snapshot(2,0).ownHole[0].rank==0 && room.snapshot(0,1).ownHole[0].rank==0);
    const auto bActor=room.snapshot(b.actor,1);
    assert(!room.submit(b.actor,{a.revision,Action::Fold,0},0));
    assert(room.submit(b.actor,{bActor.revision,Action::Fold,0},1));
    assert(!room.active(1) && room.active(0) && room.snapshot(0,0).revision==a.revision);
    assert(room.cashierState(2)->chips==room.snapshot(2,1).players[2].stack);
    seats[2].reset(); room.sync(connected,seats);
    assert(room.permitsSeatClaim(2,S{0,2}));
    const auto profile=[&](unsigned tableCount) {
        RoomPokerTables p(tableCount); p.sync(connected,{S{0,0},S{0,1},S{1,0},S{1,1}});
        p.updateAutoStart(t,42); p.updateAutoStart(t+15s,42);
        const auto from=RoomPokerTables::Clock::now();
        for(int i=0;i<100000;++i) {
            p.updateAutoStart(t+16s,42);
            if(p.snapshot(0,0).revision==0) std::abort();
        }
        return std::chrono::duration<double,std::micro>(RoomPokerTables::Clock::now()-from).count()/100000;
    };
    std::cout<<"P3D-007 PASS: fresh deadline, two disjoint active tables, no cross action or popup, shared chips, reservation. Host-only microseconds/tick: 1="<<profile(1)<<" 2="<<profile(2)<<std::endl;
}
