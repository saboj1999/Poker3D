#include "LiveNpcPopulation.h"
#include "MixedPatronRoamingFixture.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(int argc,char** argv){
    assert(argc==2);MixedPoker::RoamingFixture fixture;const PokerTableLayout table{1,CasinoGameplayLayout::pokerOrigins[1]};
    assert(fixture.setup(MixedPoker::Identity::npc(101,1),table,argv[1]));
    auto mesh=NpcNavigation::load(argv[1]);assert(mesh);
    auto clear=[&](glm::vec3 p){return NpcNavigation::clear(fixture.walk,p);};
    auto step=[&](glm::vec3 a,glm::vec3 b){return NpcNavigation::segment(fixture.walk,a,b);};
    NpcWallet::Registry wallets;assert(wallets.ensure({101,1},1000)&&wallets.ensure({103,1},1000));
    NpcPopulation::LiveRoam live;assert(live.configure(8,wallets,NpcNavigation::provider(fixture.walk,mesh),clear,step,fixture.patron.feet()));
    auto initial=live.all();std::array<float,8> motion{};NpcPopulation::LiveReplica guest;NpcPopulation::LiveRoam::PeerCursor cursor;
    unsigned packets=0;for(unsigned i=0;i<600;++i){live.tick(.1f);auto now=live.all();assert(now.size()==8);
        for(unsigned j=0;j<now.size();++j){auto a=initial[j].pose,b=now[j].pose;glm::vec3 from(a.x,a.y,a.z),to(b.x,b.y,b.z);
            assert(clear(to)&&glm::distance(from,to)<=.146f&&now[j].npc==initial[j].npc&&now[j].table==2);
            motion[j]+=glm::distance(from,to);assert(wallets.balance({now[j].npc.id,1})==1000&&!wallets.active({now[j].npc.id,1}));}
        initial=now;
        auto frames=live.collect({0,0,0},float(i)*.1f,cursor);assert(frames.size()<=4);packets+=unsigned(frames.size());
        for(auto& f:frames){const auto b=MixedPoker::Wire::encodeRoamer(f);assert(!b.empty());guest.receive(b);}
    }
    for(auto d:motion)assert(d>10.f);assert(guest.all().size()==8);
    auto invalid=live.all().front();invalid.npc.id=101;assert(MixedPoker::Wire::encodeRoamer(invalid).empty());
    invalid=live.all().front();invalid.table=1;invalid.stool=2;assert(MixedPoker::Wire::encodeRoamer(invalid).empty());
    std::cout<<"Live extra population PASS: eight independently walking validated routes, distinct wallets, "<<packets<<" bounded typed snapshots.\n";
}
