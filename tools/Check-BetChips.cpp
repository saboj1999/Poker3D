#include "../src/BetChips.h"

#include <array>
#include <iostream>

int main() {
    using namespace Poker3D::chipPhysics;
    constexpr std::array<glm::vec3,4> seats{{{-1.15f,0,.49f},{-.45f,0,.69f},{.45f,0,.69f},{1.15f,0,.49f}}};
    for (const auto& s : seats) for (unsigned i=0; i<16; ++i) {
        const auto start=insideFelt({s.x,.89f,s.z});
        const float t=.54f+.17f*i/15.f;
        const glm::vec3 target{.31f,Poker3D::chipPhysics::floor,-.02f};
        auto initial=(target-start)/t;
        initial.y+=.5f*gravity*t;
        Chip c{start,initial,glm::normalize(glm::vec3(1,.7f,.2f)),glm::quat(1,0,0,0),13.f+i*.75f};
        float maxY=c.pos.y, minY=c.pos.y;
        for(int it=0; it<360 && !c.stopped; ++it) {
            step(c,tick);
            maxY=std::max(maxY,c.pos.y);minY=std::min(minY,c.pos.y);
            if(glm::length(insideFelt(c.pos)-c.pos)>1e-5f) return 2;
        }
        if(!c.stopped || maxY<1.1f || minY<Poker3D::chipPhysics::floor-1e-5f || c.impacts==0 ||
           std::abs(c.pos.y-Poker3D::chipPhysics::floor)>1e-5f || std::abs((c.rotation*glm::vec3(0,1,0)).y-1.f)>1e-5f ||
           glm::length(glm::vec2(c.pos.x-target.x,c.pos.z-target.z))>.30f) {std::cerr<<"i="<<i<<" arc="<<maxY<<" min="<<minY<<" stopped="<<c.stopped<<" impact="<<c.impacts<<" final="<<c.pos.x<<","<<c.pos.y<<","<<c.pos.z<<" age="<<c.age<<"\n"; return 3;}
    }
    std::cout<<"64 tosses: visible arc, at least one bounce, within felt, and settled flat.\n";
}
