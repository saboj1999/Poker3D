#include "CatWire.h"
#include <cstdio>
using namespace Poker3D;
using namespace Poker3D::Net;
int main() {
    for(unsigned seed : {1u,19u,9835u}) {
        CatBehavior cat(false,seed);
        unsigned seen=0;
        CatMotion previous=CatMotion::Idle;
        for(unsigned frame=0;frame<120000;++frame) {
            cat.tick(.05f,frame%1000<150,false);
            const auto f=catFrame(cat);
            CatFrame echo;
            if(!decodeCat(encodeCat(f),echo) || echo.motion!=f.motion) return 1;
            if(f.motion==CatMotion::SeatedIdle && previous!=CatMotion::SitDown && previous!=CatMotion::SeatedIdle) return 2;
            if(f.motion==CatMotion::StandUp && previous!=CatMotion::SeatedIdle && previous!=CatMotion::StandUp) return 3;
            previous=f.motion;
            const auto target=[&](glm::vec3 p,float d) {
                return glm::distance(f.pos+glm::vec3(std::sin(f.yaw),0.f,std::cos(f.yaw))*d,p)<.001f;
            };
            if(f.motion==CatMotion::Eat && !target(CatBehavior::foodProp,.275f)) return 4;
            if(f.motion==CatMotion::Drink && !target(CatBehavior::waterProp,.275f)) return 5;
            if(f.motion==CatMotion::MousePlay && !target(CatBehavior::mouseProp,.445f)) return 6;
            if((f.motion==CatMotion::MouseSwat || f.motion==CatMotion::MouseLoop) &&
                !target(CatBehavior::mouseProp,.29f)) return 7;
            seen|=1u<<static_cast<unsigned>(f.motion);
            constexpr auto newlyRequired=((1u<<static_cast<unsigned>(CatMotion::Count))-1u)&~((1u<<static_cast<unsigned>(CatMotion::Run))-1u);
            if((seen&newlyRequired)==newlyRequired) break;
        }
        constexpr auto newlyRequired=((1u<<static_cast<unsigned>(CatMotion::Count))-1u)&~((1u<<static_cast<unsigned>(CatMotion::Run))-1u);
        if((seen&newlyRequired)!=newlyRequired) {std::printf("seed %u missing mask %x\n",seed,newlyRequired&~seen);return 8;}
    }
    auto f=catFrame(CatBehavior{});
    f.motion=CatMotion::Count;
    CatFrame ignored;
    if(decodeCat(encodeCat(f),ignored)) return 9;
    CatReplica replica;
    f.motion=CatMotion::SeatedIdle; f.phase=.98f;
    replica.receive(f);
    f.phase=.02f; replica.receive(f); replica.tick(.025f);
    const auto mid=replica.sample().phase;
    if(mid>.08f && mid<.92f) return 10;
    std::puts("Cat v21 AI: all 11 additions dispatched and round-tripped across three seeds; bowl/toy alignment, seat transitions and loop wrap passed.");
}
