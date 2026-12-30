#include "CasinoTableRoom.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(){
    namespace CW=CasinoTableWire;
    using B=BlackjackHostTable;
    const B::Key human{2,1,1},npc{103,1,1,true},falseHuman{103,1,1};
    assert(human&&npc&&!falseHuman);
    B table(1);
    assert(table.sit(1,npc,2)==B::Reject::None);
    assert(table.freeChair(2)==0);
    assert(table.sit(1,human,table.freeChair(2))==B::Reject::None);
    assert(table.chairFor(human)==0&&table.chairFor(npc)==2);
    int h=1000,n=1000;
    auto pay=[&](B::Key k,int delta){if(k==human)h+=delta;else if(k==npc)n+=delta;else return false;return true;};
    assert(table.wager(1,1,human,20,h,pay)==B::Reject::None);
    assert(table.wager(1,1,npc,20,n,pay)==B::Reject::None);
    auto deck=BlackjackRound::shuffled(42);auto it=deck.begin();
    // Human 17; NPC 12/20; dealer 16 busts.
    for(Card c:std::array<Card,8>{{{10,0},{6,1},{10,1},{7,0},{6,2},{6,0},{8,0},{10,2}}}){
        auto f=std::find(it,deck.end(),c);assert(f!=deck.end());std::iter_swap(it++,f);
    }
    assert(table.closeBetting(1,1,deck,pay)==B::Reject::None);
    assert(table.actorSlot()==2&&!table.actorNpc());
    assert(table.act(1,1,table.turn(),human,B::Move::Stand,h,pay)==B::Reject::None);
    assert(table.actorNpc()&&table.actorSlot()==B::noSeat);
    const auto token=table.turn();
    assert(table.act(1,1,token,npc,B::Move::Hit,n,pay)==B::Reject::None);
    assert(table.act(1,1,token,npc,B::Move::Stand,n,pay)==B::Reject::Turn);
    assert(table.act(1,1,table.turn(),npc,B::Move::Stand,n,pay)==B::Reject::None);
    assert(table.phase()==B::Phase::Result&&h==1020&&n==1020);
    assert(!table.retrySettlement(pay)&&h==1020&&n==1020);
    CW::State s{};s.key=CW::npcBlackjackKey;s.recipient=0;s.round=s.revision=s.ownSeat.peerGeneration=1;
    s.phase=CW::Phase::Playing;s.turnSlot=CW::npcOccupant;s.occupant[CW::npcBlackjackChair]=CW::npcOccupant;
    assert(CW::valid(s)&&CW::decodeState(CW::encodeState(s))==s&&!CW::chairFor(s,2));
    auto invalid=s;invalid.legalMask=3;assert(!CW::valid(invalid));
    invalid=s;invalid.occupant[CW::npcBlackjackChair]=CW::noTurn;assert(!CW::valid(invalid));
    invalid=s;invalid.key=CW::npcBaccaratKey;assert(!CW::valid(invalid));
    invalid=s;invalid.key.table=0;assert(!CW::valid(invalid));
    namespace CR=CasinoRoom;
    Phase2::RoomPokerTables wallet;
    wallet.sync({true,false,false,false},Phase2::RoomPokerTables::SeatMap{});
    CR::Host room(wallet,1);assert(room.connect(0));assert(room.enableBlackjackPatron());
    CR::Replica replica;
    auto submit=[&](CW::Action a,unsigned chips=0){
        auto v=room.snapshot(0,CW::npcBlackjackKey,10);assert(v);replica.accept(0,*v);
        auto i=replica.intent(CW::npcBlackjackKey,a,0,chips);assert(i);
        return room.consume(0,*i,10,[](unsigned,CW::Key,unsigned){return true;});
    };
    assert(submit(CW::Action::Claim)==CW::Result::Accepted&&submit(CW::Action::Bet,20)==CW::Result::Accepted);
    unsigned deals=0;auto draw=[&]{++deals;return deck;};auto bac=[] {return Baccarat::Deal{};};
    room.update(11,bac,draw);assert(room.blackjackPatronBalance()==980);
    const NpcWallet::Key actor{103,1};
    assert(wallet.npcWallets().balance(actor)==980&&wallet.npcWallets().active(actor)->venue==NpcWallet::Venue::Blackjack2);
    assert(!room.standBlackjackPatron()&&!wallet.npcWallets().acquire(actor,NpcWallet::Venue::Baccarat2));
    // Retirement refunds no human wallet into a replacement. Patron reclaims only its own.
    assert(room.depart(0,room.generation(0),12));
    room.update(6000,bac,draw);
    assert(room.blackjackPatronBalance()==1000&&deals==0);
    assert(room.standBlackjackPatron()&&wallet.npcWallets().balance(actor)==1000&&!wallet.npcWallets().active(actor));
    assert(room.enableBlackjackPatron()&&room.blackjackPatronBalance()==1000);    std::cout<<"Mixed Blackjack identity, remapped peer 2, independent hit/stand and stale turn rejection, exact once settlement, typed turn privacy PASS\n";
}
