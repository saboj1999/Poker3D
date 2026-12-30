#pragma once
#include "MixedPatronRoaming.h"
#include "NpcNavigation.h"
#include "CasinoArrival.h"
#include "RouletteSeatPose.h"
#include "BaccaratPresentation.h"
#include <filesystem>
namespace Poker3D::MixedPoker {
struct RoamingFixture {
    using L=CasinoGameplayLayout;
    std::vector<ChairCollisions::Box> chairs;
    WalkController walk{{0,1.464f,0},L::floorHalf.x,L::floorHalf.z};
    RoamingPatron patron;
    bool blocked=false,usingCache=false;
    bool setup(Identity id,PokerTableLayout table,const std::filesystem::path& cache){
        for(auto origin:L::pokerOrigins)for(auto local:PokerTableLayout::localSeats)
            chairs.push_back(ChairCollisions::poker(origin+local.anchor));
        for(unsigned t=0;t<2;++t){
            for(unsigned i=0;i<RouletteSeatPose::anchors.size();++i)
                chairs.push_back(ChairCollisions::roulette(L::rouletteOrigins[t]+RouletteSeatPose::anchors[i],i==RouletteSeatPose::endSeat));
            for(auto p:BaccaratPresentation::seats)chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(0,t)+p));
            for(glm::vec3 p:{glm::vec3(1.46863f,0,.38925f),glm::vec3(.58073f,0,1.14069f),
                             glm::vec3(-.58073f,0,1.14069f),glm::vec3(-1.46863f,0,.38925f)})
                chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(1,t)+p));
        }
        chairs.push_back({L::chessOrigin+glm::vec3(0,.381f,0),{.43f,.381f,.38f}});
        for(float z:{.6245f,-.6245f})chairs.push_back({L::chessOrigin+glm::vec3(0,.478f,z),{.24f,.478f,.237f}});
        walk.roomNavigation=L::permitsFeet;walk.roomSupport=CasinoInteriorStairs::support;
        walk.grandStations=true;walk.chairs=chairs;walk.secondTable=L::pokerOrigins[1];
        walk.crapsPreview=walk.pinballPreview=walk.pinballOnline=walk.bubblePreview=true;
        Slots::Cabinet::enabled=true;
        auto clear=[this](glm::vec3 p){return NpcNavigation::clear(walk,p);};
        auto step=[this](glm::vec3 a,glm::vec3 b){return !blocked&&NpcNavigation::segment(walk,a,b);};
        NpcPractice::Navigate route=[step](glm::vec3 a,glm::vec3 b)->std::optional<NpcPractice::Path>{
            if(!step(a,b))return {};return NpcPractice::Path{b};};
        std::optional<glm::vec3> longRest;
#ifdef POKER3D_NPC_NAV
        if(auto mesh=NpcNavigation::load(cache)){
            route=NpcNavigation::provider(walk,std::move(mesh));usingCache=true;
            longRest=L::shellOrigin+glm::vec3{-36,0,0};
        }
#else
        (void)cache;
#endif
        return patron.configure(id,table,route,clear,step,longRest);
    }
};
}
