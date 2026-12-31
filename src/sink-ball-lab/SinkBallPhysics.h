#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <fstream>
#include <random>
#include <string>
#include <map>
#include <vector>
#include <string_view>
#include <optional>
#include <cassert>
#include "CupMeshPhysics.h"
namespace SinkBallLab {
struct Vec{double x{},s{};constexpr Vec operator+(Vec v)const{return{x+v.x,s+v.s};}constexpr Vec operator-(Vec v)const{return{x-v.x,s-v.s};}constexpr Vec operator*(double k)const{return{x*k,s*k};}constexpr Vec operator/(double k)const{return{x/k,s/k};}constexpr Vec& operator+=(Vec v){x+=v.x;s+=v.s;return *this;}};
inline constexpr double dot(Vec a,Vec b){return a.x*b.x+a.s*b.s;}inline double norm(Vec a){return std::sqrt(dot(a,a));}inline Vec unit(Vec a,Vec fallback={0,1}){double n=norm(a);return n>1.e-8?a/n:fallback;}
struct Segment{Vec a,b;};inline Vec closest(Vec p,Segment s){const auto d=s.b-s.a;const double denom=dot(d,d);return denom>1.e-12?s.a+d*std::clamp(dot(p-s.a,d)/denom,0.,1.):s.a;}
inline constexpr double radius=.0135,pi=3.14159265358979323846, fixedStep=1./480.,speedLimit=4.8,gravity=1.057,laneRadius=.028,spinnerRadius=.035;
inline constexpr std::array<Vec,2> pivots{{{-.115,.19},{.115,.19}}};
inline constexpr std::array<double,2> restAngles{-.45,pi+.45},upAngles{.55,pi-.55};
namespace CL{inline constexpr float slope=.13f/1.20f;inline const double planeScale=std::hypot(1.,double(slope));inline constexpr double paddleShaft=.086,paddleShaftRadius=.014,paddleReach=.098,paddleTipRadius=.0045;
inline constexpr float railRestitution=.44f,ballRestitution=.39f,popRestitution=.56f,slingRestitution=.55f,popImpulse=.54f,slingImpulse=.20f,flipperImpulse=1.30f;
inline constexpr float launchSpeed(double charge){double k=std::clamp(charge,0.,1.);return float(1.40+.88*(.65*k+.35*k*k));}
struct Paddle{Segment shaft,nose;};inline Paddle paddle(unsigned side,double angle){const auto pivot=pivots[side];const Vec tangent{std::cos(angle),std::sin(angle)/planeScale};const auto shoulder=pivot+tangent*paddleShaft;const double k=std::clamp((angle-restAngles[side])/(upAngles[side]-restAngles[side]),0.,1.);const double reach=paddleReach+(.105-paddleReach)*(k*k*(3.-2.*k));return {{pivot,shoulder},{shoulder,pivot+tangent*reach}};}}
#include "Geometry.h"
#ifndef PADDLE_LENGTH
#define PADDLE_LENGTH .096
#endif
#ifndef PADDLE_RATE
#define PADDLE_RATE 18.
#endif
#ifndef PADDLE_X
#define PADDLE_X .115
#endif
// Exact V011-F passive rubber pair; no scoring or velocity boost.
inline constexpr double shoulderRadius=.014;
inline constexpr std::array<Vec,2> passiveShoulders{{{-.196,.242},{.196,.242}}};
struct Physics {
 SinkBallV003::Session& session; unsigned body; unsigned rackCombos=0,laneCombos=0,acceptedRackMask=0; std::vector<std::array<double,7>> rackEvents; Physics(SinkBallV003::Session& g,unsigned b):session(g),body(b){}std::optional<SinkBallV003::Proof::Ball> localCup;unsigned localIndex=0;int retryDelay=0;
 SinkBallV003::Pose pose2()const{return {body,{p.x,p.s*SinkBallV003::scale(),radius},{v.x,v.s*SinkBallV003::scale(),0},0,true};}
 void event(SinkBallV003::Kind kind,int id){unsigned priorRack=session.rackMask,priorLane=session.laneMask;bool accepted=session.Contact({kind,uint8_t(id),body,true});if(accepted&&kind==SinkBallV003::Kind::Rack){acceptedRackMask|=1u<<id;bool complete=(priorRack|(1u<<id))==31&&session.rackMask==0;if(complete)++rackCombos;if(rackEvents.size()<4096)rackEvents.push_back({t,double(id+1),double(priorRack),double(session.rackMask),double(session.score),double(complete),double(body)});}if(accepted&&kind==SinkBallV003::Kind::Lane&&(priorLane|(1u<<id))==7&&session.laneMask==0)++laneCombos;session.Contact({kind,uint8_t(id),body,false});score=session.score;}
 static SinkBallV003::EjectPlan noPlan(unsigned,SinkBallV003::Pose){return {};}
 Vec p,v;std::array<double,2> angle=restAngles,pre=restAngles; std::array<int,3> pop{},lanes{};std::array<int,5> bank{};std::array<int,2>sling{},flip{},cupHits{},ejects{};std::array<int,4> routeHits{}; bool routeIn[4]={}; int pressCount=0, cupApproaches[2]{}, cup=-1, cupPhase=0, cupFrame=0; double height=0, normalV=0;std::array<int,3> popCd{};std::array<int,5> bankCd{};std::array<int,2>slingCd{};bool spinnerIn{};int spins{},score{},targetMask{},laneMask{},upper{},central{},low{},returns{},slow{};double maxS{},t{};std::string reason;std::map<std::string,int> railHits;int cueLoopArmed=0,cueLoops=0;std::vector<std::array<double,10>> samples;bool outsidePending=false;unsigned outsideCrossings=0;double lastShoulderX=0;int outsideSide=0;
 void classifyShoulder(Vec old){
  // Lower shoulder-loss plane is below the 0.190 pivot, with threshold including paddle cap + ball radius.
  // Classify upstream cause, not final center drain coordinates. No scorer/controller change.
  if(p.s>=.24)outsidePending=false;
  if(old.s>.165&&p.s<=.165){double w=(old.s-.165)/std::max(old.s-p.s,1.e-10);double cross=old.x+(p.x-old.x)*w;lastShoulderX=cross;
   if(std::abs(cross)>.1405&&std::abs(cross)<.235){outsidePending=true;++outsideCrossings;outsideSide=cross<0?-1:1;}
   else if(std::abs(cross)>=.235&&central){outsidePending=true;++outsideCrossings;outsideSide=cross<0?-1:1;}
  }
 }
 bool impact(Vec a,double solid,double rest,double kick,Vec moving={}){Vec d=p-a;double n=norm(d),dist=solid+radius;if(n>=dist)return false;Vec normal=unit(d,unit(v*-1));p=a+normal*(dist+1.e-6);double incoming=dot(v-moving,normal);if(incoming>=0)return false;double out=std::max(-incoming*rest,kick);v+=normal*(out-incoming);return true;}
 bool seg(Segment s,double half,double rest,double kick=0,Vec moving={}){return impact(closest(p,s),half,rest,kick,moving);}

