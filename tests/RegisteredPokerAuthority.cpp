#include "MixedPokerWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;using namespace MixedPoker;
int main(){
    Phase2::RoomBankroll humans;for(unsigned i=0;i<4;++i)humans.resetPeer(i,1000);
    NpcWallet::Registry bank;PokerTableLayout layout{1,{0,0,0}};Authority poker(humans,layout,&bank);
    const auto primary=Identity::npc(101,1),extra=Identity::npc(106,1),other=Identity::npc(107,1);
    assert(poker.enrollNpc(primary,1000)&&bank.ensure({106,1},1000)&&bank.ensure({107,1},1000));
    assert(poker.registerNpc(extra)&&poker.registerNpc(other)&&!poker.registerNpc(extra)&&!poker.registerNpc(Identity::npc(108,1)));
    assert(poker.connectHuman(0,1)&&poker.connectHuman(1,1)&&poker.claimHuman(0,1,0));
    const auto anchor=layout.seat(2).anchor;
    assert(poker.claimNpc(primary,2,anchor)&&!poker.claimNpc(extra,3,layout.seat(3).anchor));
    auto play=[&](Identity expected){unsigned actions=0;assert(poker.begin(4831));
        while(poker.active()){const auto v=*poker.snapshotHuman(0,1);assert(!Wire::encodeView(v).empty());const auto who=v.handParticipants[v.poker.actor];
            if(who.kind==Kind::Npc){assert(who==expected&&poker.tickNpc(99));}else assert(poker.submitHuman(who.id,who.generation,{v.poker.revision,v.poker.toCall?Action::Call:Action::Check,0}));
            assert(++actions<80);}
        poker.markResultPublished(poker.snapshotHuman(0,1)->poker.handId);return actions;};
    const auto actions=play(primary);assert(poker.standNpc(primary)&&!bank.active({101,1}));
    const auto saved=bank.balance({101,1});assert(poker.claimNpc(extra,2,anchor));
    // Primary may die/respawn off-table while extra holds its independent
    // idle seat lease; never release the extra actor's account.
    assert(poker.suspendNpcLife(primary)&&poker.resumeNpcLife(primary,Identity::npc(101,2))&&bank.active({106,1})&&bank.balance({101,2})==saved);
    const auto actions2=play(extra);assert(poker.standNpc(extra)&&!bank.active({106,1}));
    assert(poker.claimNpc(other,2,anchor)&&poker.begin(834));
    const auto old=*bank.balance({107,1});assert(poker.suspendRegisteredNpc(other)&&poker.npcPhysicalStool(other)<0&&bank.active({107,1}));
    assert(!poker.resumeRegisteredNpc(other,Identity::npc(107,2))&&!poker.permitsNpcSeat(extra,2));
    while(poker.active()){const auto v=*poker.snapshotHuman(0,1);const auto who=v.handParticipants[v.poker.actor];assert(who.kind==Kind::Human&&poker.submitHuman(who.id,who.generation,{v.poker.revision,v.poker.toCall?Action::Call:Action::Check,0}));}
    assert(!poker.retireSettledNpc(other));poker.markResultPublished(poker.snapshotHuman(0,1)->poker.handId);
    const auto paid=bank.balance({107,1});assert(poker.resumeRegisteredNpc(other,Identity::npc(107,2))&&!bank.active({107,2})&&!bank.balance({107,1})&&bank.balance({107,2})==paid);
    assert(old>=0&&humans.chips[0]+*bank.balance({101,2})+*bank.balance({106,1})+*bank.balance({107,2})==4000);
    std::cout<<"Registered Poker PASS: "<<actions<<" primary + "<<actions2<<" extra actions, exact actor ledgers and death/escrow generation gate.\n";
}
