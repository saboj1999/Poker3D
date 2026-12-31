#pragma once
// Frame-steppable adapter of exact Skyline V009 ActivePlay.cpp collision loop.
// This is offline CPU simulation, not the Caldera physics engine.
#include <cmath>
#include <algorithm>
#include <vector>
#include <array>
#include <random>
#include <fstream>
#include <iostream>
#include <string>
#include <iomanip>
#if !defined(SKYLINE_PRIVATE_LAB_PROVISIONED)
#error "Private Skyline lab opt-in and exact board provision required; do not substitute values"
#endif
#include "skyline_gameplay.h"
using namespace std;
using namespace skyline;
struct V{double x,y;V operator+(V q)const{return{x+q.x,y+q.y};} V operator-(V q)const{return{x-q.x,y-q.y};} V operator*(double q)const{return{x*q,y*q};}};
double dot(V a,V b){return a.x*b.x+a.y*b.y;} double len(V a){return hypot(a.x,a.y);} V unit(V a){return a*(1/max(len(a),1e-12));} V closest(V p,V a,V b){V v=b-a;return a+v*clamp(dot(p-a,v)/max(dot(v,v),1e-12),0.,1.);}
struct Rail{V a,b;double r;int sling;};struct Pad{V p;double L,r,rest,active;};struct Circle{V p;double r;int score;};struct Gate{V a,b;double r;};struct Route{double ex,es,fx,fs,half;int dir,points;};
#include "sim_data.h"
namespace SP=skylineProvision;
constexpr double BR=SP::ballRadius,dt=SP::step;

