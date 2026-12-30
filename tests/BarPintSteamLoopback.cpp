#include "PokerSteam.h"
#include "BarPintOnline.h"
#include <iostream>
namespace BP=Poker3D::BarPint;
namespace W=Poker3D::BarPintOnline;
namespace N=Poker3D::Net;
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(false)
int main(){
    HSteamNetConnection link{};auto host=N::SteamRoom::hiddenCardHost(link),guest=N::SteamRoom::hiddenCardClient(link);
    CHECK(host&&guest);
    host->setPoseAdmission([](unsigned,N::Pose,N::Pose p){return N::valid(p)&&p.scene==N::PoseScene::Interior;});
    constexpr unsigned peer=1;
    // Local socket fixture has no SteamID by design. Production binding
    // takes authenticatedPeer; here these are synthetic transport identities.
    W::Host authority(7001); W::Replica replica;
    CHECK(authority.bind(0,7001)&&authority.bind(peer,7002));
    const auto makePose=[](float x,float z,glm::vec3 target){
        auto p=BP::Layout::shellOrigin+glm::vec3{x,0,z};
        return N::Pose{p.x,p.y,p.z,std::atan2(target.x-p.x,target.z-p.z),0,0,true,{},{},0,N::PoseScene::Interior};
    };
    const auto glass=BP::glassWorld+glm::vec3{0,.075f,0};
    const auto front=makePose(.50f,-36.2f,glass),rear=makePose(-2.95f,-39.18f,BP::tapWorld);
    auto current=front;
    const auto aim=[](N::Pose p,glm::vec3 target){return glm::normalize(target-glm::vec3{p.x,p.y+Poker3D::CasinoInteriorStairs::eyeHeight,p.z});};
    unsigned consumed=0,bad=0,wrongRecipient=0;
    host->setTableHandlers([&](unsigned p,std::string_view packet){
        if(!W::family(packet)||p!=peer){++bad;return;}
        const auto decoded=W::decodeIntent(packet);if(!decoded)return;
        BP::Actor actor{host->poses()[p],true,true,true};
        if(authority.submit(p,7002,actor,*decoded))++consumed;
    },{});
    guest->setTableHandlers({},[&](std::string_view packet){
        if(!W::family(packet))return;
        auto state=W::decodeState(packet,guest->slot());
        if(!state){++wrongRecipient;return;}
        (void)replica.accept(*state,guest->slot());
    });
    const auto pump=[&]{for(unsigned i=0;i<25;++i){guest->tick(.05f,current);host->tick(.05f,front);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));}};
    pump();CHECK(host->peerReady(peer)&&guest->slot()==peer&&host->poses()[peer].scene==N::PoseScene::Interior);
    const auto publish=[&]{return host->sendTableState(peer,W::encode(*authority.frame(peer)));};
    CHECK(publish());pump();CHECK(replica.frame()&&replica.frame()->holder==W::noHolder);
    const auto transit=[&](N::Pose p){current=p;guest->checkpointGuestPose(current);pump();return host->poses()[peer].x==p.x&&host->poses()[peer].z==p.z;};
    const auto send=[&](BP::Action op,glm::vec3 ray,BP::Result expected){
        const auto before=*replica.frame();const auto wire=W::encode(W::intent(before,before.ack+1,op,ray));
        if(!guest->sendTableIntent(wire))return false;pump();if(!publish())return false;pump();
        return replica.frame()->ack==before.ack+1&&replica.frame()->result==expected;
    };
    CHECK(send(BP::Action::PickUp,aim(front,glass),BP::Result::Applied));
    CHECK(replica.frame()->holder==peer);
    CHECK(transit(rear));CHECK(send(BP::Action::Fill,aim(rear,BP::tapWorld),BP::Result::Applied));
    CHECK(replica.snapshot().contents==BP::Contents::HeldFull);
    CHECK(send(BP::Action::Drink,{},BP::Result::Applied));
    CHECK(transit(front));CHECK(send(BP::Action::Return,aim(front,glass),BP::Result::Applied));
    CHECK(replica.frame()->holder==W::noHolder&&consumed==4);
    // wrong-direction payload never reaches authority; foreign recipient can't
    // replace a local replica, even if the authenticated host accidentally sends it.
    CHECK(guest->sendTableIntent(W::encode(*authority.frame(peer))));pump();CHECK(consumed==4);
    CHECK(host->sendTableState(peer,W::encode(*authority.frame(0))));pump();CHECK(wrongRecipient==1);
    CHECK(replica.frame()->recipient==peer);
    const auto old=*replica.frame();authority.depart(peer);CHECK(authority.bind(peer,7002));
    replica.reset();CHECK(publish());pump();CHECK(replica.frame()->token!=old.token);
    CHECK(guest->sendTableIntent(W::encode(W::intent(old,old.ack+1,BP::Action::PickUp,aim(front,glass)))));pump();CHECK(consumed==4);
    CHECK(send(BP::Action::PickUp,aim(front,glass),BP::Result::Applied));
    CHECK(send(BP::Action::Abandon,{},BP::Result::Applied));
    CHECK(replica.frame()->holder==W::noHolder&&consumed==6&&bad==0);
    std::cout<<"Virtual pint Steam local socket PASS: reliable peer-scoped route, host admitted poses, pickup/fill/drink/return, wrong direction/recipient, old token and abandon\n";
}

