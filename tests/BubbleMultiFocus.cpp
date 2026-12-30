#include "BubbleMultiFocus.h"
#include <cassert>
#include <iostream>
#include <limits>
namespace F=Poker3D::BubbleMultiFocus; namespace V=F::V; namespace P=F::P; namespace PV=Poker3D::PlayView;
int main(){
 unsigned picks=0,glyphs=0,views=0;float min640=1000,minWide=1000,maxLens=0;
 for(auto id:{F::Id::Crown,F::Id::Personal})for(unsigned s=0;s<Poker3D::BubbleMultiMachine::seatCount(id);++s)
 for(auto wh:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{2560,1080},std::pair{720,1280}}){
   F::Seat seat{id,s};F::Session session;
   const F::View relaxed{PV::look({10,1.6,10},{11,1.1,10}),64,1.7f};
   auto a=session.engage(seat,relaxed,PV::aspect(wh.first,wh.second));assert(a);++views;
   maxLens=std::max(maxLens,a->lens);
   auto pr=[&](glm::vec3 w){auto p=PV::project(a->basis,w,a->lens,a->ratio);assert(std::abs(p.x)<.89f&&std::abs(p.y)<.89f);return p;};
   for(auto& f:V::faces)if(f.machine==id&&f.station==s){
     for(auto p:{f.tl,f.tr,f.bl,f.br})pr(P::origin(id)+p);
     if(f.role!=V::Role::Display){
       for(auto [u,v]:{std::pair{.5f,.5f},std::pair{.175f,.175f},std::pair{.825f,.825f}}){
         auto q=pr(P::origin(id)+f.at(u,v));auto h=session.pick(seat,*a,q,true);assert(h&&h->role==f.role);
         assert(!session.pick(seat,*a,q,false)); assert(!session.pick({id,99},*a,q,true));auto stale=*a;stale.lens+=1;assert(!session.pick(seat,stale,q,true));assert(!session.pick(seat,*a,{2,0},true));++picks;
       }
     }else for(auto phase:{Poker3D::BubbleSolo::Phase::Betting,Poker3D::BubbleSolo::Phase::Shooter,Poker3D::BubbleSolo::Phase::Rolling,Poker3D::BubbleSolo::Phase::Result,Poker3D::BubbleSolo::Phase::Waiting})for(auto event:{Poker3D::BubbleSolo::LineEvent::ComeoutDecision,Poker3D::BubbleSolo::LineEvent::PointSet,Poker3D::BubbleSolo::LineEvent::PointMade,Poker3D::BubbleSolo::LineEvent::SevenOut,Poker3D::BubbleSolo::LineEvent::PointRetained}){
       Poker3D::BubbleSolo::PublicView state{phase,6,3,10,Poker3D::CrapsRound::Dice{6,6},event,9};
       for(auto& g:V::glyphs(f,state)){
          auto t=pr(g.tl),b=pr(g.bl);float h=glm::length(glm::vec2((t.x-b.x)*wh.first,(t.y-b.y)*wh.second))*.5f;
          if(wh.first==640)min640=std::min(min640,h); else minWide=std::min(minWide,h); ++glyphs;
       }
     }
   }
   for(auto& d:V::dice)if(d.machine==id)for(auto p:PV::corners({d.settled-glm::vec3(.11f),d.settled+glm::vec3(.11f)}))pr(P::origin(id)+p);
   assert(session.resize(a->ratio)); auto restored=session.restore();assert(restored&&restored->lens==64&&restored->basis.eye==relaxed.basis.eye&&restored->basis.forward==relaxed.basis.forward);
   assert(!session.pick(seat,*a,{0,0},true));assert(!session.restore());
 }
 std::cout<<views<<" views, "<<picks<<" physical click rays, "<<glyphs<<" projected glyphs min640="<<min640<<" minOther="<<minWide<<" maxLens="<<maxLens<<"\n";
 assert(min640>=12 && minWide>=12);
}
