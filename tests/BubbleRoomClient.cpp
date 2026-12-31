#include "BubbleRoomClient.h"
#include <iostream>
#include <vector>

using namespace Poker3D;
namespace B=BubbleRoom;
#define CHECK(e) do {if(!(e)){std::cerr<<__LINE__<<": "<<#e<<'\n';return 1;}}while(false)
int main(){
    B::ClientControls ui;
    std::optional<B::OwnState> s=B::OwnState{};
    s->recipient=1;s->token.peerGeneration=5;s->version={1,1};
    std::vector<B::Intent> sent;
    const auto send=[&](const B::Intent& i){sent.push_back(i);return B::validIntent(i);};
    B::Tick now=1;
    const auto input=[&](CrapsSolo::Keys k={},bool ready=true){return ui.update(k,ready,1,s,now++,send);};
    CHECK(!input({.enter=true})&&!input({.enter=true}));
    CHECK(!input()&&input({.enter=true})&&sent.back().action==B::Action::Claim);
    CHECK(ui.capture(s)&&!input()&&ui.capture(s)&&sent.size()==1);
    now+=2500;CHECK(!input()&&ui.capture(s)&&!input({.enter=true})&&sent.size()==1); // awaiting host
    s->stand=1;s->token.seatGeneration=9;s->occupants[1]=1;s->acknowledged=1;s->receipt=B::Status::Applied;
    CHECK(!input()&&ui.capture(s));
    CHECK(!input({.rules=true})&&!input()&&!input({.place=true})&&sent.size()==1);
    CHECK(!input()&&!input({.rules=true})&&!input());
    CHECK(!input({.place=true},false)&&!input({.place=true},true)); // held through focus change
    CHECK(!input()&&input({.place=true})&&sent.back().action==B::Action::Place&&sent.back().sequence==2);
    s->ownBets[0]=1;s->acknowledged=2;
    CHECK(!input());
    s->display.phase=B::Phase::Shooter;s->display.shooter=0;
    CHECK(!input({.roll=true})&&sent.size()==2&&!input());
    s->display.shooter=1;
    CHECK(input({.roll=true})&&sent.back().action==B::Action::Shoot);
    s->acknowledged=3;
    CHECK(!input()&&input({.leave=true})&&sent.back().action==B::Action::Leave);
    s->acknowledged=4;s->stand=B::noStand;s->token.seatGeneration=0;s->occupants[1]=B::noStand;
    s->ownLast=B::Report{2,1,1,1,false,false};
    CHECK(!input()&&!ui.capture(s)&&B::ClientControls::stake(*s)==1&&ui.text(*s).status.find("LAST RETURN 2")!=std::string::npos);
    s->token.peerGeneration=6;s->acknowledged=0;
    CHECK(!input({.enter=true})&&!input({.enter=true})&&!input()&&input({.enter=true}));
    CHECK(sent.back().sequence==1&&sent.back().token.peerGeneration==6);
    std::cout<<"Bubble client PASS: held keys, host receipt fencing, private display, shooter and room reset.\n";
}