 unsigned tick=0, priorDrains=0; std::array<bool,2> lastPress{}; double railR=.44; bool posts=true,gate=false,stop=true; int bevel=0;
 explicit Physics(SinkBallV003::Session& g,unsigned b,bool):Physics(g,b){}
 void ready(int seed){std::mt19937 rng(seed);std::uniform_real_distribution<double> u(-1,1);p={.272+u(rng)*.001,.09};v={};localCup.reset();priorDrains=session.drainedCount;}
 bool launch(int seed,double charge){if(session.state!=SinkBallV003::State::Ready&&session.state!=SinkBallV003::State::RetryReady)return false;
   std::mt19937 rng(seed);std::uniform_real_distribution<double> u(-1,1);(void)u(rng);auto old=session.state;auto a=session.Launch(5,charge,pose2());if(!a.applyImpulse)return false;
   if(old==SinkBallV003::State::RetryReady){++returns;v+=Vec{a.deltaV.x,a.deltaV.s/SinkBallV003::scale()};slow=0;}else v={u(rng)*.020,a.deltaV.s/SinkBallV003::scale()};return true;}
 void step(std::array<bool,2> press){
   if(!reason.empty()||session.state==SinkBallV003::State::Ready||session.state==SinkBallV003::State::RetryReady||session.state==SinkBallV003::State::GameOver||session.state==SinkBallV003::State::Fault)return;
   int k=int(tick++);t=k*fixedStep;Vec old=p;pre=angle;
   for(int i=0;i<2;i++){
     if(press[i]&&!lastPress[i])++pressCount;
     lastPress[i]=press[i];
     double target=press[i]?upAngles[i]:restAngles[i];angle[i]+=std::clamp(target-angle[i],-PADDLE_RATE*fixedStep,PADDLE_RATE*fixedStep);
   }
   session.SetButtons(5,press[0],press[1]);
   if(p.x<-.17&&p.s>.54&&p.s<.72&&v.s>.06)cueLoopArmed=1;
   if(cueLoopArmed&&p.x<-.16&&p.s<.435&&p.s>.35&&v.s<-.06){++cueLoops;cueLoopArmed=0;}
   // Exact 3D fixture entry/exit at the current position; no radius-scoring, no centering spring.
   if(!localCup){for(unsigned i=0;i<2;i++){Vec d=p-cups[i];if(norm(d)<.052){localIndex=i;++cupApproaches[i];auto q=pose2();localCup.emplace(body,i,q.p,q.v);break;}}}
   if(localCup){
    auto& b=*localCup;b.step(fixedStep);auto oldState=session.state;
    if(oldState==SinkBallV003::State::Rolling){
     for(int i=0;i<3;i++)if(b.hits[10+i]){++pop[i];event(SinkBallV003::Kind::Pop,i);}
     for(int i=0;i<5;i++)if(b.hits[13+i]){++bank[i];event(SinkBallV003::Kind::Rack,i);}
     for(int i=0;i<2;i++)if(b.hits[18+i]){++sling[i];event(SinkBallV003::Kind::Sling,i);}
    }
    auto r=session.Step(b.pose,[&](unsigned ci,SinkBallV003::Pose pp){auto e=SinkBallV003::Proof::planArc(ci,pp,b.mesh);return SinkBallV003::EjectPlan{e.clear,e.dv,e.t};});
    if(r.scoredCup)++cupHits[localIndex];
    if(r.applyImpulse){b.pose.v+=r.deltaV;}
    if(oldState==SinkBallV003::State::EjectFlight&&session.state==SinkBallV003::State::Rolling)++ejects[localIndex];
    p={b.pose.p.x,b.pose.p.s/SinkBallV003::scale()};v={b.pose.v.x,b.pose.v.s/SinkBallV003::scale()};score=session.score;
    if(k%12==0&&samples.size()<86400){samples.push_back({t,p.x,p.s,v.x,v.s,angle[0],angle[1],double(session.score),double(session.state),localCup?localCup->pose.p.h:radius});}
    classifyShoulder(old);if(session.state==SinkBallV003::State::Fault){reason=(std::abs(p.x)>.33||p.s>1.23)?"side-escape":"physical-cup-fault";return;}
    if(session.state==SinkBallV003::State::Rolling&&norm(p-cups[localIndex])>.065&&b.pose.actualContact&&std::abs(b.pose.p.h-radius)<.002){localCup.reset();}
    else{
     if(session.drainedCount>priorDrains){assert(session.drainedCount==priorDrains+1);reason=outsidePending?"outside-bypass-drain":"center-drain";return;}
     if(p.s<.22&&b.pose.p.h>radius+.004){reason="airborne-dynamic-flipper-region";return;}
     return;
    }
   }
   v.s-=gravity*fixedStep;v=v*(1-.19*fixedStep);double speed=norm(v);if(speed>speedLimit)v=v*(speedLimit/speed);p+=v*fixedStep;
   for(auto& i:popCd)i=std::max(0,i-1);for(auto& i:bankCd)i=std::max(0,i-1);for(auto& i:slingCd)i=std::max(0,i-1);
   if(k%12==0&&samples.size()<86400){samples.push_back({t,p.x,p.s,v.x,v.s,angle[0],angle[1],double(session.score),double(session.state),localCup?localCup->pose.p.h:radius});}
   for(int pass=0;pass<2;pass++){
    for(auto rail:railsV5){if(seg(rail.seg,rail.half,railR))++railHits[rail.name];}
    for(auto const q:passiveShoulders)if(impact(q,shoulderRadius,railR,0))++railHits["passive_shoulder"];
    if(posts){impact(spinnerV5+Vec{-.043,0},.006,railR,0);impact(spinnerV5+Vec{.043,0},.006,railR,0);}
    if(bevel==1)seg({{-.30,.823},{-.255,.770}},.004,railR);if(bevel==2)seg({{-.30,.806},{-.256,.762}},.004,railR);
    if(gate&&old.s>1.105&&v.s<0&&p.x>.184)if(seg({{.205,1.105},{.285,1.105}},.003,railR))++railHits["test_gate"];
    for(int i=0;i<2;i++)for(int e=0;e<3;e++){auto a=slingsV5[i][e],b=slingsV5[i][(e+1)%3];bool active=e==2;if(seg({a,b},.006,CL::slingRestitution,active&&!slingCd[i]?CL::slingImpulse:0)&&active&&!slingCd[i]){++sling[i];slingCd[i]=48;event(SinkBallV003::Kind::Sling,i);}}
    for(int i=0;i<3;i++)if(impact(popsV5[i],.045,CL::popRestitution,popCd[i]?0:CL::popImpulse)&&!popCd[i]){++pop[i];event(SinkBallV003::Kind::Pop,i);popCd[i]=58;}
    for(int i=0;i<5;i++){
     Vec d=p-banksV5[i], U={std::cos(bankAngles[i]),std::sin(bankAngles[i])},V={-U.s,U.x};
     Vec q=banksV5[i]+U*std::clamp(dot(d,U),-.014,.014)+V*std::clamp(dot(d,V),-.007,.007);
     bool hit=impact(q,0,.65,0);hit|=impact(banksV5[i],.014,.65,0);
     if(hit&&!bankCd[i]){++bank[i];event(SinkBallV003::Kind::Rack,i);bankCd[i]=58;}
    }
    for(int i=0;i<2;i++){auto pivot=pivots[i]; Vec tang={std::cos(angle[i]),std::sin(angle[i])/CL::planeScale};Segment shaft={pivot,pivot+tang*PADDLE_LENGTH};auto arm=closest(p,shaft)-pivot;double rate=(angle[i]-pre[i])/fixedStep;Vec moving{-arm.s*rate,arm.x*rate};bool contact=seg(shaft,.012,.55,0,moving);if(contact&&rate*(upAngles[i]-restAngles[i])>0&&pass==0){++flip[i];event(SinkBallV003::Kind::Flipper,i);v.s=std::max(v.s,double(CL::flipperImpulse));}}
    double sp=norm(v);if(sp>speedLimit)v=v*(speedLimit/sp);
   }
   for(int i=0;i<3;i++){bool inside=norm(p-lanesV5[i])<=laneRadius+radius;bool previously=norm(old-lanesV5[i])<=laneRadius+radius;if(inside&&!previously){++lanes[i];event(SinkBallV003::Kind::Lane,i);}}
   bool inside=norm(p-spinnerV5)<=spinnerRadius+radius;if(inside&&!spinnerIn){++spins;event(SinkBallV003::Kind::Spinner,0);}spinnerIn=inside;
   for(int i=0;i<4;i++){bool in=norm(p-routeSensors[i])<radius+.012;if(in&&!routeIn[i]){++routeHits[i];event(SinkBallV003::Kind::Route,i);}routeIn[i]=in;}
   maxS=std::max(maxS,p.s);upper|=p.s>1.05;central|=p.s>.48&&p.s<1.03&&p.x<.211;low|=central&&p.s<.32;
   classifyShoulder(old);auto returned=session.Step(pose2(),noPlan);
   if(session.state==SinkBallV003::State::RetryReady){return;}
   if(session.state==SinkBallV003::State::Fault){reason=(std::abs(p.x)>.33||p.s>1.23)?"side-escape":"controller-fault";return;}
   if(!stop&&p.s<.055&&p.x>.25){reason=central?"shooter-return-after-play":"shooter-return-no-play";return;}if(p.s<-.015){assert(session.drainedCount==priorDrains+1&&session.body==0);reason=outsidePending?"outside-bypass-drain":"center-drain";return;}if(p.s>1.23||std::abs(p.x)>.33){reason="side-escape";return;}if(norm(v)<.025&&norm(p-old)<.00015){if(++slow>960){reason="stalled";return;}}else slow=0;


 }
 double ballHeight()const{return localCup?localCup->pose.p.h:radius;}
};
}
