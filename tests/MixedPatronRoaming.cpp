#include "MixedPatronRoamingFixture.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace M=MixedPoker;
using Room=Phase2::RoomPokerTables;
int main(int argc,char** argv){
    assert(argc==2);
    const auto id=M::Identity::npc(101,1);
    const PokerTableLayout table{1,CasinoGameplayLayout::pokerOrigins[1]};
    Room room(2);assert(room.enableMixed(table)&&room.mixedNpcStool(id)<0);
    Room::SeatMap seats{};const std::array<bool,4> connected{true,false,false,false};
    const std::array<std::uint32_t,4> gens{1,0,0,0};room.sync(connected,seats,gens);
    M::RoamingFixture fixture;assert(fixture.setup(id,table,argv[1]));
    assert(fixture.usingCache&&fixture.patron.hasLongRest());
    const auto initial=fixture.patron.feet();
    unsigned walking=0,seated=0,away=0;float far=0;
    std::uint32_t seq=0;
    M::Wire::PoseReplica replica;
    auto off=fixture.patron.frame(++seq);
    const std::array<PokerTableLayout,2> tables{{{0,{0,0,0}},table}};
    auto seatCheck=[&](M::Identity who,unsigned t,unsigned stool){return t==1&&room.mixedNpcStool(who)==int(stool);};
    assert(!replica.observe(off,tables,seatCheck));
    assert(replica.observeRoster({id})&&replica.observe(off,tables,seatCheck));
    assert(!replica.observe(off,tables,seatCheck)); // duplicate
    auto encoded=M::Wire::encodeRoster({id});M::Wire::RosterFrame decoded;
    assert(M::Wire::decodeRoster(encoded,decoded)&&decoded.npc==id);
    encoded[3]='3';assert(!M::Wire::decodeRoster(encoded,decoded));
    for(unsigned i=0;i<2200;++i){
        const auto before=fixture.patron.feet();const int oldStool=room.mixedNpcStool(id);
        fixture.patron.tick(.10f,room);
        const auto frame=fixture.patron.frame(++seq);assert(M::Wire::validPoseFrame(frame));
        assert(replica.observeRoster({id})&&replica.observe(frame,tables,seatCheck));
        const int current=room.mixedNpcStool(id);
        if(current<0){
            assert(frame.table==2&&frame.stool==4);
            if(oldStool<0)assert(glm::distance(before,fixture.patron.feet())<=.146f);
            ++away;
        }else {assert(frame.table==1&&int(frame.stool)==current);++seated;}
        if(frame.pose.motion==1)++walking;
        far=std::max(far,glm::distance(initial,fixture.patron.feet()));
    }
    assert(walking>100&&away>100&&seated>100&&far>10.f);
    // Force an actual runtime route obstruction and verify held position.
    for(unsigned i=0;i<1200&&fixture.patron.phase()!=M::RoamingPatron::Phase::Approaching&&
          fixture.patron.phase()!=M::RoamingPatron::Phase::Leaving;++i)fixture.patron.tick(.1f,room);
    const auto beforeBlocked=fixture.patron.feet();fixture.blocked=true;fixture.patron.tick(.1f,room);
    assert(fixture.patron.feet()==beforeBlocked&&fixture.patron.stool()<0&&room.mixedNpcStool(id)<0);
    fixture.blocked=false;
    // Human claims preferred stool before the NPC arrives; actual authority
    // must admit a distinct stool, not steal it or claim while en route.
    seats[0]=Room::Seat{1,2};room.sync(connected,seats,gens);
    for(unsigned i=0;i<1200&&fixture.patron.stool()<0;++i)fixture.patron.tick(.1f,room);
    assert(fixture.patron.stool()>=0&&fixture.patron.stool()!=2&&room.mixedNpcStool(id)==fixture.patron.stool());
    const auto zero=Room::Clock::time_point{};room.updateAutoStart(zero,123);
    assert(room.updateAutoStart(zero+std::chrono::seconds(15),123)&&room.active(1));
    assert(!room.standMixedNpc(id));
    const auto seatFeet=fixture.patron.feet();
    seats[0].reset();room.sync(connected,seats,gens);
    for(unsigned i=0;i<400;++i)fixture.patron.tick(.1f,room);
    assert(fixture.patron.feet()==seatFeet&&room.mixedNpcStool(id)>=0);
    std::cout<<"Mixed roaming PASS: "<<walking<<" walking, "<<away<<" off-table, "<<seated
             <<" seated samples; "<<far<<"m excursion; real contested seat, blocked route, live-hand retention and authenticated pose.\n";
}
