#include "MixedPokerWire.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Poker3D;
using namespace MixedPoker;
namespace W=MixedPoker::Wire;
int sum(const Phase2::RoomBankroll& humans,const Authority& a){
    int n=a.npcBalance();for(auto chips:humans.chips)n+=chips;return n;
}
int main(){
    Phase2::RoomBankroll wallets;
    for(unsigned i=0;i<4;++i)wallets.resetPeer(i,1000);
    constexpr PokerTableLayout table{0,{0,0,0}};
    Authority a(wallets,table);
    const auto npc=Identity::npc(101,1);
    assert(a.connectHuman(0,1)&&a.connectHuman(1,1)&&a.connectHuman(2,1)&&a.connectHuman(3,1));
    assert(!a.connectHuman(4,1)&&!a.connectHuman(1,1));
    assert(a.enrollNpc(npc,1000));
    assert(!a.claimNpc(npc,2,{20,0,20}));
    assert(a.claimHuman(0,1,0)&&a.claimHuman(1,1,1)&&a.claimNpc(npc,2,table.seat(2).anchor));
    assert(!a.claimHuman(2,1,2)&&a.claimHuman(2,1,3)); // peer 2 != participant index 2
    assert(!a.claimHuman(3,1,3)&&!a.claimHuman(3,1,2));
    const auto pre=a.snapshotHuman(2,1).value();
    assert(pre.participants[2]==npc&&pre.participants[3]==Identity::human(2,1));
    assert(pre.poker.recipient==3&&sum(wallets,a)==5000);
    assert(a.begin(4831)&&a.active());
    int frames=0;
    auto verifyView=[&](unsigned peer,unsigned gen){
        auto view=a.snapshotHuman(peer,gen).value();
        const auto bytes=W::encodeView(view);assert(!bytes.empty());
        View decoded;assert(W::decodeView(bytes,decoded));
        assert(decoded.viewer==view.viewer&&decoded.participants==view.participants&&decoded.handParticipants==view.handParticipants);
        assert(decoded.poker.ownHole==view.poker.ownHole);
        auto broken=bytes;broken.pop_back();assert(!W::decodeView(broken,decoded));
        if(view.poker.recipient<0)assert(!view.poker.ownHole[0].rank);
        ++frames;return view;
    };
    const auto host=verifyView(0,1),guest=verifyView(1,1),peer2=verifyView(2,1),spectator=verifyView(3,1);
    assert(host.poker.ownHole[0].rank&&guest.poker.ownHole[0].rank&&peer2.poker.ownHole[0].rank);
    assert(host.poker.ownHole!=guest.poker.ownHole&&host.poker.ownHole!=peer2.poker.ownHole);
    assert(spectator.poker.recipient==-1);
    W::ViewReplica guestReplica(Identity::human(1,1));
    assert(!guestReplica.observe(host)&&guestReplica.observe(guest)&&!guestReplica.observe(guest));
    auto bad=guest;bad.participants[2]=bad.participants[1];assert(W::encodeView(bad).empty());
    bad=guest;bad.viewer=npc;assert(W::encodeView(bad).empty());
    bad=guest;bad.poker.recipient=-1;bad.poker.ownHole={};assert(W::encodeView(bad).empty());

    // Credit through the actual human bankroll while standing; reservation
    // and private hole ownership must survive a return to the same chair.
    assert(a.standHuman(1,1)&&!a.standNpc(npc));
    assert(!a.snapshotHuman(1,1)->poker.ownHole[0].rank);
    assert(a.applyExternalChips(1,1,wallets.chips[1]+45));
    assert(!a.claimHuman(1,1,0)&&a.claimHuman(1,1,1));
    assert(a.snapshotHuman(1,1)->poker.ownHole==guest.poker.ownHole);
    assert(!a.applyExternalChips(1,1,wallets.chips[1]-1));

    // Departure mid-hand and a fresh authenticated connection generation.
    assert(a.disconnectHuman(2,1)&&a.active());
    assert(!a.snapshotHuman(2,1)&&!a.connectHuman(2,1)&&a.connectHuman(2,2));
    assert(!a.claimHuman(2,1,3)&&!a.claimHuman(2,2,3));
    const auto reconnected=verifyView(2,2);
    assert(reconnected.poker.recipient==-1&&!reconnected.poker.ownHole[0].rank);
    assert(reconnected.handParticipants[3]==Identity::human(2,1));
    int actions=0,npcActions=0;
    while(a.active()){
        auto v=verifyView(0,1);
        const auto i=v.poker.actor;
        assert(Phase2::validPeer(i));const auto who=v.handParticipants[i];
        Phase2::ActionRequest action{v.poker.revision,v.poker.toCall?Action::Call:Action::Check,0};
        if(who.kind==Kind::Npc){
            assert(!a.submitHuman(2,2,action)&&!a.submitHuman(0,1,action));
            assert(a.tickNpc(99));++npcActions;
        }else{
            assert(who.kind==Kind::Human&&who.id<2);
            assert(!a.tickNpc(99)&&a.submitHuman(who.id,who.generation,action));
            const int total=sum(wallets,a);
            assert(!a.submitHuman(who.id,who.generation,action)&&sum(wallets,a)==total);
        }
        assert(sum(wallets,a)+a.completedGame().pot()==5045);
        assert(++actions<40);
    }
    assert(npcActions>0&&sum(wallets,a)==5045);
    const auto settled=verifyView(1,1);
    assert(settled.poker.street==Street::Complete);
    const int total=sum(wallets,a);
    assert(!a.tickNpc(0)&&!a.submitHuman(1,1,{settled.poker.revision,Action::Call,0})&&sum(wallets,a)==total);
    assert(a.claimHuman(2,2,3));
    const auto rejoined=verifyView(2,2);
    assert(rejoined.poker.recipient==3&&rejoined.participants[3]==Identity::human(2,2));
    assert(rejoined.handParticipants[3]==Identity::human(2,1)&&!rejoined.poker.ownHole[0].rank);
    assert(a.begin(4832));
    assert(verifyView(2,2).handParticipants[3]==Identity::human(2,2));

    // Independent visual roster stream: host roster enrollment only,
    // stale generation/sequence and forged chair anchor rejected.
    W::PoseReplica poseReplica;std::array<PokerTableLayout,1> layouts{table};
    const auto assigned=[&](Identity who,unsigned t,unsigned stool){return who==npc&&t==0&&stool==2;};
    W::PoseFrame pose{npc,1,{.7f,0,1.9f,0,0,1,true},{2},{4}};
    pose.pose.scene=Net::PoseScene::Interior;
    auto packet=W::encodePoseFrame(pose);W::PoseFrame parsed;
    assert(W::decodePoseFrame(packet,parsed)&&!poseReplica.observe(parsed,layouts,assigned));
    assert(poseReplica.authorize(npc)&&poseReplica.observe(parsed,layouts,assigned));
    assert(!poseReplica.observe(parsed,layouts,assigned));
    pose.sequence=2;pose.table=0;pose.stool=2;pose.pose.motion=Net::seatedPoseMotion;pose.pose.phase=1;
    assert(!poseReplica.observe(pose,layouts,assigned));
    const auto at=table.seat(2).anchor;pose.pose.x=at.x;pose.pose.z=at.z;
    assert(poseReplica.observe(pose,layouts,assigned));
    pose.sequence=3;pose.stool=3;assert(!poseReplica.observe(pose,layouts,assigned));
    pose.stool=2;pose.pose.x=std::numeric_limits<float>::quiet_NaN();
    assert(W::encodePoseFrame(pose).empty());
    poseReplica.retire(npc);assert(!poseReplica.frame()&&!poseReplica.authorize(npc));
    assert(poseReplica.authorize(Identity::npc(101,2))&&!poseReplica.observe(parsed,layouts,assigned));

    std::cout<<"Mixed NPC prototype: "<<frames<<" private/public wire views, "<<actions<<" real actions including "<<npcActions
             <<" host-only NPC turns, distinct indices, occupied-seat denial, reconnect generation, single settlement and pose validation PASS\n";
}
