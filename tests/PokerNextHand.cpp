#include "HostPokerFrame.h"
#include "TableSeatWire.h"
#include <cassert>
#include <chrono>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::Phase2;
using namespace std::chrono_literals;
using Clock=HostTable::Clock;
constexpr auto zero=Clock::time_point{};
static void finish(RoomPokerTables& room,unsigned t){
    unsigned steps=0;
    while(room.active(t)){
        auto s=room.snapshot(0,t);
        assert(s.actor>=0 && ++steps<30);
        assert(room.submit(s.actor,{s.revision,s.toCall ? Action::Call:Action::Check,0},t));
    }
    assert(room.snapshot(0,t).street==Street::Complete);
}
static NextHand::Request intent(NextHand::Status v){return {v.table,v.hand,v.epoch};}
int main(){
    RoomPokerTables room(2);
    std::array<bool,capacity> peers{true,true,true,true};
    RoomPokerTables::SeatMap seat{RoomPokerTables::Seat{0,0},RoomPokerTables::Seat{0,1},
        RoomPokerTables::Seat{0,2},std::nullopt};
    room.sync(peers,seat);
    assert(!room.updateAutoStart(zero,42));
    assert(room.updateAutoStart(zero+15s,42));
    assert(!room.nextHandStatus(0,0).localEligible);
    assert(!room.submitReady(0,{0,1,1}));
    finish(room,0);
    const auto done=zero+16s;
    assert(!room.updateAutoStart(done,43));
    auto s=room.nextHandStatus(0,0);
    assert(s.localEligible && s.eligible==3 && s.ready==0 && !s.open);
    assert(!room.submitReady(0,intent(s)));
    assert(!room.updateAutoStart(done+5999ms,43));
    assert(!room.submitReady(0,intent(s)));
    assert(!room.updateAutoStart(done+6s,43));
    auto a=room.nextHandStatus(0,0),b=room.nextHandStatus(1,0),c=room.nextHandStatus(2,0);
    assert(a.open&&b.open&&c.open&&a.epoch==b.epoch&&a.epoch==c.epoch);
    assert(NextHand::forPresentation(a,false)==a&&!NextHand::forPresentation(a,true));
    const auto completed=TableSeatWire::encodeSnapshot(0,room.snapshot(0,0));
    const auto wallet0=room.cashierState(0)->chips,wallet1=room.cashierState(1)->chips;
    assert(!room.nextHandStatus(3,0).localEligible);
    assert(!room.submitReady(3,intent(a)));
    assert(!room.submitReady(0,{1,a.hand,a.epoch}));
    assert(!room.submitReady(1,{0,a.hand+1,a.epoch}));
    assert(!room.submitReady(1,{0,a.hand,a.epoch+1}));
    assert(room.submitReady(0,intent(a))&&!room.submitReady(0,intent(a)));
    // Other clients vote from the same status epoch, not a globally changing betting revision.
    assert(room.submitReady(1,*NextHand::decodeRequest(NextHand::encode(intent(b)))));
    assert(room.nextHandStatus(0,0).voted && room.nextHandStatus(2,0).ready==2);
    assert(TableSeatWire::encodeSnapshot(0,room.snapshot(0,0))==completed);
    assert(room.cashierState(0)->chips==wallet0&&room.cashierState(1)->chips==wallet1);
    assert(!room.updateAutoStart(done+7s,43));
    assert(room.submitReady(2,intent(c)));
    assert(room.nextHandStatus(1,0).ready==3 && !room.active(0));
    assert(room.updateAutoStart(done+7s,43)&&room.active(0));
    assert(room.snapshot(0,0).handId==2&&!room.nextHandStatus(0,0).open);
    assert(!room.submitReady(0,intent(a)));
    finish(room,0);
    auto second=done+8s;
    assert(!room.updateAutoStart(second,44));
    assert(!room.updateAutoStart(second+6s,44));
    auto prior=room.nextHandStatus(0,0);
    assert(room.submitReady(0,intent(prior))&&room.submitReady(1,intent(prior)));
    // A departure cannot turn existing votes into accidental unanimous readiness.
    seat[2].reset();room.sync(peers,seat);
    assert(room.nextHandStatus(0,0).ready==0);
    assert(!room.updateAutoStart(second+7s,44));
    auto repl=room.nextHandStatus(0,0);
    assert(repl.open&&repl.eligible==2&&repl.epoch!=prior.epoch&&!room.submitReady(1,intent(prior)));
    // Re-seating the same slot also invalidates prior intentions.
    seat[2]=RoomPokerTables::Seat{0,2};room.sync(peers,seat);
    assert(!room.updateAutoStart(second+7999ms,44));
    assert(!room.submitReady(1,intent(repl)));
    auto next=room.nextHandStatus(0,0);
    assert(room.submitReady(0,intent(next)));
    // Pending wallet reservation blocks early deals; old intent invalidated.
    std::array<bool,capacity> pending{};pending[1]=true;
    assert(!room.updateAutoStart(second+7999ms,44,pending));
    assert(!room.nextHandStatus(0,0).open&&!room.submitReady(1,intent(next)));
    assert(!room.updateAutoStart(second+9s,44));
    auto resumed=room.nextHandStatus(0,0);
    assert(resumed.open&&resumed.ready==0);
    // No vote from older clients: preserve the ordinary countdown fallback.
    assert(!room.updateAutoStart(second+16999ms,44));
    assert(room.updateAutoStart(second+17s,44)&&room.active(0));
    // Full-room ordinary showdown 8s result timer with six-second minimum.
    RoomPokerTables full(2);
    seat[3]=RoomPokerTables::Seat{0,3};full.sync(peers,seat);
    assert(!full.updateAutoStart(zero,10)&&full.updateAutoStart(zero+5s,10));
    finish(full,0);
    assert(!full.updateAutoStart(zero+6s,11)&&!full.updateAutoStart(zero+11999ms,11));
    assert(!full.nextHandStatus(0,0).open);
    assert(!full.updateAutoStart(zero+12s,11));
    auto f=full.nextHandStatus(0,0);
    for(int p=0;p<4;++p)assert(full.submitReady(p,intent(f)));
    // Queued Leave completion happens before new deal and resets unanimity.
    assert(!advanceHostPokerFrame(full,zero+12s,[&](auto active){
        assert(!active(0)); seat[3].reset();full.sync(peers,seat);
    },11));
    assert(!full.active(0)&&full.nextHandStatus(0,0).ready==0);
    assert(full.updateAutoStart(zero+14s,11));
    // Two simultaneous tables: no cross-table vote transfer.
    RoomPokerTables both(2);
    seat={RoomPokerTables::Seat{0,0},RoomPokerTables::Seat{0,1},RoomPokerTables::Seat{1,0},RoomPokerTables::Seat{1,1}};
    both.sync(peers,seat);assert(!both.updateAutoStart(zero,31));assert(both.updateAutoStart(zero+15s,31));
    finish(both,0);finish(both,1);
    both.updateAutoStart(zero+16s,32);both.updateAutoStart(zero+22s,32);
    auto t0=both.nextHandStatus(0,0),t1=both.nextHandStatus(2,1);
    assert(t0.open&&t1.open&&!both.submitReady(2,intent(t0))&&!both.submitReady(0,intent(t1)));
    assert(both.submitReady(0,intent(t0))&&both.submitReady(1,intent(t0)));
    assert(both.updateAutoStart(zero+22s,32)&&both.active(0)&&!both.active(1));
    assert(both.nextHandStatus(2,1).ready==0);
    both.peerDisconnected(3);assert(!both.nextHandStatus(2,1).open&&!both.submitReady(2,intent(t1)));
    // Exact wire roundtrip and malformed/truncated/foreign packets.
    auto packet=NextHand::encode(t0);assert(NextHand::decodeStatus(packet)==t0);
    for(size_t n=0;n<packet.size();++n)assert(!NextHand::decodeStatus(std::string_view(packet).substr(0,n)));
    auto bad=packet;bad.back()=8;assert(!NextHand::decodeStatus(bad));
    bad=packet;bad[6]=4;assert(!NextHand::decodeStatus(bad));
    auto req=NextHand::encode(intent(t0));assert(NextHand::decodeRequest(req)==intent(t0));
    for(size_t n=0;n<req.size();++n)assert(!NextHand::decodeRequest(std::string_view(req).substr(0,n)));
    assert(!NextHand::decodeStatus(req)&&!NextHand::decodeRequest(packet));
    unsigned tag=0;Snapshot legacy;ActionRequest legacyAction;
    assert(!TableSeatWire::decodeSnapshot(packet,tag,legacy)&&!TableSeatWire::decodeAction(req,tag,legacyAction));
    const auto existing=TableSeatWire::encodeSnapshot(0,both.snapshot(0,0));
    assert(existing.size()==124&&TableSeatWire::decodeSnapshot(existing,tag,legacy));
    NextHand::KeyEdge edge;
    assert(!edge.poll(false,true)&&edge.poll(true,true)&&!edge.poll(true,true));
    assert(!edge.poll(true,false)&&!edge.poll(true,true)&&!edge.poll(false,true)&&edge.poll(true,true));
    // Modal opening can consume the edge without transmitting it; held key cannot vote on close.
    assert(!edge.poll(false,true));assert(edge.poll(true,true));assert(!edge.poll(true,true));
    std::cout<<"PASS: next-hand host vote, result dwell, early unanimity, legacy timer, hand/seat epoch, leave, disconnect, two tables, wallet coexistence, exact additive wire and raw key edges\n";
}
