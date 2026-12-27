
#include "RoomPokerTables.h"
#include "RouletteFeedback.h"
#include "RouletteWire.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace Poker3D;
    namespace RW=RouletteWire;
    namespace RR=RouletteRound;
    Phase2::RoomPokerTables room(2);
    const std::array<bool,4> connected{true,true,true,false};
    room.sync(connected,Phase2::RoomPokerTables::SeatMap{});
    RW::HostGate gate;
    RR::Table table;
    RW::Replica hostReplica, guestReplica, thirdReplica, lateReplica;
    std::array<RR::Wallet,RR::SeatCount> balances{};
    auto send=[&](unsigned p,RW::Command c,RR::ClockMs now){
        auto command=RW::decodeCommand(RW::encode(c));assert(command);
        auto cash=room.cashierState(static_cast<int>(p));assert(cash);
        balances[p].chips=static_cast<unsigned>(cash->chips);
        const auto outcome=gate.apply(p,*command,{true,true,true,false},now,table,balances[p]);
        if(outcome==RW::Result::Accepted) assert(room.setRouletteChips(p,static_cast<int>(balances[p].chips)));
        return outcome;
    };
    const auto starting=room.cashierState(0)->chips;
    assert(send(0,RW::command(1,0,RW::Action::Sit,0),100)==RW::Result::Accepted);
    assert(table.open(100));
    const auto select1=RW::nearestAvailable({.01f,.18f,2.f,2.f},gate.occupied());
    assert(select1==1);
    assert(send(1,RW::command(1,1,RW::Action::Sit,select1),110)==RW::Result::Accepted);
    const auto select2=RW::nearestAvailable({2.f,.01f,.18f,2.f},gate.occupied());
    assert(select2==2);
    assert(send(2,RW::command(1,1,RW::Action::Sit,select2),120)==RW::Result::Accepted);
    assert(RW::nearestAvailable({.01f,.01f,.01f,2.f},gate.occupied())==RW::noSeat);
    assert(send(0,RW::command(2,1,RW::Action::Place,RW::noSeat,0,2),200)==RW::Result::Accepted);
    assert(send(1,RW::command(2,1,RW::Action::Place,RW::noSeat,0,1),210)==RW::Result::Accepted);
    assert(send(1,RW::command(2,1,RW::Action::Place,RW::noSeat,0,1),220)==RW::Result::Ignored);
    assert(send(2,RW::command(2,1,RW::Action::Place,RW::noSeat,1,0),215)==RW::Result::Accepted);
    assert(room.cashierState(0)->chips==starting-10 && room.cashierState(1)->chips==starting-5 &&
           room.cashierState(2)->chips==starting-1);
    auto betting=RW::makeState(1,2,table.snapshot(240),table,gate,balances[2],{.12f,.04f,.20f,.25f});
    assert(thirdReplica.accept(RW::encode(betting),2) && betting.shownChips(0,0)==1 && betting.shownChips(0,1)==1 && betting.shownChips(1,2)==1);
    assert(betting.own[0]==0 && betting.own[1]==1 && thirdReplica.remainingMs(20)==14940);
    assert(!gate.pokerAllowed(1,table.snapshot(220)));
    assert(send(0,RW::command(3,1,RW::Action::Place,RW::noSeat,0,0),240)==RW::Result::Accepted);
    auto stacked=RW::makeState(2,2,table.snapshot(241),table,gate,balances[2],{.12f,.04f,.20f,.25f});
    assert(RW::encode(stacked).size()<512 && RW::decodeState(RW::encode(stacked))->shownChips(0,0)==2);
    assert(stacked.shownChips(0,1)==1 && table.zoneStaked(0,0)==11);
    const auto decoded=RW::decodeState(RW::encode(stacked));
    assert(decoded && RR::chipAt(decoded->shownStack(0,0),0)==3 &&
           RR::chipAt(decoded->shownStack(0,0),1)==1 &&
           RR::chipAt(decoded->shownStack(0,1),0)==2 &&
           RR::chipAt(decoded->shownStack(1,2),0)==1);
    auto truncated=RW::encode(stacked);truncated.pop_back();assert(!RW::decodeState(truncated));
    auto bad=stacked;bad.pile[0][0].packed[0]=10;assert(RW::encode(bad).empty());
    assert(send(0,RW::command(4,1,RW::Action::Undo),242)==RW::Result::Accepted);
    assert(table.zoneChipCount(0,0)==1 && table.zoneStaked(0,0)==10 && RR::chipAt(table.zoneChipStack(0,0),0)==3);
    assert(room.cashierState(0)->chips==starting-10);
    assert(!table.tick(15199));
    assert(table.tick(15200));
    auto spin=RW::makeState(2,2,table.snapshot(15200),table,gate,balances[2],{.22f,.06f,.24f,.5f});
    assert(thirdReplica.accept(RW::encode(spin),2));
    assert(thirdReplica.sample(.5f).x>.12f && thirdReplica.sample(.5f).x<.22f);
    assert(send(1,RW::command(3,1,RW::Action::Stand),15201)==RW::Result::Accepted);
    assert(gate.occupied()[1]==RW::noSeat && gate.creditAllowed(1) && !gate.pokerAllowed(1,table.snapshot(15201)));
    assert(table.settle("00",balances));
    assert(!table.settle("00",balances));
    const auto settled=table.snapshot(15210);
    unsigned serial=2;
    auto snapshot=[&](unsigned p){
        const auto cash=room.cashierState(static_cast<int>(p));assert(cash);
        return RW::encode(RW::makeState(++serial,p,settled,table,gate,
            {static_cast<unsigned>(cash->chips),balances[p].tickets},{.22f,.06f,.24f,.5f}));
    };
    for(unsigned p=0;p<3;++p) assert(room.setRouletteChips(p,static_cast<int>(balances[p].chips)));
    assert(thirdReplica.accept(snapshot(2),2) && thirdReplica.current()->wallet.chips==static_cast<unsigned>(starting-1) &&
           thirdReplica.current()->wallet.tickets==1 && thirdReplica.current()->pocket==37);
    auto stale=snapshot(2);stale[3]=0x11;assert(!RW::decodeState(stale));
    assert(hostReplica.accept(snapshot(0),0));
    const auto packet=snapshot(1);
    assert(guestReplica.accept(packet,1)&&lateReplica.accept(packet,1));
    assert(!guestReplica.accept(packet,1)&&!guestReplica.accept(packet,0));
    assert(hostReplica.current()->pocket==guestReplica.current()->pocket);
    assert(hostReplica.current()->wallet.chips==static_cast<unsigned>(starting+350));
    assert(guestReplica.current()->wallet.chips==static_cast<unsigned>(starting+175));
    assert(guestReplica.current()->wallet.tickets==3 && guestReplica.current()->seat[1]==RW::noSeat);
    assert(lateReplica.current()->wallet.chips==guestReplica.current()->wallet.chips);
    // Feed only decoded recipient state, even though the winners are not seated.
    ActiveGamesHud hud;
    const auto& winner=*guestReplica.current();
    const auto& loser=*thirdReplica.current();
    const auto stakes=[](const RW::State& state) {
        unsigned total=0; for(unsigned amount:state.own) total+=amount; return total;
    };
    const auto observe=[&](unsigned table,const RW::State& result,double now) {
        return RouletteFeedback::observe(hud,table,result.round,result.phase,stakes(result),result.award,now);
    };
    assert(observe(1,winner,1.) && hud.text(ActiveGamesHud::Roulette2,1.)==
           "Roulette 2: +175 chips won / +3 tickets");
    assert(!observe(1,winner,2.) && hud.entries[ActiveGamesHud::Roulette2].resultAt==1.);
    assert(observe(0,winner,3.) && hud.text(ActiveGamesHud::Roulette1,3.)==
           "Roulette 1: +175 chips won / +3 tickets");
    assert(hud.text(ActiveGamesHud::Roulette2,11.).empty());
    auto loss=loser; ++loss.round;
    assert(!observe(0,loss,12.) && hud.text(ActiveGamesHud::Roulette1,12.)==
           "Roulette 1: No chip payout / +1 ticket");
    assert(!observe(0,winner,13.) && hud.entries[ActiveGamesHud::Roulette1].resultAt==12.);
    ++loss.round; loss.award.chips=1;
    assert(!observe(0,loss,14.) && hud.text(ActiveGamesHud::Roulette1,14.)==
           "Roulette 1: 1 chip returned / +1 ticket");
    std::cout<<"ROULETTE_ROOM_LEDGER_PASS: same pocket 00, host "<<hostReplica.current()->wallet.chips
             <<", guest "<<guestReplica.current()->wallet.chips<<", guest tickets "<<guestReplica.current()->wallet.tickets<<"\n";
}