namespace SkylineLab {
struct BallMetrics {int railHit{},sling[2]{},pop[3]{},target[5]{},signal[2]{},crown{},repeatMax{},main[2]{},upper[2]{},route[5]{},strictLoss{},broadLoss{};};
class Physics {
public:
 Board& board;V p{SP::shooterX,SP::shooterS},v{},old=p;BallMetrics a{};unsigned id=0;double ht=0,baseTime=0,restTimer=0,slow=0;uint64_t ticks=0;int lastCircle=-1,repeat=0;
 bool outsideArmed=false,broadArmed=false,eligible=false;std::string fault;
 std::mt19937 rng;std::normal_distribution<double> normalRand{0,1};
 explicit Physics(Board& b,unsigned seed,unsigned ball,double hostTime):board(b),id(ball),ht(hostTime),baseTime(hostTime),rng(seed){}
 bool launch(double pull){board.launch({},id);if(!board.launch({false,false,true,pull},id))return false;p={SP::shooterX,SP::shooterS};old=p;v={normalRand(rng)*SP::launchSpread,SP::launchBase+SP::launchScale*pull};restTimer=slow=0;return true;}
 void step(bool left,bool right){
 if(board.state!=BallState::InPlay||!fault.empty())return;
 ht=baseTime+ticks*dt;++ticks;auto before=board.angle;board.update({left,right,false,0},dt);double omega[4];for(int k=0;k<4;k++)omega[k]=(board.angle[k]-before[k])/dt;
  v.y-=SP::gravity*dt;v=v*(1-SP::drag*dt);p=p+v*dt;
  for(int iteration=0;iteration<2;iteration++){
   if(p.x<gate.a.x&&v.x>0){V c=closest(p,gate.a,gate.b),d=p-c;double dis=len(d),rad=BR+gate.r;if(dis<rad){V n=dis>1e-9?d*(1/dis):V{-1,0};p=p+n*(rad-dis+1e-6);double vn=dot(v,n);if(vn<0)v=v-n*((1+SP::wallRestitution)*vn);}}
   for(auto r:rails){V c=closest(p,r.a,r.b),d=p-c;double dis=len(d),rad=BR+r.r;if(dis>=rad)continue;V n=dis>1e-9?d*(1/dis):unit(V{r.b.y-r.a.y,r.a.x-r.b.x});p=p+n*(rad-dis+1e-6);double vn=dot(v,n);if(vn<0){a.railHit++;v=v-n*((1+SP::wallRestitution)*vn);if(r.sling&&abs(vn)>SP::slingThreshold){int side=(r.a.x+r.b.x)>0;auto hit=board.contact(id,side?Contact::SlingRight:Contact::SlingLeft,ht,true);if(hit.accepted){v=v+n*SP::slingKick;a.sling[side]++;}}}}
   for(size_t k=0;k<sizeof(circles)/sizeof(circles[0]);k++){auto c=circles[k];V d=p-c.p;double dis=len(d),rad=BR+c.r;if(dis>=rad)continue;V n=dis>1e-9?d*(1/dis):V{1,0};p=p+n*(rad-dis+1e-6);double vn=dot(v,n);if(vn<0){v=v-n*((1+SP::wallRestitution)*vn);if(abs(vn)>SP::circleThreshold){auto res=board.contact(id,Contact(k),ht,true);if(res.accepted){if(k<3){v=v+n*SP::popKick;a.pop[k]++;}else {a.target[k-3]++;if(res.signalBonus)a.signal[k==5]++;if(res.crownBonus)a.crown++;}if(int(k)==lastCircle)repeat++;else repeat=1;lastCircle=k;a.repeatMax=max(a.repeatMax,repeat);}}}}
   for(int k=0;k<4;k++){auto q=pads[k];V tip=q.p+V{cos(board.angle[k]),sin(board.angle[k])}*q.L;V c=closest(p,q.p,tip),d=p-c;double dis=len(d),rad=BR+q.r;if(dis>=rad)continue;V n=dis>1e-9?d*(1/dis):V{0,1};p=p+n*(rad-dis+1e-6);V arm=c-q.p,sv={-arm.y*omega[k],arm.x*omega[k]};double vn=dot(v-sv,n);if(vn<0){v=v-n*((1+SP::padRestitution)*vn);if(abs(omega[k])>SP::movingAngularMin&&abs(vn)>SP::movingApproachMin){if(k<2){a.main[k]++;outsideArmed=broadArmed=false;}else {a.upper[k-2]++;board.upperImpact(id,k-2,ht,omega[k],-vn,true);}}}}
  }
  auto rr=board.observeRoute(id,p.x,p.y,ht,true);for(int k=0;k<5;k++)if(rr.completed&(1u<<k))a.route[k]++;

 if(p.y>SP::eligibleS){eligible=true;if(v.y>0)outsideArmed=broadArmed=false;}
 if(old.y>=SP::shoulderS&&p.y<SP::shoulderS){double x=old.x+(p.x-old.x)*(SP::shoulderS-old.y)/(p.y-old.y);bool outside=x<pads[0].p.x-pads[0].r-BR||x>pads[1].p.x+pads[1].r+BR;if(outside)broadArmed=true;if(eligible){if(outside)outsideArmed=true;eligible=false;}}
 if(abs(p.x)>SP::sideBound||p.y>SP::topBound){fault="side escape";return;}
 if(p.y<SP::drainS){if(abs(p.x)>=SP::drainHalf){fault="outside drain";return;}a.strictLoss=outsideArmed;a.broadLoss=broadArmed;if(!board.drain(id,true))fault="drain denied";return;}
 if(p.x>SP::returnX&&p.y<SP::returnS&&len(v)<SP::returnSpeed){restTimer+=dt;if(restTimer>SP::returnWait){if(!board.returnToShooter(id,true)){fault="return denied";return;}v={0,0};restTimer=0;}}else restTimer=0;
 if(len(v)<SP::slowSpeed&&len(p-old)<SP::slowMovement&&!(p.x>SP::returnX&&p.y<SP::returnS)){slow+=dt;if(slow>SP::slowSeconds){fault="stalled";return;}}else slow=0;
 old=p;
 }
};
}
