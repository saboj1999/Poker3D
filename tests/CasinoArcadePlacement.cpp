#include "CasinoArcadePlacement.h"
#include "arcade/CabinetFocus.h"
#include "CasinoGameplayLayout.h"
#include "WalkController.h"
#include "CasinoInteriorStairs.h"
#include "PokerTableLayout.h"
#include "RouletteSeatPose.h"
#include "BaccaratPresentation.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace A=CasinoArcade;namespace P=PinballPlacement;
int main(){
    WalkController w{{0,1.464f,0},49.f,31.f,{},{},CasinoGameplayLayout::permitsFeet};
    w.grandStations=true;w.crapsPreview=true;w.bubblePreview=true;w.pinballPreview=true;w.pinballOnline=true;w.secondTable=CasinoGameplayLayout::pokerOrigins[1];
    Slots::Cabinet::enabled=true;
    std::vector<ChairCollisions::Box> chairs;
    using L=CasinoGameplayLayout;
    for(auto origin:L::pokerOrigins)for(auto local:PokerTableLayout::localSeats)chairs.push_back(ChairCollisions::poker(origin+local.anchor));
    for(unsigned t=0;t<2;++t){
        for(unsigned i=0;i<RouletteSeatPose::anchors.size();++i)chairs.push_back(ChairCollisions::roulette(L::rouletteOrigins[t]+RouletteSeatPose::anchors[i],i==RouletteSeatPose::endSeat));
        for(auto p:BaccaratPresentation::seats)chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(0,t)+p));
        for(glm::vec3 p:{glm::vec3(1.46863f,0,.38925f),glm::vec3(.58073f,0,1.14069f),glm::vec3(-.58073f,0,1.14069f),glm::vec3(-1.46863f,0,.38925f)})chairs.push_back(ChairCollisions::poker(L::cardTableOrigin(1,t)+p));
    }
    w.chairs=chairs;
    unsigned samples=0;
    auto clear=[&](glm::vec3 p){if(!w.usable(p)){std::cerr<<"Blocked "<<p.x<<","<<p.z<<'\n';return false;}
        const auto eye=p+glm::vec3(0,1.464f,0);const auto support=CasinoInteriorStairs::support(eye,eye);++samples;return support&&std::abs(support->y-1.464f)<.08f;};
    for(int x=-12;x<=12;++x)for(int z=-12;z<=32;++z)assert(clear(A::origin+glm::vec3(x*.05f,0,z*.05f)));
    w.arcadePreview=true;assert(!w.usable(A::origin));assert(A::blocksCamera(true,A::screen,.14f));assert(!A::blocksCamera(true,A::view,.14f));
    for(int x=-6;x<=6;++x)for(int z=22;z<=31;++z){const auto p=A::origin+glm::vec3(x*.05f,0,z*.05f);assert(clear(p));assert(A::approach(true,p,{0,0,-1}));assert(!A::approach(true,p,{0,0,1}));assert(!A::approach(false,p,{0,0,-1}));}
    assert(!A::approach(true,A::stand+glm::vec3(0,5.44f,0),{0,0,-1}));assert(!A::approach(true,A::origin,{0,0,-1}));
    // Local arcade approach strip; global route connection is tested by Layout338Routes.
    const auto a=A::stand+glm::vec3(0,0,1.5f),b=A::stand;for(int i=0;i<=50;++i)for(int side=-3;side<=3;++side)assert(clear(glm::mix(a,b,float(i)/50)+glm::vec3(0,0,float(side)*.05f)));
    assert(A::blocksSweep(true,A::origin+glm::vec3(-2,0,0),A::origin+glm::vec3(2,0,0)));
    assert(!A::blocksSweep(false,A::origin+glm::vec3(-2,0,0),A::origin+glm::vec3(2,0,0)));
    assert(!A::blocksSweep(true,A::origin+glm::vec3(-2,0,1.25f),A::origin+glm::vec3(2,0,1.25f)));
    assert(!A::blocksSweep(true,A::origin+glm::vec3(-2,5.44f,0),A::origin+glm::vec3(2,5.44f,0)));
    assert(A::fitFov(1280,720)==52.f&&A::fitFov(720,960)>52.f);
    workshop::KeyFence fence;std::array<bool,GLFW_KEY_LAST+1> keys{};
    auto read=[&](int key){return keys[key];};keys[GLFW_KEY_E]=keys[GLFW_KEY_A]=keys[GLFW_KEY_SPACE]=true;fence.rebase(read);
    assert(!fence.edge(GLFW_KEY_E,true)&&!fence.held(GLFW_KEY_A,true)&&!fence.edge(GLFW_KEY_SPACE,true));
    assert(!fence.edge(GLFW_KEY_E,false)&&!fence.held(GLFW_KEY_A,false)&&!fence.edge(GLFW_KEY_SPACE,false));
    assert(fence.edge(GLFW_KEY_E,true)&&fence.held(GLFW_KEY_A,true)&&fence.edge(GLFW_KEY_SPACE,true));
    assert(!fence.edge(GLFW_KEY_E,true)&&!fence.edge(GLFW_KEY_SPACE,true));
    std::cout<<"Casino Arcade supported cabinet, approach and local aisle "<<samples<<" samples; correct lower-floor/face/disabled/camera/FOV gates PASS\n";
}
