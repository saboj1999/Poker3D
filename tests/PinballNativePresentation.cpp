#include "PinballNativeEvents.h"
#include "PinballPresentation.h"
#include <cassert>
#include <iostream>
namespace C=Poker3D::PinballMidnight;
namespace N=Poker3D::PinballNativeEvents;
namespace P=Poker3D::PinballPresentation;
int main(){
 assert(P::assetsPresent());
 Caldera::Engine::Engine e;P::Visual machine;unsigned colliders=0;
 machine.load(e,[&](glm::vec3,glm::vec3 half){++colliders;assert(half.x>0&&half.y>0&&half.z>0);});
 assert(colliders==1&&P::parts.size()==36&&e.objects.size()==46);
 auto object=[&](const char* name){return e.objects[P::partIndex(name)];};
 auto pos=[](const auto& obj){return glm::vec3(obj->matrix[3]);};
 auto shown=[&](const char* name){return pos(object(name)).y>-500;};
 N::Session s;assert(s.open());s.advanceInput(.01,{});
 machine.update(s.view(),0);
 // Actual local +X flipper export, not rest-baked: check absolute end tip,
 // pivot and inward direction for both flippers at rest AND held.
 auto tipWitness=[&](unsigned i,double angle){
   const char* name=i==0?"flipper-left":"flipper-right";
   const auto obj=object(name);const auto pivot=Poker3D::PinballPlacement::origin+P::parts[P::partIndex(name)].pivot;
   const auto u=glm::vec3(1,0,0),v=glm::normalize(glm::cross(P::normal,u));
   const auto expected=pivot+float(C::flipperLength)*(u*float(std::cos(angle))+v*float(std::sin(angle)));
   const glm::vec3 actual=obj->matrix*glm::vec4(float(C::flipperLength),0,0,1);
   assert(glm::length(pos(obj)-pivot)<1e-6f&&glm::length(actual-expected)<1e-5f);
   assert((i==0&&actual.x>pivot.x)||(i==1&&actual.x<pivot.x));
 };
 tipWitness(0,C::restAngles[0]);tipWitness(1,C::restAngles[1]);
 assert(!shown("flipper-left-contact")&&!shown("flipper-right-contact"));
 assert(pos(e.objects.back()).y<-500); // ready outside a focused cabinet has no cue
 s.advanceInput(.1,{false,true,true});machine.update(s.view(),.1);
 tipWitness(0,C::upAngles[0]);tipWitness(1,C::upAngles[1]);
 assert(!shown("flipper-left-contact")&&!shown("flipper-right-contact")&&s.view().score==0);
 s.advanceInput(.1,{});machine.update(s.view(),.1);
 tipWitness(0,C::restAngles[0]);tipWitness(1,C::restAngles[1]);
 for(int i=0;i<8;++i)s.advanceInput(.1,{true,false,false});
 machine.update(s.view(),0);
 const auto plunger=object("plunger");
 assert(pos(plunger).z>=(Poker3D::PinballPlacement::origin+P::parts[P::partIndex("plunger")].pivot).z+.034f);
 s.advanceInput(.01,{});assert(s.view().phase==C::Phase::AwaitingLaunch);
 machine.update(s.view(),0);assert(shown("ball"));
 auto request=*s.commands().launch;assert(s.acknowledgeLaunch(request.stamp,request.sequence)==N::Receipt::Applied);
 machine.update(s.view(),0);assert(!shown("ball")); // no native pose, no simulated ball
 assert(s.pose({request.stamp,1,{.13,.51},.028})==N::Receipt::Applied);machine.update(s.view(),0);
 const auto target=Poker3D::PinballPlacement::origin+P::field({.13,.51})+.028f*P::normal;
 assert(shown("ball")&&glm::length(pos(object("ball"))-target)<1e-6f);
 machine.update(s.view(),0,true);
 const auto ring=Poker3D::PinballPlacement::origin+P::field({.13,.51})+.006f*P::normal;
 assert(glm::length(pos(e.objects.back())-ring)<1e-6f);
 assert(glm::length(pos(object("ball"))-target)<1e-6f); // guide must not alter the physical visual
 machine.update(s.view(),0,false);assert(pos(e.objects.back()).y<-500);
 unsigned seq=0;
 auto hit=[&](N::Part p,unsigned i=0){return s.contact({s.commands().stamp,++seq,p,i,N::Edge::Begin});};
 for(unsigned i=0;i<3;++i)assert(hit(N::Part::PopBumper,i)==N::Receipt::Applied);
 for(unsigned i=0;i<2;++i)assert(hit(N::Part::Slingshot,i)==N::Receipt::Applied);
 for(unsigned i=0;i<5;++i)assert(hit(N::Part::StationTarget,i)==N::Receipt::Applied);
 for(unsigned i=0;i<3;++i)assert(hit(N::Part::TopLane,i)==N::Receipt::Applied);
 assert(hit(N::Part::Spinner)==N::Receipt::Applied);
 assert(hit(N::Part::Flipper,0)==N::Receipt::Applied&&hit(N::Part::Flipper,1)==N::Receipt::Applied);
 // Actual burst exceeds 16 event ring: dedicated lamp timers retain all hits.
 machine.update(s.view(),0);
 assert(!shown("pop-1")&&shown("pop-1-hit")&&shown("pop-2-hit")&&shown("pop-3-hit"));
 assert(shown("slingshot-left-hit")&&shown("slingshot-right-hit"));
 for(unsigned i=1;i<=5;++i)assert(shown(("bank-"+std::to_string(i)+"-hit").c_str()));
 for(unsigned i=1;i<=3;++i)assert(shown(("rollover-"+std::to_string(i)+"-hit").c_str()));
 assert(shown("spinner-hit")&&shown("flipper-left-contact")&&shown("flipper-right-contact"));
 assert(s.view().score==10550);
 unsigned digits=0;for(std::size_t i=P::parts.size();i<P::parts.size()+9;++i)if(pos(e.objects[i]).y>-500)++digits;
 assert(digits==5);
 // Stationary lamps are not moved to follow flipper rotation.
 assert(glm::length(pos(object("flipper-left-contact"))-(Poker3D::PinballPlacement::origin+P::parts[P::partIndex("flipper-left-contact")].pivot))<1e-6f);
 for(int i=0;i<3;++i){s.advanceInput(.1,{});machine.update(s.view(),.1);}
 assert(shown("pop-1")&&!shown("pop-1-hit")&&!shown("flipper-left-contact")&&!shown("flipper-right-contact"));
 assert(shown("bank-1")&&shown("rollover-1")&&shown("spinner"));
 s.close();machine.update(s.view(),0);assert(!shown("ball"));
 assert(s.open());machine.update(s.view(),0);assert(!shown("ball")); // must await new native pose stamp
 std::cout<<"Pinball v003 source presentation PASS: 36 pinned modules, exact absolute inward paddle tips at rest/held, 9 score digits, plunger, 16 independently lit contact kinds over burst, stationary paddle lamps not actuation, native pose only, expiry and reentry\n";
}
