#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
namespace SinkBallV003 {
struct Vec3 {
 double x{},s{},h{};
 constexpr Vec3 operator+(Vec3 v)const{return{x+v.x,s+v.s,h+v.h};}
 constexpr Vec3 operator-(Vec3 v)const{return{x-v.x,s-v.s,h-v.h};}
 constexpr Vec3 operator*(double a)const{return{x*a,s*a,h*a};}
 constexpr Vec3 operator/(double a)const{return{x/a,s/a,h/a};}
 Vec3& operator+=(Vec3 v){x+=v.x;s+=v.s;h+=v.h;return *this;}
};
inline constexpr double dot(Vec3 a,Vec3 b){return a.x*b.x+a.s*b.s+a.h*b.h;}
inline double norm(Vec3 a){return std::sqrt(dot(a,a));}
inline Vec3 unit(Vec3 a){double n=norm(a);return n>1e-12?a/n:Vec3{0,0,1};}
inline bool finite(Vec3 a){return std::isfinite(a.x)&&std::isfinite(a.s)&&std::isfinite(a.h);}
inline constexpr double k=.13/1.2, radius=.0135;
inline double scale(){return std::hypot(1.,k);}
inline Vec3 gravity(){return {0,-9.81*k/scale(),-9.81/scale()};}
inline Vec3 center(unsigned cup){return cup==0?Vec3{-.222,.755*scale(),0}:Vec3{.172,.575*scale(),0};}
inline Vec3 exitDirection(unsigned cup){return unit(cup==0?Vec3{.73,-.68,0}:Vec3{-.78,-.63,0});}
inline constexpr unsigned NoPlayer=0, NoBall=0;
enum class State:uint8_t { Idle, Ready, Rolling, CaptureHold, EjectFlight, RetryReady, Fault, GameOver };
enum class Kind:uint8_t { Pop, Rack, Lane, Sling, Spinner, Route, Flipper };
enum class Result:uint8_t { Rejected, Accepted };
struct Pose { unsigned body{};Vec3 p{},v{};int supportKind{};bool actualContact{}; };
struct EjectPlan { bool clear{};Vec3 deltaV{};double endSeconds{}; };
struct TickResult { bool applyImpulse{};Vec3 deltaV{};bool needsNewBall{};bool scoredCup{}; };
struct Hit { Kind kind{};uint8_t id{};unsigned body{};bool activeContact{}; };
struct Session {
 unsigned player{},body{},remaining{};uint32_t score{},rackMask{},laneMask{};State state=State::Idle;
 unsigned captureCup{},stableTicks{},releaseTicks{},flightTicks{};int stableCandidate=-1;
 bool ownerPresent{};bool leftDown{},rightDown{};
 unsigned captureCount{},ejectCount{},retryCount{},drainedCount{};
 // Every element tracks contact occupancy. Controller requires edge and cooldown, not caller score information.
 std::array<bool,20> down{};std::array<unsigned,20> cooldown{};
 static constexpr unsigned SettleTicks=72; // .15s at 480Hz host fixed-step
 static constexpr unsigned CooldownTicks=58;
 static constexpr double SettleSpeed=.035;
 bool Owns(unsigned who)const{return who!=NoPlayer&&who==player&&ownerPresent;}
 bool Begin(unsigned who,unsigned firstBody){
  if(who==NoPlayer||firstBody==NoBall||!(state==State::Idle||state==State::GameOver))return false;
  *this=Session{};player=who;ownerPresent=true;body=firstBody;remaining=3;state=State::Ready;return true;
 }
 bool Reopen(unsigned who){if(who==NoPlayer||who!=player||ownerPresent||state==State::GameOver)return false;ownerPresent=true;return true;}
 bool Leave(unsigned who){if(!Owns(who))return false;ownerPresent=false;leftDown=rightDown=false;return true;}
 bool SetButtons(unsigned who,bool l,bool r){if(!Owns(who)||state!=State::Rolling)return false;leftDown=l;rightDown=r;return true;}
 // Returns a physical velocity impulse along board, not a position. Caller applies to the same actual body.
 TickResult Launch(unsigned who,double charge,Pose pose){
  if(!Owns(who)||!std::isfinite(charge)||pose.body!=body||!finite(pose.p)||!finite(pose.v)||
    !(state==State::Ready||state==State::RetryReady)||pose.p.x<.248||pose.p.x>.294||pose.p.s<.036*scale()||pose.p.s>.115*scale()||std::abs(pose.p.h-radius)>.005||norm(pose.v)>.05)return {};
  if(state==State::RetryReady)++retryCount;
  charge=std::clamp(charge,0.,1.);double desired=1.40+.88*(.65*charge+.35*charge*charge);
  state=State::Rolling;stableTicks=releaseTicks=0;stableCandidate=-1;
  return {true,Vec3{0,desired,0}-pose.v,false,false};
 }
 // Called only on actual host contact data. Client can never send score or capture events.
 bool Contact(Hit e){
  if(e.body!=body||state!=State::Rolling)return false;unsigned idx=0,n=0,pts=0;
  switch(e.kind){
   case Kind::Pop:idx=0;n=3;pts=1000;break;
   case Kind::Rack:idx=3;n=5;pts=500;break;
   case Kind::Lane:idx=8;n=3;pts=250;break;
   case Kind::Sling:idx=11;n=2;pts=100;break;
   case Kind::Spinner:idx=13;n=1;pts=100;break;
   case Kind::Route:idx=14;n=4;break;
   case Kind::Flipper:idx=18;n=2;break;
  }
  if(e.id>=n)return false;idx+=e.id;
  if(!e.activeContact){down[idx]=false;return false;}
  if(down[idx])return false;down[idx]=true;
  if(cooldown[idx])return false;cooldown[idx]=CooldownTicks;
  score+=pts;
  if(e.kind==Kind::Rack){rackMask|=1u<<e.id;if(rackMask==31){score+=2500;rackMask=0;}}
  if(e.kind==Kind::Lane){laneMask|=1u<<e.id;if(laneMask==7){score+=1500;laneMask=0;}}
  return true;
 }
 // Valid post-drain new ball allocation is explicitly separate. Never changes a live body's pose.
 bool SupplyNewBody(unsigned newBody){
  if(state!=State::Ready||body!=NoBall||!newBody||!remaining)return false;
  body=newBody;down.fill(false);cooldown.fill(0);return true;
 }
 int SettledCup(Pose pose)const{
  if(!pose.actualContact||pose.p.h>-.014||pose.p.h<-.027||norm(pose.v)>SettleSpeed)return -1;
  for(int i=0;i<2;i++){
   Vec3 d=pose.p-center(i);d.h=0;
   if(norm(d)<=.0125 && (pose.supportKind==i+1||pose.supportKind==i+3))return i;
  }return -1;
 }
 template<class PlanEject>
 TickResult Step(Pose pose,PlanEject plan){
  TickResult out{};
  if(pose.body!=body||body==NoBall||!finite(pose.p)||!finite(pose.v))return out;
  for(auto& x:cooldown)if(x)--x;
  if(state==State::Rolling){
   // Actual center exit only. Out-of-envelope/side fall is retained as fault rather than scoring a loss.
   if(pose.p.s<-.015*scale()){
    if(std::abs(pose.p.x)>.074){state=State::Fault;leftDown=rightDown=false;return out;}
    ++drainedCount;remaining--;body=NoBall;leftDown=rightDown=false;state=remaining?State::Ready:State::GameOver;
    out.needsNewBall=remaining>0;return out;
   }
   if(std::abs(pose.p.x)>.33||pose.p.s>1.23*scale()||pose.p.h<-.10){state=State::Fault;leftDown=rightDown=false;return out;}
   int c=SettledCup(pose);
   if(c<0){stableCandidate=-1;stableTicks=0;}else{
    if(stableCandidate!=c){stableCandidate=c;stableTicks=0;}
    if(++stableTicks>=SettleTicks){captureCup=unsigned(c);state=State::CaptureHold;++captureCount;score+=1500;leftDown=rightDown=false;out.scoredCup=true;}
   }
   if(state==State::Rolling){
    if(pose.actualContact&&pose.p.x>.25&&pose.p.s<.061*scale()&&std::abs(pose.p.h-radius)<.004&&norm(pose.v)<.04){
     if(++releaseTicks>=SettleTicks){state=State::RetryReady;releaseTicks=0;leftDown=rightDown=false;}
    }else releaseTicks=0;
   }
  }
  if(state==State::CaptureHold){
   // A safe planner must use actual present position and all relevant collision geometry. No snapping.
   if(SettledCup(pose)==int(captureCup)){
    auto e=plan(captureCup,pose);
    if(e.clear&&finite(e.deltaV)&&std::isfinite(e.endSeconds)&&e.endSeconds>0&&e.endSeconds<.5&&norm(e.deltaV)<=1.6&&e.deltaV.h>0){
     ++ejectCount;state=State::EjectFlight;stableTicks=releaseTicks=flightTicks=0;
     out.applyImpulse=true;out.deltaV=e.deltaV;
    }
   }
  }else if(state==State::EjectFlight){
   Vec3 d=pose.p-center(captureCup);d.h=0;
   // Arm capture again only after a true outside-rim ground arrival, not repeated in-flight contact.
   ++flightTicks;
   if(norm(d)>.031+radius && pose.actualContact && std::abs(pose.p.h-radius)<.006 && pose.v.h<=.04){
    state=State::Rolling;stableCandidate=-1;stableTicks=releaseTicks=0;
   }else if(flightTicks>96&&SettledCup(pose)==int(captureCup)){
    state=State::CaptureHold; // actual failed flight settled again; do not award another capture
   }else if(flightTicks>480){state=State::Fault;}
  }
  return out;
 }
};
} // namespace SinkBallV003
