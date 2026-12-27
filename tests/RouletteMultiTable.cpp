#include "RoomPokerTables.h"
#include "RouletteWire.h"
#include <cassert>
#include <iostream>
int main() {
    using namespace Poker3D;
    namespace RW=RouletteWire;
    namespace RR=RouletteRound;
    struct Station { RR::Table round{}; RW::HostGate gate; RouletteHistory::History history; };
    std::array<Station,RW::tableCount> stations{};
    Phase2::RoomPokerTables room(2);
    room.sync({true,true,true,true},Phase2::RoomPokerTables::SeatMap{});
    std::array<RR::Wallet,RR::SeatCount> balances{};
    const auto start=room.cashierState(0)->chips;
    auto intent=[&](unsigned table,unsigned peer,unsigned seq,RW::Action action,unsigned value,RR::ClockMs now){
        const auto roundId=stations[table].round.snapshot(now).roundId;
        const auto packet=RW::encode(RW::command(seq,roundId,action,
            action==RW::Action::Sit?value:RW::noSeat,
            action==RW::Action::Place?value:RW::noSeat,0,table));
        const auto cmd=RW::decodeCommand(packet);assert(cmd && cmd->table==table);
        auto& target=stations[cmd->table];
        balances[peer].chips=static_cast<unsigned>(room.cashierState(peer)->chips);
        const auto result=target.gate.apply(peer,*cmd,
            {true,true,true,!RW::availableForOtherGame(stations,peer,now,cmd->table)}, now,target.round,balances[peer]);
        if(result==RW::Result::Accepted) assert(room.setRouletteChips(peer,static_cast<int>(balances[peer].chips)));
        return result;
    };
    assert(intent(0,0,1,RW::Action::Sit,1,100)==RW::Result::Accepted);
    assert(intent(1,1,1,RW::Action::Sit,1,100)==RW::Result::Accepted);
    assert(intent(1,0,1,RW::Action::Sit,2,105)==RW::Result::Denied);
    assert(stations[0].round.open(100) && stations[1].round.open(110));
    assert(intent(0,0,2,RW::Action::Place,0,120)==RW::Result::Accepted);
    assert(intent(1,1,2,RW::Action::Place,1,220)==RW::Result::Accepted);
    assert(room.cashierState(0)->chips==start-1 && room.cashierState(1)->chips==start-1);
    assert(intent(0,0,3,RW::Action::Stand,0,125)==RW::Result::Accepted);
    assert(!RW::availableForOtherGame(stations,0,140));
    assert(intent(1,0,2,RW::Action::Sit,2,145)==RW::Result::Denied);
    assert(stations[0].round.tick(15120) && !stations[1].round.tick(15120));
    assert(stations[1].round.tick(15220));
    auto settle=[&](unsigned t,std::string_view pocket) {
        auto& s=stations[t];
        for(unsigned peer=0;peer<RR::SeatCount;++peer) balances[peer].chips=room.cashierState(peer)->chips;
        assert(s.round.settle(pocket,balances));
        assert(!s.round.settle(pocket,balances));
        auto state=s.round.snapshot(15400);
        s.history.append(state);
        for(unsigned peer=0;peer<RR::SeatCount;++peer)
            if(state.staked[peer] && s.gate.creditAllowed(peer)) assert(room.setRouletteChips(peer,balances[peer].chips));
        return state;
    };
    auto first=settle(0,"00"); auto second=settle(1,"1");
    assert(first.pocket==37 && second.pocket==1 && first.staked[0]==1 && second.staked[1]==1);
    assert(stations[0].history.pockets()[0]==37 && stations[1].history.pockets()[0]==1);
    assert(RW::availableForOtherGame(stations,0,15500));
    assert(room.cashierState(0)->chips==start+35);
    const auto a=RW::makeState(1,0,first,stations[0].round,stations[0].gate,balances[0],{},stations[0].history.pockets(),0,stations[0].history.outcome());
    const auto b=RW::makeState(1,0,second,stations[1].round,stations[1].gate,balances[0],{},stations[1].history.pockets(),1,stations[1].history.outcome());
    RW::Replica replicas[2];
    assert(replicas[0].accept(RW::encode(a),0) && replicas[1].accept(RW::encode(b),0));
    assert(replicas[0].current()->table==0 && replicas[1].current()->table==1);
    assert(!replicas[0].accept(RW::encode(b),0));
    auto invalid=RW::encode(b);invalid[5]=3;assert(!RW::decodeState(invalid));
    assert(!RW::decodeCommand(RW::encode(RW::command(1,0,RW::Action::Sit,1,RW::noSeat,0,2))));
    std::cout<<"Two roulette stations PASS: independent gates, wire sequences, deadlines, stakes, pockets and history; shared wallet pays away exactly once.\n";
}
