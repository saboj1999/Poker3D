#include "RoomPokerTables.h"
#include "MixedPokerWire.h"
#include "ActiveCardGamesHud.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using Room=Phase2::RoomPokerTables;
namespace M=MixedPoker;
int main(){
    Room room(2);const PokerTableLayout layout{1,{-33.5f,0,-14.85f}};
    assert(!room.mixedEnabled(1)&&room.enableMixed(layout)&&room.mixedEnabled(1)&&!room.mixedEnabled(0));
    assert(room.claimMixedNpc(MixedPoker::Identity::npc(101,1),2,layout.seat(2).anchor));
    Room::SeatMap seats{};
    const std::array<bool,4> connected{true,true,true,true};
    std::array<std::uint32_t,4> gens{1,1,1,1};
    room.sync(connected,seats,gens);
    assert(!room.permitsSeatClaim(0,{1,2})); // independent occupied NPC stool
    seats[0]=Room::Seat{1,0};seats[1]=Room::Seat{1,1};
    seats[2]=Room::Seat{0,0};seats[3]=Room::Seat{0,1};
    room.sync(connected,seats,gens);
    const auto zero=Room::Clock::time_point{};
    assert(!room.updateAutoStart(zero,44));
    // Cross-game escrow blocks only mixed table, not ordinary table 1.
    std::array<bool,4> pending{};pending[0]=true;
    assert(room.updateAutoStart(zero+std::chrono::seconds(15),44,pending));
    assert(room.active(0)&&!room.active(1));
    assert(!room.updateAutoStart(zero+std::chrono::seconds(16),45));
    assert(room.updateAutoStart(zero+std::chrono::seconds(31),45));
    assert(room.active(0)&&room.active(1));
    assert(room.activeTable(0)==1&&room.activeTable(1)==1&&room.activeTable(2)==0&&room.activeTable(3)==0);
    assert(!room.permitsSeatClaim(0,{0,2})&&!room.permitsSeatClaim(3,{1,3}));
    const auto mixed=room.mixedView(1).value();assert(mixed.poker.ownHole[0].rank);
    assert(mixed.participants[mixed.poker.recipient]==M::Identity::human(1,1));
    const auto privateCards=mixed.poker.ownHole;
    const auto labels=M::participantLabels(mixed);
    assert(labels[mixed.poker.recipient]=="Player 2"&&std::find(labels.begin(),labels.end(),"NPC Patron")!=labels.end());
    ActiveGamesHud hud;CardGameHud::Memory memory;
    CardGameHud::poker(hud,ActiveGamesHud::Poker2,"Poker 2: ",mixed.poker,mixed.poker.recipient,memory,0,&labels);
    assert(hud.entries[ActiveGamesHud::Poker2].live.find("You ")!=std::string::npos);
    seats[1].reset();room.sync(connected,seats,gens);
    assert(room.activeTable(1)==1&&!room.mixedView(1)->poker.ownHole[0].rank);
    const auto wallet=room.cashierState(1).value();
    assert(room.rouletteDebitAllowed(1,wallet.chips-20));
    std::array<std::optional<int>,4> balances{};
    balances[1]=wallet.chips-20; // accepted away wager
    assert(room.commitRouletteBalances(balances));
    assert(room.cashierState(1)->chips==wallet.chips-20);
    balances[1]=wallet.chips+45;assert(room.commitRouletteBalances(balances));
    seats[1]=Room::Seat{1,1};room.sync(connected,seats,gens);
    assert(room.mixedView(1)->poker.ownHole==privateCards&&!room.rouletteDebitAllowed(1,wallet.chips-1));
    int ticks=0,turns=0;
    auto now=zero+std::chrono::seconds(31);
    while(room.active(0)||room.active(1)){
        for(unsigned t=0;t<2;++t)if(room.active(t)){
            auto state=room.snapshot(0,t);int actor=state.actor;
            if(!Phase2::validPeer(actor))continue;
            int peer=actor;
            if(t==1){
                const auto v=room.mixedView(0).value();const auto who=v.handParticipants[actor];
                if(who.kind==M::Kind::Npc)continue;
                peer=int(who.id);
            }
            assert(room.submit(peer,{state.revision,state.toCall?Action::Call:Action::Check,0},t));
            ++turns;
        }
        now+=std::chrono::milliseconds(700);
        // Stop completed tables from auto-starting while testing settlement.
        std::array<bool,4> prevent{true,true,true,true};
        room.updateAutoStart(now,45,prevent);
        assert(++ticks<70);
    }
    int total=0;for(unsigned i=0;i<4;++i)total+=room.cashierState(i)->chips;
    const auto done=room.mixedView(0).value();
    for(unsigned i=0;i<done.participants.size();++i)if(done.participants[i].kind==M::Kind::Npc)total+=done.poker.players[i].stack;
    assert(total==5045);
    assert(room.prizeWin(0,1).has_value()&&room.prizeWin(1,1).has_value());
    assert(room.prizeWin(2,0).has_value()&&room.prizeWin(3,0).has_value());
    room.reset();assert(!room.mixedEnabled(1));

    // Churn in the controlled room: a standing guest cannot monopolize
    // an internal participant slot once the completed rewards are published.
    Room churn(2);assert(churn.enableMixed(layout));
    assert(churn.claimMixedNpc(MixedPoker::Identity::npc(101,1),2,layout.seat(2).anchor));
    Room::SeatMap claims{};
    claims[0]=Room::Seat{1,0};claims[1]=Room::Seat{1,1};claims[2]=Room::Seat{1,3};
    churn.sync(connected,claims,gens);
    churn.updateAutoStart(zero,72);
    assert(churn.updateAutoStart(zero+std::chrono::seconds(15),72));
    now=zero+std::chrono::seconds(15);
    for(int n=0;n<70&&churn.active(1);++n){
        const auto v=*churn.mixedView(0);const auto who=v.handParticipants[v.poker.actor];
        if(who.kind==M::Kind::Human)assert(churn.submit(who.id,{v.poker.revision,v.poker.toCall?Action::Call:Action::Check,0},1));
        now+=std::chrono::milliseconds(700);churn.updateAutoStart(now,72,{true,true,true,true});
    }
    assert(!churn.active(1)&&churn.prizeWin(1,1).has_value());
    claims[1].reset();churn.sync(connected,claims,gens);
    assert(!churn.permitsSeatClaim(3,{1,1})); // do not discard unseen payout receipt
    const auto result=*churn.mixedView(1);
    const auto card=M::cardPresentation(result);
    assert(result.physicalStools[result.poker.recipient]==-1&&card.players[result.poker.recipient].stool==1);
    churn.markResultPublished(1,result.poker.handId);
    assert(churn.permitsSeatClaim(3,{1,1}));claims[3]=Room::Seat{1,1};churn.sync(connected,claims,gens);
    const auto rebind=*churn.mixedView(3);
    assert(rebind.poker.recipient>=0&&rebind.participants[rebind.poker.recipient]==M::Identity::human(3,1));
    assert(rebind.handParticipants[rebind.poker.recipient]==M::Identity::human(1,1)&&!rebind.poker.ownHole[0].rank);
    std::cout<<"Mixed live room router PASS: two independent tables, real shared wallet escrow/away credit and reseat, NPC stool exclusive, cross-table reservation, "<<turns<<" human turns, exact settlement and reset.\n";
}
