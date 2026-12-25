#include "../src/TableSeatWire.h"
#include "../src/PokerTableLayout.h"
namespace Wire = Poker3D::TableSeatWire;
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::Phase2;
using namespace std::chrono_literals;
int main() {
    constexpr auto layouts=std::array{pokerTableLayouts[0],PokerTableLayout{1,{2.7f,0,-2.8f}}};
    const auto& moved=layouts[1];
    static_assert(layouts[1].id==1);
    const auto stool=moved.seat(1).anchor;
    assert(glm::distance(stool,moved.world(PokerTableLayout::localSeats[1].anchor))<.0001f);
    assert(moved.acceptsClaim(1,stool) && !moved.acceptsClaim(1,pokerTableLayouts[1].seat(1).anchor));
    const auto fromPlayerSide=selectTableSeat(layouts,moved.world({-.43f,0,1.60f}),
                                             moved.world({-.43f,.75f,1.80f}),{0,0,-1});
    assert(fromPlayerSide && fromPlayerSide->table==1 && fromPlayerSide->stool==1);
    assert(!selectTableSeat(layouts,moved.world({-.43f,0,.24f}),
                            moved.world({-.43f,.75f,-1.5f}),{0,0,1}));
    assert(!selectTableSeat(layouts,moved.world({-.43f,0,2.23f}),
                            moved.world({-.43f,.75f,2.35f}),{0,0,-1}));
    const auto primaryUnchanged=selectTableSeat(layouts,layouts[0].seat(1).anchor,
                                               layouts[0].world({-.43f,.75f,1.80f}),{0,0,-1});
    assert(primaryUnchanged && primaryUnchanged->table==0 && primaryUnchanged->stool==1);
    RoomPokerTables room(2);
    const auto t=RoomPokerTables::Clock::time_point{};
    using S=RoomPokerTables::Seat;
    RoomPokerTables::SeatMap seats{S{0,0},S{0,1},S{1,0},S{1,1}};
    std::array<bool,capacity> connected{true,true,true,true};
    Wire::Authority authority;
    for(unsigned peer=0;peer<4;++peer) {
        unsigned seatKey=Wire::noSeat;
        assert(Wire::decodeRequest(Wire::encodeRequest(Wire::tag(peer/2,peer%2)),seatKey));
        assert(authority.change(peer,seatKey));
    }
    assert(Wire::table(authority.keys[2])==1 && Wire::stool(authority.keys[2])==0);
    auto invalid=authority.keys; invalid[3]=invalid[2];
    assert(Wire::encodeState(invalid).empty() && !authority.change(1,Wire::tag(1,0)));
    Wire::Map replica{};
    assert(Wire::decodeState(Wire::encodeState(authority.keys),replica) && replica==authority.keys);
    auto malformed=Wire::encodeState(replica); malformed.back()=malformed[malformed.size()-2];
    assert(!Wire::decodeState(malformed,replica));
    const auto primary=Wire::primaryProjection(replica);
    assert(primary[0]==0 && primary[1]==1 && primary[2]==Net::capacity);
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
    Snapshot received{};
    unsigned tableTag=99;
    const auto spectator=room.snapshot(0,1);
    assert(Wire::decodeSnapshot(Wire::encodeSnapshot(1,spectator),tableTag,received));
    assert(tableTag==1 && received.recipient==0 && received.ownHole[0].rank==0);
    auto badTag=Wire::encodeSnapshot(1,spectator); badTag[5]=2;
    assert(!Wire::decodeSnapshot(badTag,tableTag,received));
    ActionRequest act{};
    assert(Wire::decodeAction(Wire::encodeAction(0,{a.revision,Action::Fold,0}),tableTag,act));
    assert(!room.submit(b.actor,act,tableTag));
    assert(Wire::decodeAction(Wire::encodeAction(1,{bActor.revision,Action::Fold,0}),tableTag,act));
    assert(room.submit(b.actor,act,tableTag));
    assert(!room.active(1) && room.active(0) && room.snapshot(0,0).revision==a.revision);
    assert(room.cashierState(2)->chips==room.snapshot(2,1).players[2].stack);
    seats[2].reset(); room.sync(connected,seats);
    assert(room.permitsSeatClaim(2,S{0,2}));
    room.peerDisconnected(1);
    assert(authority.change(1,Wire::noSeat));
    connected[1]=false; seats[1].reset(); room.sync(connected,seats);
    assert(!room.active(0) && !room.snapshot(1,0).players[1].connected);
    connected[1]=true; room.sync(connected,seats);
    assert(!room.activeTable(1) && room.cashierState(1)->chips==initialStack);
    assert(Wire::decodeState(Wire::encodeState(authority.keys),replica) && replica[1]==Wire::noSeat);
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
