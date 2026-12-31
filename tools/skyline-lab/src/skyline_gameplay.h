#pragma once
// Portable functional board-specific state contract. Independent of Caldera/native transport.
// Must be instantiated and advanced on host only; caller maps verified physical contact IDs.
#include <array>
#include <cstdint>
#include <algorithm>
#include <cmath>
#if !defined(SKYLINE_PRIVATE_LAB_PROVISIONED)
#error "Private Skyline board provision required"
#endif
#include "SkylinePrivateProvision.h"
#include "route_specs.h"
namespace skyline {
enum class Contact:uint8_t {PopNW,PopNE,Transformer,CrownLeft,CrownCenter,CrownRight,RelayLeft,RelayRight,SlingLeft,SlingRight,UpperFeedLeft,UpperFeedRight,ReturnLeft,ReturnRight,CentralRiser,CrownLoop,Count};
enum class BallState {Ready,InPlay,Returned,Ended};
struct Input {bool left=false,right=false,launch=false;double pull=0;};
struct Result {bool accepted=false;int points=0;bool crownBonus=false;bool signalBonus=false;};
struct RouteResult {int points=0;uint8_t completed=0;};
struct Board {
 int score=0, balls=3; uint8_t crownMask=0; uint64_t id=0;
 BallState state=BallState::Ready;
 std::array<double,static_cast<size_t>(Contact::Count)> last{};
 std::array<double,4> angle=skylineProvision::restAngle;
 bool launchPrev=false;
 std::array<double,5> routeArmed{{-100,-100,-100,-100,-100}};
 double lastRouteTime=-100,lastX=0,lastS=0;
 std::array<double,2> signalArmed{{-100,-100}},signalLastImpact{{-100,-100}};double signalClock=-100;
 void clearSignal(){signalArmed.fill(-100);signalLastImpact.fill(-100);signalClock=-100;}
 // Host physical moving-flipper contact; no score from key input or a held/static paddle.
 bool upperImpact(uint64_t ball,int side,double hostTime,double angularSpeed,double approachSpeed,bool actualContact){
  if(state!=BallState::InPlay||ball!=id||side<0||side>1||!actualContact||!std::isfinite(hostTime)||hostTime<0||hostTime<signalClock||!std::isfinite(angularSpeed)||!std::isfinite(approachSpeed)||std::abs(angularSpeed)<=3||approachSpeed<=.08)return false;
  if(hostTime-signalLastImpact[side]<.12)return false;signalClock=hostTime;signalLastImpact[side]=hostTime;signalArmed[side]=hostTime;return true;
 }
 void clearRoutes(){routeArmed.fill(-100);lastRouteTime=-100;}
 // Only the host's verified physical ball coordinates drive two-switch route scoring.
 // No key input, client position, reverse travel, isolated finish or duplicated/stale frame can pay.
 RouteResult observeRoute(uint64_t ball,double x,double s,double hostTime,bool physicalSample) {
  if(state!=BallState::InPlay||ball!=id||!physicalSample||!std::isfinite(x)||!std::isfinite(s)||!std::isfinite(hostTime)||hostTime<0||std::abs(x)>skylineProvision::routeXBound||s<skylineProvision::routeSMin||s>skylineProvision::routeSMax)return{};
  if(lastRouteTime<0){lastRouteTime=hostTime;lastX=x;lastS=s;return{};}
  if(hostTime<=lastRouteTime)return{};
  double dt=hostTime-lastRouteTime;
  if(dt>.05||std::hypot(x-lastX,s-lastS)>dt*6+.003){clearRoutes();lastRouteTime=hostTime;lastX=x;lastS=s;return{};}
  RouteResult out;
  for(size_t k=0;k<routeSpecs.size();k++){
   const auto r=routeSpecs[k];
   const auto crossing=[&](double xx,double ss,int dir){if(dir*(lastS-ss)<0&&dir*(s-ss)>=0&&std::abs(s-lastS)>1e-9){double ix=lastX+(x-lastX)*(ss-lastS)/(s-lastS);return std::abs(ix-xx)<=r.half;}return false;};
   if(routeArmed[k]>-99){
    double f=(s-r.es)/(r.fs-r.es);
    if(f>=0&&f<=1&&std::abs(x-(r.ex+(r.fx-r.ex)*f))>r.half+skylineProvision::routeMargin)routeArmed[k]=-100;
    if(r.dir*(s-lastS)<-.00005)routeArmed[k]=-100;
   }
   if(crossing(r.ex,r.es,-r.dir))routeArmed[k]=-100;
   if(crossing(r.ex,r.es,r.dir))routeArmed[k]=hostTime;
   if(crossing(r.fx,r.fs,r.dir)&&hostTime-routeArmed[k]>=0&&hostTime-routeArmed[k]<2.5){out.points+=r.points;out.completed|=uint8_t(1u<<k);routeArmed[k]=-100;}
  }
  score=std::min(999999,score+out.points);lastRouteTime=hostTime;lastX=x;lastS=s;return out;
 }
 Board(){last.fill(-100);}
 // This input drives both flippers on the selected side, all four angular axes explicit. No input earns score.
 void update(Input in,double seconds) {
  if(!(seconds>=0&&seconds<=.05&&std::isfinite(seconds)))return;
  const auto& rest=skylineProvision::restAngle;
  const auto& active=skylineProvision::activeAngle;
  const std::array<bool,4> pressed{{in.left,in.right,in.left,in.right}};
  for(size_t i=0;i<4;i++){double target=(state!=BallState::Ended&&pressed[i])?active[i]:rest[i];angle[i]+=std::clamp(target-angle[i],-24*seconds,24*seconds);}
 }
 // Edge-triggered launch; return/retry uses same ball identity, no debit and no score.
 bool launch(Input in,uint64_t newBallId) {
  bool rising=in.launch&&!launchPrev;launchPrev=in.launch;
  if(!rising||!std::isfinite(in.pull)||in.pull<=0||in.pull>1||state==BallState::Ended||state==BallState::InPlay)return false;
  if(state==BallState::Ready){if(!newBallId||newBallId==id)return false;id=newBallId;}
  else if(newBallId!=id)return false;
  clearRoutes();clearSignal();state=BallState::InPlay;return true;
 }
 bool returnToShooter(uint64_t ball,bool physicalRest){
  if(state!=BallState::InPlay||ball!=id||!physicalRest)return false;
  clearRoutes();clearSignal();state=BallState::Returned;return true;
 }
 Result contact(uint64_t ball,Contact c,double hostTime,bool physicalContact){
  size_t i=static_cast<size_t>(c);if(state!=BallState::InPlay||ball!=id||!physicalContact||i>=last.size()||!std::isfinite(hostTime)||hostTime<0||hostTime-last[i]<.12)return{};
  last[i]=hostTime;int p=0;bool bonus=false,signal=false;
  if(i==3||i==5){int side=i==3?0:1;double gap=hostTime-signalArmed[side];if(hostTime>=signalClock&&gap>=0&&gap<=.8){signal=true;p+=750;signalArmed[side]=-100;signalClock=hostTime;}}
  if(i<=2)p+=1000;else if(i<=7)p+=500;else if(i<=9)p+=100;
  if(i>=3&&i<=5){crownMask|=1u<<(i-3);if(crownMask==7){crownMask=0;p+=2500;bonus=true;}}
  score=std::min(999999,score+p);return{true,p,bonus,signal};
 }
 bool drain(uint64_t ball,bool actualCenterExit){
  if(state!=BallState::InPlay||ball!=id||!actualCenterExit)return false;
  clearRoutes();clearSignal();balls--;state=balls==0?BallState::Ended:BallState::Ready;return true;
 }
};
}

// Mechanical one-way gate contract: input from verified physical shooter/field contacts only.
// A native hinge and spring enforce direction; no synthetic ball motion or score.
namespace skyline {
struct ShooterGate {
 uint64_t ball=0;double angle=0;bool opening=false;
 static constexpr double maxAngle=skylineProvision::gateMaxAngle;
 bool contact(uint64_t activeBall,uint64_t observedBall,bool physicalForwardContact){
  if(!activeBall||observedBall!=activeBall||!physicalForwardContact)return false;
  ball=activeBall;opening=true;return true;
 }
 bool departure(uint64_t activeBall,uint64_t observedBall,bool physicalClear) {
  if(!activeBall||observedBall!=activeBall||ball!=activeBall||!physicalClear)return false;
  opening=false;return true;
 }
 void update(double dt) {
  if(!std::isfinite(dt)||dt<0||dt>.05)return;
  double target=opening?maxAngle:0;angle+=std::clamp(target-angle,-18*dt,18*dt);
  if(!opening&&angle==0)ball=0;
 }
};
}
