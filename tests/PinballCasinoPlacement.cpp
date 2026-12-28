#include "CasinoGameplayLayout.h"
#include "WalkController.h"
#include "CasinoInteriorStairs.h"
#include <iostream>
#include <stdexcept>

using namespace Poker3D;
namespace P=PinballPlacement;
using L=CasinoGameplayLayout;

int main() try {
    WalkController w{{0,1.464f,0},49.f,31.f,{},{},L::permitsFeet};
    w.grandStations=true;
    w.crapsPreview=true;
    w.bubblePreview=true;
    w.secondTable=L::pokerOrigins[1];
    unsigned samples=0;
    auto require=[](bool ok,const char* msg, glm::vec3 p){
        if(!ok){std::cerr<<msg<<" at "<<p.x<<","<<p.y<<","<<p.z<<"\n";throw std::runtime_error(msg);}
    };
    auto clear=[&](glm::vec3 p){
        ++samples;
        require(w.usable(p),"cabinet pad or aisle conflicts with an existing fixture",p);
        const auto supported=CasinoInteriorStairs::support(p+glm::vec3(0,1.464f,0),p+glm::vec3(0,1.464f,0));
        require(supported && std::abs(supported->y-1.464f)<.08f,"missing ground support",p);
    };
    for(unsigned i=0;i<P::onlineOrigins.size();++i){
        const auto o=P::onlineOrigins[i];
        for(int x=-12;x<=12;++x)
            for(int z=-18;z<=40;++z)
                clear(o+glm::vec3(float(x)*.05f,0,float(z)*.05f));
        for(int x=-5;x<=5;++x)for(int z=22;z<=30;++z){
            const auto p=o+glm::vec3(float(x)*.05f,0,float(z)*.05f);
            const auto match=P::onlineApproach(true,p,{0,0,-1});
            require(match && *match==i && !P::onlineApproach(true,p,{0,0,1}),"wrong cabinet or facing admitted",p);
            require(!P::blocksOnlineWalk(true,p),"approach caught by cabinet body",p);
        }
        require(P::blocksOnlineWalk(true,o)&&P::blocksOnlineCamera(true,o+glm::vec3(0,.8f,0),.14f),
                "cabinet lacks local walk or camera guard",o);
        require(!P::blocksOnlineWalk(false,o)&&!P::onlineApproach(false,P::standAt(o),{0,0,-1}),
                "missing assets must leave no phantom furniture",o);
        require(!P::onlineApproach(true,P::standAt(o)+glm::vec3(0,5.44f,0),{0,0,-1}),
                "upper floor accidentally targets lower cabinet",o);
        for(unsigned j=0;j<i;++j){
            const auto a=P::onlineOrigins[j];
            require(glm::length(o-a)>2.0f,"neighbor cabinet overlaps reserved approach pad",o);
        }
    }
    w.pinballPreview=true;
    require(w.usable(P::onlineOrigins[1]),"solo must retain no second body",P::onlineOrigins[1]);
    w.pinballOnline=true;
    require(!w.usable(P::onlineOrigins[1]),"online must add second body",P::onlineOrigins[1]);
    // Continuous public aisle (30 cm wide) around the prize queue joining all
    // cabinet fronts. Check live four-cabinet collision, not empty-room paths.
    const std::array<glm::vec3,5> aisle{{
        P::standAt(P::onlineOrigins[2]),P::standAt(P::onlineOrigins[1]),
        {-7.35f,0.f,-1.73f},P::standAt(P::onlineOrigins[0]),P::standAt(P::onlineOrigins[3])
    }};
    for(unsigned i=1;i<aisle.size();++i) {
        const auto a=aisle[i-1], delta=aisle[i]-a;
        const auto tangent=glm::normalize(glm::vec3{-delta.z,0,delta.x});
        const int n=static_cast<int>(std::ceil(glm::length(delta)/.05f));
        for(int k=0;k<=n;++k)for(int side=-3;side<=3;++side)
            clear(a+delta*(float(k)/float(n))+tangent*(float(side)*.05f));
    }
    std::cout<<"Four cabinet pads, ground support, public aisle and indexed interaction PASS: "<<samples<<" samples\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
