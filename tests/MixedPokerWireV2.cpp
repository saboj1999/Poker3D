#include "MixedPokerWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace M=MixedPoker;namespace W=MixedPoker::Wire;
int main(){
    assert(W::decodeHello(W::hello(false),false));assert(!W::decodeHello("NPFGH"+std::string(1,Net::roomFeatureBits(false,Net::arcadeFeatureEnabled())),false));assert(!W::decodeHello("NPFFH"+std::string(1,Net::roomFeatureBits(false,Net::arcadeFeatureEnabled())),false));assert(!W::decodeHello("NPFDH"+std::string(1,0),false)&&!W::decodeHello("NPFEH"+std::string(1,0),false));assert(!W::decodeHello("NPF8H"+std::string(1,0),false)&&!W::decodeHello("NPFAH"+std::string(1,0),false)&&!W::decodeHello("NPFBH"+std::string(1,0),false)&&!W::decodeHello("NPFCH"+std::string(1,0),false)&&!W::decodeHello("NPF9H"+std::string(1,0),false));
    assert(!W::decodeHello(W::hello(true),false)&&!W::decodeHello(Net::hello(false),false)&&!W::decodeHello("NPF2H"+std::string(1,0),false)&&!W::decodeHello("NPF3H"+std::string(1,0),false)&&!W::decodeHello("NPF4H"+std::string(1,0),false)&&!W::decodeHello("NPF5H"+std::string(1,0),false)&&!W::decodeHello("NPF6H"+std::string(1,0),false)&&!W::decodeHello("NPF7H"+std::string(1,0),false));
    W::Assignment a;const auto assignment=W::assignment({2,7});
    assert(W::decodeAssignment(assignment,a)&&a.peer==2&&a.generation==7);
    assert(!W::decodeAssignment(Net::assign(2),a)&&W::assignment({0,1}).empty());
    W::Intent i{7,1,W::IntentKind::Claim,3,{}},out;
    auto bytes=W::encodeIntent(i);
    assert(bytes.size()==24&&W::decodeIntent(bytes,out)&&out.generation==7&&out.sequence==1&&out.stool==3);
    for(unsigned n=0;n<bytes.size();++n)assert(!W::decodeIntent(std::string_view(bytes).substr(0,n),out));
    auto bad=bytes;bad[13]=char(99);assert(!W::decodeIntent(bad,out));
    bad=bytes;bad[14]=char(4);assert(!W::decodeIntent(bad,out));
    i.kind=W::IntentKind::Action;i.stool=4;i.action={5,Action::Raise,50};
    assert(W::decodeIntent(W::encodeIntent(i),out)&&out.action.revision==5&&out.action.raiseTo==50);
    i.generation=0;assert(W::encodeIntent(i).empty());
    W::WalletFrame wallet{M::Identity::human(2,7),5,{2,5000,1000,{}}},decoded;
    assert(W::decodeWallet(W::encodeWallet(wallet),decoded)&&decoded.state==wallet.state);
    W::WalletReplica replica(wallet.recipient);assert(replica.observe(decoded)&&!replica.observe(decoded));
    decoded.recipient=M::Identity::human(2,8);assert(!replica.observe(decoded));
    auto invalid=wallet;invalid.state.recipient=1;assert(W::encodeWallet(invalid).empty());
    Phase2::RoomBankroll bank;for(unsigned p=0;p<4;++p)bank.resetPeer(p,1000);
    const PokerTableLayout layout{0,{0,0,0}};M::Authority authority(bank,layout);
    assert(authority.connectHuman(0,1)&&authority.connectHuman(1,1));
    const auto npc=M::Identity::npc(101,1);assert(authority.enrollNpc(npc,1000));
    assert(authority.claimHuman(0,1,0)&&authority.claimHuman(1,1,1)&&authority.claimNpc(npc,2,layout.seat(2).anchor));
    assert(authority.begin(20)&&authority.queueHumanLeave(1,1,true));
    auto view=*authority.snapshotHuman(1,1);M::View decodedView;
    assert(W::decodeView(W::encodeView(view),decodedView)&&decodedView.physicalStools==view.physicalStools&&decodedView.viewerLeaveQueued);
    auto broken=view;broken.physicalStools[1]=0;assert(W::encodeView(broken).empty());
    broken=view;broken.physicalStools[1]=-1;assert(W::encodeView(broken).empty());
    assert(authority.standHuman(1,1));
    view=*authority.snapshotHuman(1,1);assert(view.physicalStools[1]==-1&&view.poker.players[1].inHand&&!view.viewerLeaveQueued&&!view.poker.ownHole[0].rank);
    assert(W::decodeView(W::encodeView(view),decodedView));
    OnlineNpcLife::PublicState life{77,5,npc,0.f,{1,0,2},false},lifeOut;
    const auto lifeBytes=W::encodeLife(life);assert(lifeBytes.size()==47&&W::decodeLife(lifeBytes,lifeOut));
    assert(lifeOut.who==npc&&lifeOut.room==77&&lifeOut.revision==5&&!lifeOut.alive&&lifeOut.feet==life.feet);
    for(unsigned n=0;n<lifeBytes.size();++n)assert(!W::decodeLife(std::string_view(lifeBytes).substr(0,n),lifeOut));
    auto forged=lifeBytes;forged.back()=2;assert(!W::decodeLife(forged,lifeOut));
    life.who=M::Identity::npc(102,1);assert(W::decodeLife(W::encodeLife(life),lifeOut)&&lifeOut.who.id==102);life.who=M::Identity::npc(103,1);assert(W::encodeLife(life).empty());
    OnlineNpcLife::LootOffer offer{77,5,npc,{PrizeSession::Region::Hotbar,0},90,1,PrizeKind(0)},offerOut;
    const auto offerBytes=W::encodeLootOffer(offer);assert(offerBytes.size()==49&&W::decodeLootOffer(offerBytes,offerOut)&&offerOut.item==90);
    W::LootRequest req{7,{1,npc,offer.at,90,1,77}},reqOut;
    const auto reqBytes=W::encodeLootRequest(req);assert(reqBytes.size()==48&&W::decodeLootRequest(reqBytes,reqOut)&&reqOut.intent.item==90);
    for(unsigned n=0;n<reqBytes.size();++n)assert(!W::decodeLootRequest(std::string_view(reqBytes).substr(0,n),reqOut));
    auto invalidReq=reqBytes;invalidReq[22]=4;assert(!W::decodeLootRequest(invalidReq,reqOut));
    std::cout<<"NPFH wire: exact handshake/assignment/intent lengths, generation, invalid intent, wallet recipient/replay, distinct physical/dealt seat and queued leave PASS\n";
}
