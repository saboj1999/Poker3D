#include "ChessSteamRoom.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>
using namespace chess;
namespace net=Poker3D::Net;
#define REQUIRE(expr) do{if(!(expr)){std::cerr<<"line "<<__LINE__<<": "<<#expr<<'\n';return 1;}}while(false)
int main(){
    HSteamNetConnection remote{};
    auto host=net::SteamRoom::hiddenCardHost(remote);
    REQUIRE(host);
    auto guest=net::SteamRoom::hiddenCardClient(remote);
    REQUIRE(guest);
    bool guestPermitted=false;
    SteamBinding a(*host,[&](unsigned slot,int color){return (slot==0 && color==0) || (slot==1 && color==1 && guestPermitted);});
    SteamBinding b(*guest);
    const net::Pose hostPose{0,.4f,0,0,0,0,true},guestPose{1,.4f,0,0,0,0,true};
    auto pump=[&]{
        for(unsigned i=0;i<20;++i) {
            host->tick(.05f,hostPose);a.update();guest->tick(.05f,guestPose);b.update();
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    };
    pump(); REQUIRE(host->peerReady(1) && guest->slot()==1 && b.state().match==1);
    REQUIRE(a.sit(0)); REQUIRE(b.sit(1));pump();
    REQUIRE(!a.seat(1) && b.state().phase==Phase::Waiting);
    guestPermitted=true; REQUIRE(b.sit(1));pump();
    REQUIRE(a.seat(1)==1 && b.seat(1)==1 && a.state().revision==b.state().revision);
    REQUIRE(b.state().legal[12] & (1ULL<<28));
    const auto previous=b.state();
    // A guest-supplied authoritative packet is consumed and ignored by host.
    auto fake=previous;fake.revision+=10;
    REQUIRE(guest->sendTableIntent(wire::encodeState(fake)));pump();
    REQUIRE(a.state().revision==previous.revision);
    REQUIRE(a.move({13,21}));pump();REQUIRE(!b.state().whiteToMove);
    const auto revision=b.state().revision;
    REQUIRE(b.move({52,36}));pump();
    REQUIRE(b.state().revision>revision && b.state().lastMove.to==36 && b.state().whiteToMove);
    REQUIRE(b.stand());pump();REQUIRE(!b.seat(1) && b.state().participants[1]==2);
    REQUIRE(a.move({14,30}));pump();REQUIRE(!b.state().whiteToMove);
    REQUIRE(b.move({59,31}));pump();REQUIRE(a.state().phase==Phase::Playing);
    REQUIRE(b.sit(1));pump();REQUIRE(b.seat(1)==1);
    REQUIRE(b.move({59,31}));pump();
    REQUIRE(a.state().phase==Phase::Finished && b.state().outcome==Outcome::BlackWins && b.state().checkSquare==4);
    REQUIRE(a.rematch());REQUIRE(b.rematch());pump();
    REQUIRE(b.state().match==2 && b.state().phase==Phase::Playing);
    std::cout<<"Steam local socket chess seat admission, role separation, stand/reseat, move and rematch passed\n";
}
