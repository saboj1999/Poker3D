#include "BubbleMultiFocus.h"
#include <iostream>
#include <iomanip>
// Exact source-emitted preview fixture, not a gameplay engine or live wager.
using namespace Poker3D;
namespace V=BubbleMultiPresentation;namespace P=BubbleMultiPlacement;
int main(){
 std::cout<<std::setprecision(9);
 for(auto id:{V::Id::Crown,V::Id::Personal}){
  const char* name=id==V::Id::Crown?"crown":"personal";
  BubbleSolo::PublicView v{BubbleSolo::Phase::Result,id==V::Id::Crown?9u:0u,{},0,
   id==V::Id::Crown?CrapsRound::Dice{4,5}:CrapsRound::Dice{3,4},
   id==V::Id::Crown?BubbleSolo::LineEvent::PointSet:BubbleSolo::LineEvent::ComeoutDecision,1};
  const auto origin=P::origin(id);
  for(unsigned seat=0;seat<BubbleMultiMachine::seatCount(id);++seat){
   auto focus=BubbleMultiFocus::compose({id,seat},640.f/480.f).value();
   std::cout<<"view,"<<name<<','<<seat;
   for(auto p:{focus.basis.eye-origin,focus.basis.forward,focus.basis.up})std::cout<<','<<p.x<<','<<p.y<<','<<p.z;
   std::cout<<','<<focus.lens<<'\n';
  }

  for(auto& f:V::faces)if(f.machine==id&&f.role==V::Role::Display)for(auto &g:V::glyphs(f,v)){
   std::cout<<"glyph,"<<name<<','<<unsigned(g.value);
   for(auto point:{g.tl,g.tr,g.bl,g.br}){point-=origin;std::cout<<','<<point.x<<','<<point.y<<','<<point.z;}
   std::cout<<','<<g.uv.u<<','<<g.uv.v<<','<<g.uv.u1<<','<<g.uv.v1<<'\n';
  }
  for(unsigned i=0;i<2;++i){
   auto m=V::settledDie(id,i,v).value();m[3]-=glm::vec4(origin,0);
   std::cout<<"die,"<<name<<','<<i;
   for(unsigned col=0;col<4;++col)for(unsigned row=0;row<4;++row)std::cout<<','<<m[col][row];
   std::cout<<'\n';
  }
 }
}
