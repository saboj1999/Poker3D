#include "CasinoTableRoom.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace CR=CasinoRoom;
namespace CW=CasinoTableWire;
namespace B=Baccarat;
int main() {
    Phase2::RoomPokerTables ledger(2);Phase2::RoomPokerTables::SeatMap seats{};
    ledger.sync({true,true,true,true},seats);
    CR::Host first(ledger),second(ledger,1);
    for(unsigned i=0;i<4;++i){assert(first.connect(i));assert(second.connect(i));}
    std::array<CR::Replica,4> clients{};
    CR::Time now=10;
    constexpr auto key=CR::baccaratKey;
    auto request=[&](unsigned peer,CW::Action action,unsigned choice=0,unsigned amount=0){
        auto s=first.snapshot(peer,key,now);assert(s);
        auto decoded=CW::decodeState(CW::encodeState(*s));assert(decoded==s);
        clients[peer].accept(peer,*decoded);
        auto i=clients[peer].intent(key,action,choice,amount);assert(i);
        auto valid=CW::decodeIntent(CW::encodeIntent(*i));assert(valid);
        return first.consume(peer,*valid,now,[](unsigned,CW::Key,unsigned){return true;});
    };
    auto balance=[&](unsigned peer){return ledger.cashierState(peer)->chips;};
    const B::NpcOwner owner{101,1},stale{101,2};
    int npc=1000,applied=0,deals=0;
    bool retry=false;
    auto wallet=[&](B::NpcOwner who,std::int64_t delta){
        if(who!=owner)return B::WalletResult::Retired;
        if(retry&&delta>0)return B::WalletResult::Retry;
        if(delta < -npc || delta > INT_MAX-npc)return B::WalletResult::Retry;
        npc+=int(delta);++applied;return B::WalletResult::Applied;
    };
    assert(first.configureBaccaratPatron(owner,wallet));
    assert(!first.claimBaccaratPatron(owner,2,now,false));
    assert(first.claimBaccaratPatron(owner,2,now,true));
    assert(!first.claimBaccaratPatron(stale,3,now,true));
    assert(first.baccaratPatronChair(owner)==2);
    assert(request(0,CW::Action::Claim,2)!=CW::Result::Accepted);
    assert(request(0,CW::Action::Claim,0)==CW::Result::Accepted);
    assert(request(1,CW::Action::Claim,1)==CW::Result::Accepted);
    auto round=first.baccaratRound();
    assert(!first.betBaccaratPatron(stale,round,1,B::Choice::Banker,20,now));
    assert(!first.betBaccaratPatron(owner,round,1,B::Choice::Banker,21,now));
    assert(!first.betBaccaratPatron(owner,round,1,B::Choice::Banker,20,now)); // consumed
    assert(first.betBaccaratPatron(owner,round,2,B::Choice::Banker,20,now));
    assert(first.clearBaccaratPatron(owner,round,3,now)&&npc==1000);
    assert(first.betBaccaratPatron(owner,round,4,B::Choice::Banker,40,now));
    assert(request(0,CW::Action::Bet,1,20)==CW::Result::Accepted);
    assert(request(1,CW::Action::Bet,0,20)==CW::Result::Accepted);
    assert(balance(0)==980&&balance(1)==980&&npc==960);
    assert(first.baccaratPatronBusy(owner));
    assert(first.snapshot(0,key,now)->ownStakes[1]==20);
    assert(first.snapshot(1,key,now)->ownStakes[1]==0);
    assert(first.standBaccaratPatron(owner));
    assert(!first.configureBaccaratPatron(stale,wallet));
    assert(request(2,CW::Action::Claim,2)==CW::Result::Accepted);
    assert(request(0,CW::Action::Leave)==CW::Result::Accepted);
    const auto bj=[] {return CR::BJ::Rules::shuffled(31);};
    auto banker=[&]{++deals;B::Deal d;d.player.add({7,0});d.player.add({10,1});d.banker.add({8,0});d.banker.add({10,0});d.winner=B::Choice::Banker;return d;};
    now+=B::Rules{}.bettingMs;
    retry=true;
    first.update(now,banker,bj);
    assert(deals==1&&balance(0)==1019&&balance(1)==980&&npc==960);
    assert(first.baccaratPatronBusy(owner)&&first.baccaratPatronReturns(owner)[B::idx(B::Choice::Banker)]==0);
    assert(first.snapshot(0,key,now)->ownReturns[1]==39);
    assert(first.snapshot(1,key,now)->ownReturns[1]==0);
    assert(first.snapshot(2,key,now)->ownReturns[1]==0);
    assert(second.snapshot(0,{CW::Game::Baccarat,1},now)->phase==CW::Phase::Waiting);
    now+=B::Rules{}.resultMs+1;
    first.update(now,banker,bj);
    assert(first.baccaratRound()==round&&deals==1&&balance(0)==1019);
    retry=false;
    first.update(now,banker,bj);
    assert(first.baccaratRound()==round+1&&npc==1038&&applied==4&&deals==1);
    assert(first.configureBaccaratPatron(stale,[](auto,auto){return B::WalletResult::Retry;}));
    assert(!first.claimBaccaratPatron(owner,3,now,true));
    assert(first.claimBaccaratPatron(stale,3,now,true));
    assert(!first.betBaccaratPatron(stale,round,5,B::Choice::Tie,20,now));
    assert(!first.betBaccaratPatron(stale,round+1,1,B::Choice::Tie,20,now));
    assert(!first.baccaratPatronBusy(stale));
    // A second shared round uses the real Punto Banco tableau: equal naturals.
    B::HostRound tied;
    int human=1000,patron=1000;
    auto hw=[&](B::WalletOwner o,std::int64_t delta){
        assert(o.slot==0&&o.peerGeneration==7);human+=int(delta);return B::WalletResult::Applied;
    };
    auto nw=[&](B::NpcOwner o,std::int64_t delta){
        assert(o==owner);patron+=int(delta);return B::WalletResult::Applied;
    };
    assert(tied.bet(0,{7,8},B::Choice::Player,20,0,hw));
    assert(tied.npcBet(owner,B::Choice::Tie,20,0,nw));
    unsigned card=0;
    std::array<B::Card,4> drawn{{{8,0},{8,1},{10,0},{10,1}}};
    const auto natural=[&]{return B::deal([&]{return drawn.at(card++);});};
    tied.advance(B::Rules{}.bettingMs,hw,natural,nw);
    assert(card==4&&human==1000&&patron==1160);
    tied.advance(B::Rules{}.bettingMs+1,hw,natural,nw);
    assert(card==4&&human==1000&&patron==1160);
    // Fixed typed seat marker is never a human slot or valid on another table/chair.
    CW::State marker{};marker.key=CW::npcBaccaratKey;marker.recipient=0;
    marker.round=1;marker.revision=1;marker.ownSeat.peerGeneration=1;
    marker.occupant[CW::npcBaccaratChair]=CW::npcOccupant;
    assert(CW::valid(marker)&&CW::hasBaccaratPatron(marker)&&!CW::chairFor(marker,0));
    assert(CW::decodeState(CW::encodeState(marker))==marker);
    auto forged=marker;forged.key=CR::baccaratKey;assert(!CW::valid(forged));
    forged=marker;forged.occupant[0]=CW::npcOccupant;assert(!CW::valid(forged));
    forged=marker;forged.ownSeat.seatGeneration=1;assert(!CW::valid(forged));    std::cout<<"Shared Baccarat human host/guest plus distinct NPC, 1 deal, away settlement, commission, retry, stale identity, seat collision, human wire isolation passed\n";
}


