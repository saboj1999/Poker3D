#include "RouletteWire.h"
#include "RouletteSeatPose.h"
#include "SeatedGaze.h"
#include "RoulettePlacement.h"
#include "ChairCollisions.h"
#include "WalkController.h"
#include "CasinoInteriorStairs.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(){
    namespace RW=RouletteWire;namespace R=RouletteRound;namespace P=RouletteSeatPose;
    static_assert(RW::seats==4&&P::anchors.size()==4&&Net::capacity==4);
    static_assert(P::cushionId(0,0)==16&&P::cushionId(0,2)==18&&P::cushionId(1,0)==19&&P::cushionId(1,2)==21&&P::cushionId(0,3)==22&&P::cushionId(1,3)==23);
    for(unsigned t=0;t<2;++t)for(unsigned s=0;s<4;++s){
        auto id=P::cushionId(t,s);assert(P::cushionTable(id)==t&&P::cushionStool(id)==s);
        auto a=RoulettePlacement::localToWorld(P::anchors[s],t);
        Net::Pose pose;P::useVisualSeat(pose,a,s);
        assert(pose.x==a.x&&pose.y==a.y+P::visualLift&&pose.z==a.z&&pose.yaw==P::heading(s));
        assert(std::abs(SeatedGaze::fromView(P::cameraYaw(s),-18,P::heading(s)).yaw)<.001f);
        assert(P::nearest(P::anchors[s])==s);
    }
    for(unsigned t=0;t<2;++t){
        auto end=RoulettePlacement::localToWorld(P::anchors[3],t);
        auto box=ChairCollisions::roulette(end,true);
        assert(box.center.x-box.half.x>RoulettePlacement::originAt(t).x+RoulettePlacement::obstacleHalf.x);
        assert(CasinoGameplayLayout::permitsFeet(end));
        auto approach=end+glm::vec3(.60f,0,0);
        assert(P::nearest(RoulettePlacement::worldToLocal(approach,t))==3);
        assert(CasinoGameplayLayout::permitsFeet(approach)&&!box.blocks(approach));
        auto eye=approach+glm::vec3(0,CasinoInteriorStairs::eyeHeight,0);
        auto support=CasinoInteriorStairs::support(eye,eye);
        assert(support&&std::abs(support->y-eye.y)<.01f);
        std::array chairs{box};WalkController walk{eye,49,45,{},CasinoGameplayLayout::pokerOrigins[1],CasinoGameplayLayout::permitsFeet};walk.chairs=chairs;walk.roomSupport=CasinoInteriorStairs::support;walk.grandStations=true;
        const auto exit=walk.chairEgress(end+glm::vec3(0,CasinoInteriorStairs::eyeHeight,0),eye,true);assert(exit&&*exit==eye);
        const auto fallback=walk.chairEgress(end+glm::vec3(0,CasinoInteriorStairs::eyeHeight,0),end,true);assert(fallback&&fallback->x>end.x);
    }
    R::Table table;RW::HostGate gate;std::array<R::Wallet,4>w{{{100,0},{100,0},{100,0},{100,0}}};
    RW::Admission allowed{true,true,true,false},far{true,true,false,false};
    for(unsigned p=0;p<3;++p)assert(gate.apply(p,RW::command(1,0,RW::Action::Sit,p),allowed,0,table,w[p])==RW::Result::Accepted);
    auto c=RW::command(1,0,RW::Action::Sit,3);auto packet=RW::encode(c);assert(RW::decodeCommand(packet)->seat==3);
    auto old=packet;old[3]=0x36;assert(!RW::decodeCommand(old)&&Net::otherProtocol(old));
    assert(gate.apply(3,c,far,0,table,w[3])==RW::Result::Denied);
    assert(gate.apply(3,RW::command(2,0,RW::Action::Sit,2),allowed,0,table,w[3])==RW::Result::Denied);
    assert(gate.apply(3,RW::command(3,0,RW::Action::Sit,3),allowed,0,table,w[3])==RW::Result::Accepted);
    assert((gate.occupied()==RW::Seats{0,1,2,3}));
    assert(RW::nearestAvailable({.01f,.02f,.03f,.04f},gate.occupied())==RW::noSeat);
    assert(table.open(0));
    for(unsigned p=0;p<4;++p)assert(gate.apply(p,RW::command(p==3?4:2,1,RW::Action::Place,RW::noSeat,0,0),allowed,1,table,w[p])==RW::Result::Accepted);
    auto state=RW::makeState(1,3,table.snapshot(2),table,gate,w[3],{});
    auto encoded=RW::encode(state);assert(!encoded.empty()&&RW::decodeState(encoded)->seat[3]==3);
    assert(state.own[0]==1&&state.shownChips(0,0)==1&&state.shownChips(0,3)==1);
    auto duplicate=state;duplicate.seat[3]=2;assert(RW::encode(duplicate).empty());
    assert(gate.apply(3,RW::command(5,0,RW::Action::Stand),allowed,3,table,w[3])==RW::Result::Accepted);
    assert(gate.occupied()[3]==RW::noSeat&&table.zoneStaked(3,0)==1);
    assert(table.tick(15001)&&table.settle("00",w));
    assert(w[3].chips==135&&w[3].tickets==3&&!table.settle("00",w));
    std::cout<<"Roulette fourth seat: 8 stable IDs, two exact supported approaches/egress, 4 remote visual headings, host admits fourth once, duplicate/range/old protocol rejection, four stakes and away settlement PASS\n";
}
