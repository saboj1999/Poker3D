#include "RouletteSelectorLayout.h"
#include "RouletteChipArt.h"
#include "RouletteWire.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){
    using namespace Poker3D;
    namespace R=RouletteRound; namespace W=RouletteWire; namespace S=RouletteSelector;
    constexpr unsigned cap=std::numeric_limits<unsigned>::max();
    static_assert(R::chipAmounts==std::array<unsigned,9>{1,5,10,25,50,100,500,1000,5000});
    static_assert(W::maxStatePacket==1724);
    for(unsigned i=0;i<9;++i){
        auto c=W::command(i+1,1,W::Action::Place,W::noSeat,0,i);
        auto decoded=W::decodeCommand(W::encode(c));assert(decoded&&decoded->chip==i&&W::denominations[i]==R::chipAmounts[i]);
        assert(RouletteChipArt::textures[i].amount==R::chipAmounts[i]);
    }
    assert(W::encode(W::command(1,1,W::Action::Place,W::noSeat,0,9)).empty());
    assert(W::encode(W::command(1,1,W::Action::Place,W::noSeat,0,256)).empty());
    assert(W::encode(W::command(1,1,W::Action::Place,W::noSeat,0,8,W::tableCount)).empty());
    R::Table table; R::Wallet w{200000,0}; assert(table.open(0));
    for(auto amount:{0u,2u,999u,10000u})assert(!table.place(1,0,0,amount,w));
    assert(w.chips==200000 && table.snapshot(1).phase==R::Phase::Waiting);
    std::array<unsigned,12> chips{1,5,10,25,50,100,500,1000,5000,500,1000,5000};
    unsigned total=0;for(unsigned i=0;i<chips.size();++i){assert(table.place(i+1,0,0,chips[i],w));total+=chips[i];}
    assert(total>5000 && table.zoneStaked(0,0)==total && w.chips==200000-total);
    auto stack=table.zoneChipStack(0,0);assert(R::validChipStack(stack)&&R::chipLayers(stack)==12);
    for(unsigned i=0;i<12;++i)assert(R::chipAmounts[R::chipAt(stack,i)-1]==chips[i]);
    R::ChipStack malformed{}; malformed.size=1; malformed.packed[0]=10; assert(!R::validChipStack(malformed)); malformed.size=3;malformed.packed[0]=1;malformed.packed[1]=9;assert(!R::validChipStack(malformed)); malformed={};malformed.packed[63]=1;assert(!R::validChipStack(malformed));
    W::State state;state.serial=1;state.pile[0][0]=stack;auto encoded=W::encode(state);assert(W::decodeState(encoded)->pile[0][0]==stack);
    auto old=encoded;old[3]=0x1D;assert(Net::otherProtocol(old)&&!W::decodeState(old));
    assert(!W::decodeState(encoded.substr(0,encoded.size()-1)));
    auto bogus=state;bogus.pile[0][0].packed[0]=10;assert(W::encode(bogus).empty());
    state.pile={};
    for(unsigned peer=0;peer<Net::capacity;++peer)for(unsigned i=0;i<R::MaxActions;++i) assert(state.pile[i%W::zones][peer].push(1+i%9));
    auto maximum=W::encode(state);assert(maximum.size()<=1724 && Net::isExtendedTableState(maximum) && W::decodeState(maximum)->pile==state.pile);
    maximum.push_back('x');assert(!W::decodeState(maximum));
    R::Wallet overflowUndo{cap,0};assert(!table.undo(20,0,overflowUndo)&&overflowUndo.chips==cap&&table.zoneStaked(0,0)==total);
    assert(table.undo(20,0,w)&&w.chips==200000-total+5000);total-=5000;
    assert(table.zoneStaked(0,0)==total && R::chipLayers(table.zoneChipStack(0,0))==11);
    std::array<R::Wallet,R::SeatCount> wallets{};wallets[0]=w;auto overflowCancel=wallets;overflowCancel[0].chips=cap;assert(!table.cancel(overflowCancel)&&overflowCancel[0].chips==cap);assert(table.cancel(wallets)&&wallets[0].chips==200000);
    R::Table winner;wallets[0]={6000,0};assert(winner.open(0)&&winner.place(1,0,0,5000,wallets[0])&&winner.tick(15001));
    auto over=wallets; over[0].chips=cap-1;assert(!winner.settle("00",over)&&over[0].chips==cap-1&&winner.snapshot(15001).phase==R::Phase::Spinning);
    assert(winner.settle("00",wallets)&&wallets[0].chips==181000&&wallets[0].tickets==3&&!winner.settle("00",wallets));
    R::Table gateTable;W::HostGate gate;R::Wallet funds{5000,0};W::Admission yes{true,true,true,false}, wrong{true,true,false,false};
    assert(gateTable.open(0));assert(gate.apply(0,W::command(1,1,W::Action::Place,W::noSeat,0,8),yes,1,gateTable,funds)==W::Result::Denied);
    assert(gate.apply(0,W::command(2,0,W::Action::Sit,0),yes,1,gateTable,funds)==W::Result::Accepted);
    assert(gate.apply(0,W::command(3,1,W::Action::Place,W::noSeat,0,8),wrong,1,gateTable,funds)==W::Result::Denied);
    assert(gate.apply(0,W::command(4,1,W::Action::Place,W::noSeat,0,8),yes,1,gateTable,funds)==W::Result::Accepted&&funds.chips==0);
    assert(gate.apply(0,W::command(4,1,W::Action::Place,W::noSeat,0,8),yes,1,gateTable,funds)==W::Result::Ignored);
    assert(gate.apply(0,W::command(5,1,W::Action::Place,W::noSeat,0,0),yes,2,gateTable,funds)==W::Result::Denied);
    assert(gateTable.tick(15001));assert(gate.apply(0,W::command(6,1,W::Action::Undo),yes,15001,gateTable,funds)==W::Result::Denied);
    for(auto [x,y]:{std::pair{1280,720},std::pair{1920,1080},std::pair{640,480},std::pair{720,1280}}){
        auto layout=S::Layout::make(x,y);assert(layout.band.x>=0&&layout.band.y>=0&&layout.band.x+layout.band.w<=x&&layout.band.y+layout.band.h<=y);
        for(unsigned i=0;i<9;++i){auto c=layout.cells[i];assert(layout.pick(c.x+c.w*.5f,c.y+c.h*.5f)==i);}
        assert(layout.band.contains(layout.band.x+1,layout.band.y+1)&&!layout.pick(layout.band.x+1,layout.band.y+1));
    }
    assert(S::cycleAffordable(5,1,475)==0&&S::cycleAffordable(0,-1,475)==5&&S::cycleAffordable(8,1,0)==8);
    assert(S::affordable(8,5000)&&!S::affordable(8,4999)&&S::status(8,true,false,4999)=="Low balance");
    assert(S::status(0,false,false,9999)=="Closed"&&S::status(0,true,true,9999)=="Pending"&&S::status(0,true,false,{})=="Syncing");
    std::cout<<"ROULETTE_SELECTOR_PASS: 9 values, 12 mixed layers and 128 per-player wire actions, <=1724 bytes, cap denomination not wager, authority/debit/refund/payout/overflow, viewport input and statuses\n";
}
