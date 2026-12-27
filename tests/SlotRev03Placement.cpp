#include "CasinoGameplayLayout.h"
#include "CasinoInteriorStairs.h"
#include "PokerTableLayout.h"
#include "RoulettePlacement.h"
#include "RouletteSeatPose.h"
#include "WalkController.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace Poker3D;
using L=CasinoGameplayLayout;
namespace S=CasinoInteriorStairs;
namespace C=Slots::Cabinet;
namespace R=RoulettePlacement;
int main(){
    std::vector<ChairCollisions::Box> chairs;
    constexpr auto roulette=RouletteSeatPose::anchors;
    constexpr std::array<glm::vec3,4> blackjack{{{1.46863f,0,.38925f},{.58073f,0,1.14069f},{-.58073f,0,1.14069f},{-1.46863f,0,.38925f}}};
    constexpr std::array<glm::vec3,4> baccarat{{{-1.5186f,0,.70787f},{-.58342f,0,1.23449f},{.58342f,0,1.23449f},{1.5186f,0,.70787f}}};
    for(unsigned t=0;t<2;++t){
        for(auto s:PokerTableLayout::localSeats)chairs.push_back(ChairCollisions::poker(L::pokerOrigins[t]+s.anchor));
        for(unsigned i=0;i<roulette.size();++i)chairs.push_back(ChairCollisions::roulette(R::localToWorld(roulette[i],t),i==RouletteSeatPose::endSeat));
        for(auto a:blackjack)chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(1,t)+a));
        for(auto a:baccarat)chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(0,t)+a));
    }
    chairs.push_back({L::chessOrigin+glm::vec3(0,.381f,0),{.43f,.381f,.38f}});
    for(float side:{1.f,-1.f})chairs.push_back({L::chessOrigin+glm::vec3(0,.478f,.6245f*side),{.24f,.478f,.237f}});
    WalkController walk{L::lobbySpawn+glm::vec3(0,1.464f,0),49.f,45.f,{},L::pokerOrigins[1],L::permitsFeet};
    walk.roomSupport=S::support;walk.chairs=chairs;walk.grandStations=true;walk.crapsPreview=true;
    auto valid=[&](glm::vec3 feet){
        const auto eye=feet+glm::vec3(0,S::eyeHeight,0);
        const auto a=S::support(eye,eye);
        return a&&std::abs(a->y-eye.y)<.02f && walk.clearJukeboxes(*a) &&
            !ReserveCashier::blocksWalk(*a,PlayerColliderDebug::controllerRadius) &&
            (feet.y>1.f||walk.clearGroundProps(*a));
    };
    unsigned checks=0,bad=0,approachBad=0,buttons=0;
    for(unsigned id=0;id<C::instances.size();++id){
        const auto b=C::design(id).bounds;
        C::enabled=false;
        unsigned localBad=0,localApproachBad=0;
        for(unsigned i=0;i<8;++i)for(unsigned k=0;k<8;++k){
            auto p=C::toWorld(id,{glm::mix(b.min.x,b.max.x,i/7.f),0,glm::mix(b.min.z,b.max.z,k/7.f)});
            ++checks;if(!valid(p))++localBad;
        }
        C::enabled=true;
        for(unsigned k=0;k<6;++k){auto eye=C::closeupEye(id);auto direction=glm::normalize(C::toWorld(id,C::design(id).buttons[k].pivot)-eye);assert(C::pickControl(id,eye,direction)==k);++buttons;}
        for(unsigned i=0;i<7;++i)for(unsigned j=0;j<13;++j){
            const float z=glm::mix(std::max(b.max.z+.25f,.65f),std::max(b.max.z+.25f,.65f)+1.2f,j/12.f);
            auto p=C::toWorld(id,{glm::mix(-.3f,.3f,i/6.f),0,z});
            ++checks;if(!valid(p))++localApproachBad;
        }
        if(localBad||localApproachBad)std::cout<<"Slot "<<id<<" support/clearance "<<localBad<<" approach "<<localApproachBad<<'\n';
        bad+=localBad;approachBad+=localApproachBad;
    }
    std::cout<<"Rev03 "<<checks<<" machine/support/approach checks, body failures "<<bad<<", approach failures "<<approachBad<<", exact physical controls "<<buttons<<'\n';
    return (bad||approachBad)?1:0;
}
