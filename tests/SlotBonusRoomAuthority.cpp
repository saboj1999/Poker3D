#include "../src/SlotBonusRoomAuthority.h"
#include "../src/SlotBonusUi.h"
#include "../src/SlotBonusWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace B=Slots::Bonus;namespace S=Slots;
int main(){
    Phase2::RoomPokerTables ledger(2);std::array<bool,4> online{true,true,false,false};Phase2::RoomPokerTables::SeatMap seats{};
    ledger.sync(online,seats);bool permitted=true;
    B::RoomAuthority room(ledger,[&](unsigned,unsigned){return permitted;},123);
    assert(room.attach(0,12345,1)&&room.attach(1,45678,1)&&!room.attach(2,12345,1));
    auto balance=[&](int p){return ledger.cashierState(p)->chips;};
    auto play=[&](unsigned p,S::Serial gen,B::Intent i,S::Time t){const auto bytes=B::Wire::encode({gen,i});auto decoded=B::Wire::decodeRequest(bytes);assert(decoded&&decoded->generation==gen);return room.consume(p,decoded->generation,decoded->value,t,[&]{return B::spec(i.machine).trigger[0];});};
    using enum B::Action;using enum B::Status;
    auto idle=*room.view(0,5,0);
    assert(play(0,1,{5,idle.round,0,1,Claim,0,0},0)==Applied&&room.held(0));
    auto own=*room.view(0,5,0);assert(own.own&&own.seat);
    assert(play(0,2,{5,own.round,own.seat,2,Spin,10,0},0)==Denied);
    assert(play(0,1,{5,own.round,own.seat,2,Spin,10,0},0)==Applied&&room.pending(0)&&balance(0)==990);
    assert(play(0,1,{5,own.round,own.seat,2,Spin,10,0},0)==Replay&&balance(0)==990);
    room.update(S::spinMs);auto preview=*room.view(0,5,S::spinMs);auto other=*room.view(1,5,S::spinMs);
    assert(preview.phase==B::Phase::Preview&&preview.visible[0]>=0&&!other.own&&other.visible[0]==-1&&!other.enabled[0]);
    {const auto ownBytes=B::Wire::encode({0,1,preview}),guestBytes=B::Wire::encode({1,1,other});
    assert(!ownBytes.empty()&&!guestBytes.empty()&&!B::Wire::decodeState(ownBytes,1,1)&&!B::Wire::decodeState(ownBytes,0,2));
    const auto decoded=B::Wire::decodeState(guestBytes,1,1);assert(decoded&&decoded->value.visible[0]==-1);
    for(size_t i=0;i<ownBytes.size();++i)assert(!B::Wire::decodeState(std::string_view(ownBytes).substr(0,i),0,1));
    other.visible[0]=1;assert(B::Wire::encode({1,1,other}).empty());
    auto old=ownBytes;old[3]=char(0x22);assert(!B::Wire::decodeState(old,0,1));}
    room.update(S::spinMs+B::previewMs);auto choose=*room.view(0,5,S::spinMs+B::previewMs);
    assert(choose.phase==B::Phase::Choosing&&choose.enabled[0]);auto before=balance(0);
    assert(play(0,1,{5,choose.round,choose.seat,3,Choose,0,preview.revision},S::spinMs+B::previewMs)==Stale);
    assert(play(0,1,{5,choose.round,choose.seat,4,Choose,0,choose.revision},S::spinMs+B::previewMs)==Applied);
    auto stage=*room.view(0,5,S::spinMs+B::previewMs);assert(stage.matchedSteps==1&&balance(0)==before);
    assert(play(0,1,{5,stage.round,stage.seat,5,Choose,0,stage.revision},S::spinMs+B::previewMs)==Applied);
    auto done=*room.view(0,5,S::spinMs+B::previewMs);assert(done.phase==B::Phase::Result&&!room.pending(0)&&balance(0)==990+int(done.gross));
    assert(play(0,1,{5,stage.round,stage.seat,5,Choose,0,stage.revision},S::spinMs+B::previewMs)==Replay);
    assert(room.stand(0,5000)&&!room.held(0));
    room.update(8000);
    auto row=*room.view(0,5,8000);assert(play(0,1,{5,row.round,0,6,Claim,0,0},8000)==Applied);
    own=*room.view(0,5,8000);assert(play(0,1,{5,own.round,own.seat,7,Spin,10,0},8000)==Applied&&room.pending(0));
    const int debited=balance(0);
    // Simulate a caller violating the exclusive-venue prerequisite; the
    // adapter must reject teardown and retain its old authenticated liability.
    seats[0]=Phase2::RoomPokerTables::Seat{0,0};ledger.sync(online,seats);
    assert(!room.depart(0,1,8001)&&room.held(0)&&room.pending(0)&&balance(0)==debited);
    assert(!room.attach(0,99999,2)&&!room.attach(1,12345,2));
    seats[0].reset();ledger.sync(online,seats);
    assert(room.depart(0,1,8002)&&!room.held(0)&&!room.pending(0));
    const int paid=balance(0);assert(paid>=debited&&paid<=debited+40);
    assert(!room.depart(0,1,8002)&&balance(0)==paid);
    ledger.peerDisconnected(0);ledger.sync(online,seats);
    assert(room.attach(0,99999,2)&&balance(0)==1000&&balance(1)==1000);
    assert(play(0,1,{5,row.round,own.seat,8,Choose,0,own.revision},8003)==Denied&&balance(0)==1000);
    std::cout<<"Actual shared room ledger bonus: debit, private memory preview, revision fence, exact final credit, teardown liability guard, stale/other identity rejection PASS\n";
}
