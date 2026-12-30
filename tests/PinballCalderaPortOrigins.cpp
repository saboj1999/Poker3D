#include "../src/PinballCalderaPort.h"
#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>

namespace P=Poker3D::PinballCaldera;
namespace C=Poker3D::PinballMidnight;
namespace E=Poker3D::PinballNativeEvents;
void require(bool ok,const char* message) {
    if(!ok) { std::cerr<<"FAIL "<<message<<'\n';std::exit(1); }
}

int main() {
    constexpr std::array<glm::vec3,4> origins{{
        Poker3D::PinballPlacement::origin,{18.f,0,-23.f},{-38.f,5.44f,1.2f},{44.f,5.44f,-16.f}
    }};
    P::Engine engine;
    std::array<std::unique_ptr<P::Port>,4> ports;
    std::array<E::Session,4> sessions;
    std::array<unsigned,4> ids{};
    const auto near=[](glm::vec3 a,glm::vec3 b){return glm::distance(a,b)<2.e-5f;};
    std::size_t fixtures=0;
    for(unsigned i=0;i<ports.size();++i) {
        const auto first=engine.bodies.size();
        if(i==0) ports[i]=std::make_unique<P::Port>(engine,0u,true);
        else if(i%2==1) ports[i]=std::make_unique<P::Port>(engine,0u,true,origins[i]);
        else ports[i]=std::make_unique<P::Port>(engine,0u,origins[i],true);
        require(ports[i]->placementOrigin()==origins[i],"instance placement retained");
        if(!i) fixtures=engine.bodies.size()-first;
        require(fixtures>=20 && engine.bodies.size()-first==fixtures,"fixture count per cabinet");
        for(std::size_t j=0;j<fixtures;++j)
            require(near(engine.bodies[first+j].position-origins[i],engine.bodies[j].position-origins[0]),
                    "all fixtures preserve local positions");
        for(const auto local:{C::Vec{.1,.2},C::Vec{-.2,1.16},C::Vec{0.,-.045}}) {
            const auto at=P::world(local,.019f,origins[i]);const auto got=P::sample(at,origins[i]);
            require(std::abs(got.xy.x-local.x)<.00002 && std::abs(got.xy.s-local.s)<.00002 &&
                    std::abs(got.height-.019)<.00002,"ground/upper projection and inverse");
        }
    }
    for(unsigned i=0;i<ports.size();++i) {
        auto& s=sessions[i];require(s.open(),"four independent native sessions");
        s.advanceInput(.01,{});
        for(unsigned t=0;t<8;++t)s.advanceInput(.10,{true,false,false});
        s.advanceInput(.01,{});
        E::sync(ports[i].get(),s,.01);
        ids[i]=ports[i]->currentBallId();
        require(ids[i]!=INVALID_ID && s.view().phase==C::Phase::Playing,"actual port launch");
        require(near(*ports[i]->currentBallPosition(),P::world(C::launchPosition,float(C::radius)+.001f,origins[i])),"launch uses cabinet local anchor");
        for(unsigned j=0;j<i;++j)require(ids[i]!=ids[j],"independent ball body IDs");
    }
    for(unsigned i=0;i<ports.size();++i) {
        engine.bodies[ids[i]].position=P::world({0,.38},float(C::radius),origins[i]);
        E::sync(ports[i].get(),sessions[i],.016);
        require(std::abs(sessions[i].view().ball.s-.38)<.00002,"native sampled ball is local");
    }
    engine.bodies[ids[1]].position=P::world({0,-.07},float(C::radius),origins[1]);
    E::sync(ports[1].get(),sessions[1],.016);
    require(!engine.bodies[ids[1]].live && sessions[1].view().ballNumber==2,"one real port drain isolated");
    for(unsigned i:{0,2,3})require(engine.bodies[ids[i]].live && sessions[i].view().ballNumber==1,"other balls unchanged");
    ports[2].reset();
    require(!engine.bodies[ids[2]].live,"one cabinet tear-down removes its ball");
    for(unsigned i:{0,3})require(engine.bodies[ids[i]].live,"other cabinets remain live after destruction");
    for(auto& p:ports)p.reset();
    for(const auto& b:engine.bodies)require(!b.live,"no native body leaks");
    std::cout<<"PINBALL PORT PASS: four translated native instances with shared engine, all fixtures and launch/read/drain/teardown isolated\n";
}
