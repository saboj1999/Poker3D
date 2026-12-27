#include "../src/SlotGame.h"
#include "../src/HostPokerFrame.h"
#include "../src/TableSeatWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace std::chrono_literals;
int main(){
    TableSeatWire::Authority seats;
    assert(seats.change(1,TableSeatWire::tag(1,0)));assert(seats.change(2,TableSeatWire::tag(1,1)));
    Phase2::RoomPokerTables router(2);
    const auto sync=[&]{
        Phase2::RoomPokerTables::SeatMap m{};
        for(unsigned p=0;p<Net::capacity;++p)if(seats.keys[p]<TableSeatWire::noSeat)
            m[p]=Phase2::RoomPokerTables::Seat{TableSeatWire::table(seats.keys[p]),static_cast<int>(TableSeatWire::stool(seats.keys[p]))};
        router.sync(std::array<bool,4>{true,true,true,false},m);
    };
    sync();Slots::Host slots;auto gen=slots.connect(0);assert(gen);
    const auto permit=[&](unsigned p,unsigned id){return p==0&&id==0&&seats.keys[0]==TableSeatWire::noSeat&&!router.activeTable(0);};
    const auto claim=slots.consume(0,{0,1,1,{gen,0},Slots::Action::Claim,0},0,permit,
        [](unsigned,Slots::Serial){return std::optional<int>(1000);},[](unsigned,Slots::Serial,int,int){return true;},
        []{return Slots::Reels{};});assert(claim==Slots::Result::Applied);
    unsigned releases=0,frames=0;const auto tick=[&](auto now){
        assert(slots.seat(0)==0);++frames;
        return advanceHostPokerFrame(router,now,[&](auto active){
            TableSeatWire::completeQueuedLeaves(seats,active,[&](unsigned peer,unsigned key){
                assert(seats.change(peer,key));++releases;sync();
                TableSeatWire::Map replicated;assert(TableSeatWire::decodeState(TableSeatWire::encodeState(seats.keys),replicated));assert(replicated==seats.keys);
            });
        },123);
    };
    const auto t=Phase2::RoomPokerTables::Clock::time_point{};
    assert(!tick(t));assert(tick(t+15s));assert(router.active(1));assert(seats.setLeave(1,true));
    auto before=router.snapshot(1,1).revision;assert(!tick(t+16s));assert(releases==0&&router.snapshot(1,1).revision==before);
    while(router.active(1)){auto state=router.snapshot(1,1);assert(router.submit(state.actor,{state.revision,Action::Fold,0},1));}
    assert(!tick(t+17s));assert(releases==1&&seats.keys[1]==TableSeatWire::noSeat&&seats.keys[2]==TableSeatWire::tag(1,1));
    assert(!tick(t+22s));assert(releases==1&&slots.seat(0)==0&&frames==5&&!router.active(1));
    std::cout<<"Host at slot: actual poker authority advances 5 frames, remote queued leave held through hand, exactly one replicated release before redeal PASS\n";
}
