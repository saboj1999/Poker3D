#include "../src/PokerPresentation.h"
#include "../src/CardMotion.h"
#include <array>
#include <iostream>

namespace P=Poker3D::PokerPresentation;
namespace M=Poker3D::CardMotion;
static_assert(P::dealPositions(2,{true,true,true,true})==std::array<unsigned,4>{1,2,3,0});
static_assert(P::dealPositions(2,{false,true,true,false})==std::array<unsigned,4>{0,0,1,0});
int main(){
    P::PayoutEdge e;
    if(e.observe(0,false,true) || e.observe(2,false,true) ||
       e.observe(3,true,false) || e.observe(2,false,true) ||
       !e.observe(3,false,true) || e.observe(3,false,true) ||
       e.observe(4,true,false) || !e.observe(4,false,true)) return 1;
    if(P::betLabel(true,45)!="Raise to 45" || P::betLabel(false,10)!="Bet 10" ||
       P::callLabel(0,10)!="Check" || P::callLabel(10,10)!="Call all-in 10") return 2;
    M::Track<4> m;
    m.observe({1,1},{},{},{});
    const auto order=P::dealPositions(2,{true,true,true,true});
    std::array<M::Target,4> targets{};
    for(unsigned i=0;i<4;++i) targets[i]={i==0?M::Surface::Face:M::Surface::Back,
        static_cast<std::uint8_t>(i==0?42:0),{float(i+1),0,0,0},order[i]};
    m.observe({2,2},targets,{},{});
    m.tick(.01f);
    if(!m.sample(3).card.visible() || m.sample(0).card.visible()) return 3;
    m.tick(.1f);
    if(m.sample(0).card.surface!=M::Surface::Back || m.sample(0).card.face!=0) return 4;
    for(int n=0;n<7;++n)m.tick(.1f);
    if(m.sample(0).card.face!=42 || m.sample(1).card.face!=0 || m.sample(1).card.surface!=M::Surface::Back) return 5;
    std::cout<<"Poker presentation PASS: clockwise compact deal, private face timing, payout edge, and action labels.\n";
}
