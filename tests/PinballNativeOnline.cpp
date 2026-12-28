#include "PinballNativeOnline.h"
#include <cassert>
#include <iostream>
namespace O=Poker3D::PinballNativeOnline;
namespace R=Poker3D::PinballRoom;
namespace N=Poker3D::PinballNativeEvents;
namespace W=Poker3D::PinballRoomWire;
struct CountingPort final:N::PhysicsPort {
 unsigned launches{},nativeDrains{};
 bool drain{};
 N::Stamp last{};
 void update(N::Commands cmd,double elapsed,N::Session& sink)override {
   if(!cmd.active || elapsed<=0)return;
   if(cmd.stamp!=last){last=cmd.stamp;}
   if(cmd.launch){
     assert(sink.acknowledgeLaunch(cmd.stamp,cmd.launch->sequence)==N::Receipt::Applied);
     ++launches;
   }
   if(drain && sink.view().phase==N::Phase::Playing){
     drain=false;
     assert(sink.contact({cmd.stamp,1,N::Part::PopBumper,0,N::Edge::Begin})==N::Receipt::Applied);
     assert(sink.contact({cmd.stamp,2,N::Part::Drain,0,N::Edge::Begin})==N::Receipt::Applied);
     ++nativeDrains;
   }
 }
};
int main(){
 O::Authority a; CountingPort port; const auto all=[](unsigned){return true;};
 const auto send=[&](unsigned seat,R::Action action,unsigned bits,std::uint32_t seq,std::uint64_t ms){
   return a.intent(seat,{R::Token{a.state().session,a.state().turn,static_cast<std::uint8_t>(seat)},seq,action,static_cast<std::uint8_t>(bits)},true,ms);
 };
 assert(!a.intent(0,{{},1,R::Action::Join,0},false,100));
 assert(a.intent(0,{{},2,R::Action::Join,0},true,100));
 assert(!a.intent(0,{{},2,R::Action::Join,0},true,100));
 assert(a.intent(2,{{},1,R::Action::Join,0},true,120));
 assert(a.intent(1,{{},1,R::Action::Join,0},true,150));
 assert(a.intent(1,{{},2,R::Action::Leave,0},true,160));
 a.tick(&port,.02,5000,all);assert(a.state().phase==R::Phase::Idle);
 a.tick(&port,.02,5200,all);assert(a.state().active==0 && a.state().participants==5);
 assert(!send(2,R::Action::Control,1,9,5210));
 assert(send(0,R::Action::Control,0,1,5220));a.tick(&port,.02,5220,all);
 assert(send(0,R::Action::Control,1,2,5230));a.tick(&port,.10,5230,all);
 a.tick(&port,.10,5650,all); // timeout cancels charge, no fake key-up launch
 assert(port.launches==0 && a.nativeView().charge==0);
 assert(send(0,R::Action::Control,0,3,5660));a.tick(&port,.02,5660,all);
 assert(send(0,R::Action::Control,1,4,5670));a.tick(&port,.10,5670,all);
 assert(send(0,R::Action::Control,0,5,5680));port.drain=true;a.tick(&port,.02,5680,all);
 assert(port.launches==1 && port.nativeDrains==1 && a.state().finished[0]==1 && a.state().scores[0]>0);
 assert(a.state().active==2);
 const auto f=a.nextFrame();assert(f && f->state.active==2 && f->visual.ballScore==0);
 W::Guest guest;assert(guest.receive(*W::decodeFrame(W::encodeFrame(*f))) && !guest.receive(*f));
 a.departure(2);a.tick(&port,.02,5700,all);assert(a.state().active==0 && a.state().ballNumber()==2);
 assert(a.state().scores[0]>0 && a.nativeView().score==0);
 std::cout<<"Native callback authority: queue, wait, authenticated input, timeout/no phantom launch, exact drain score, next turn and stale view PASS\n";
}
