#include "../src/BetChipPhysics.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <vector>

namespace P=Poker3D::chipPhysics;
using P::Chip;
struct Pot {
    std::array<Chip,P::capacity> items{};
    std::array<Chip*,P::capacity> ids{};
    unsigned count{};
    float carry{};
    P::Contacts events{};
    void add(glm::vec3 p,glm::vec3 v={}) {
        assert(count<items.size());
        auto& c=items[count];c.pos=p;c.velocity=v;ids[count++]=&c;
    }
    void frame(float seconds) {
        carry+=std::clamp(seconds,0.f,.1f);
        const unsigned steps=static_cast<unsigned>(carry/P::tick);
        carry-=steps*P::tick;
        for(unsigned i=0;i<steps;++i) events.merge(P::advance(std::span(ids).first(count)));
    }
    void rest(float dt,float seconds) {
        for(float time=0;time<seconds;time+=dt) frame(dt);
    }
};
int main() {
    Pot live,other;
    for(unsigned i=0;i<8;++i) {
        live.add({.36f+(i%2?.001f:0.f),P::floor+.28f,-.02f});
        live.rest(1.f/250.f,1.8f);
        assert(live.items[i].stopped);
        assert(std::abs(live.items[i].pos.y-(P::floor+i*P::t)) < .001f);
    }
    assert(live.events.felt>.5f && live.events.chip>.5f);
    const auto peak=live.items[7].pos;
    other.add({.36f,P::floor+.55f,-.02f});
    other.rest(.09f,3.f);
    assert(other.items[0].stopped && std::abs(other.items[0].pos.y-P::floor)<.0002f);
    assert(other.events.felt>.5f && other.events.chip==0.f);
    assert(live.items[7].pos==peak);
    live.rest(.1f,4.f);
    assert(live.items[7].pos==peak);
    Pot sides;
    sides.add({0.f,P::floor,0.f});
    sides.rest(.016f,.6f);
    sides.add({-.070f,P::floor,0.f},{1.8f,0.f,0.f});
    sides.rest(.016f,2.f);
    assert(sides.events.chip>.18f);
    assert(sides.items[1].pos.x<=-.037f&&sides.items[1].stopped);
    assert(sides.items[0].pos==glm::vec3(0.f,P::floor,0.f));
    assert(P::insideFelt({0.f,P::floor,.8f}).z<=.491f);
    Pot burst;
    for(unsigned i=0;i<P::capacity;++i) {
        const float x=.29f+(.11f*float(i%8)/7.f);
        const float z=-.080f+(.13f*float(i/8)/7.f);
        burst.add({x,P::floor+.065f+float(i)*.007f,z},{0.f,-1.f,0.f});
        burst.items[i].delay=float(i)*.016f;
    }
    burst.rest(.1f,4.f);
    unsigned raised=0;
    for(unsigned i=0;i<burst.count;++i) {
        assert(burst.items[i].stopped && burst.items[i].pos.y>=P::floor-.00002f);
        raised+=burst.items[i].pos.y>P::floor+P::t*.8f;
    }
    for(unsigned i=0;i<burst.count;++i) for(unsigned j=0;j<i;++j) {
        const auto a=burst.items[i].pos,b=burst.items[j].pos;
        if(std::abs(a.y-b.y)<P::t*.6f) {
            const float separation=std::sqrt(P::planarOverlap(a,b));
            if(separation<P::diameter-.001f)
                std::cerr<<"Overlapping side contacts "<<i<<","<<j<<" r="<<separation<<" at "<<a.y<<","<<b.y<<"\n";
            assert(separation>=P::diameter-.001f);
        }
    }
    assert(raised>10 && burst.events.chip>.30f);
    std::cout<<"Poker disc physics PASS: 8-high stack, "<<raised<<" raised of 64 burst chips, wall/side contact, cap and two independent tables.\n";
}
