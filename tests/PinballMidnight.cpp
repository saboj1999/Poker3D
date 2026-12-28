#define POKER3D_PINBALL_TEST
#include "PinballMidnight.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::PinballMidnight;
static void ticks(Game& g,unsigned count,Input in={}){for(unsigned i=0;i<count;++i)g.advance(fixedStep,in);}
static bool saw(const Game& g,EventKind k,unsigned index=0){
 for(const auto& e:g.view().events)if(e.serial&&e.kind==k&&e.index==index)return true;
 return false;
}
static void physicalCircle(Game& game,Vec center,double r,EventKind k,unsigned index){
 game.testBall(center-Vec{0,r+radius+.002},Vec{0,1.9});
 ticks(game,4);
 assert(saw(game,k,index));
}
int main(){
 static_assert(fixedStep*speedLimit<radius);
 Game g;assert(g.view().phase==Phase::Ready&&g.view().ballNumber==1);
 ticks(g,192,{true,false,false});assert(g.view().charge>.49&&g.view().charge<.51);
 ticks(g,1);assert(g.view().phase==Phase::Playing&&saw(g,EventKind::Launch));
 bool leftLane=false,up=false;double maxS=0;
 for(unsigned i=0;i<960;++i){ticks(g,1);const auto& v=g.view();maxS=std::max(maxS,v.ball.s);if(v.ball.s>.95)up=true;if(up&&v.ball.x<.21)leftLane=true;if(v.phase!=Phase::Playing)break;}
 std::cout<<"launch max s "<<maxS<<" deflected "<<leftLane<<"\n";
 assert(up&&leftLane);
 for(unsigned i=0;i<3;++i){
  Game b;physicalCircle(b,bumpers[i],bumperRadius,EventKind::Pop,i);
  assert(b.view().score==1000&&norm(b.view().velocity)>1.5);
  ticks(b,2);assert(b.view().score==1000);
 }
 Game bank;
 for(unsigned i=0;i<5;++i){
  physicalCircle(bank,targets[i],targetRadius,EventKind::Target,i);
 }
 assert(bank.view().score==5*500+2500&&bank.view().targetMask==0&&saw(bank,EventKind::TargetBank));
 Game top;
 for(unsigned i=0;i<3;++i){
  top.testBall(lanes[i]+Vec{-.045,0},Vec{1.5,0});
  ticks(top,4);assert(saw(top,EventKind::Lane,i));
  top.testBall({-.20,.55},{0,0});ticks(top,1);
 }
 assert(top.view().score==3*250+1500&&top.view().laneMask==0&&saw(top,EventKind::LaneBank));
 Game spin;spin.testBall(spinner+Vec{0,-.06},Vec{0,2.});ticks(spin,10);
 assert(spin.view().score==100&&saw(spin,EventKind::Spinner));
 ticks(spin,3);assert(spin.view().score==100);
 for(unsigned i=0;i<2;++i){
  Game s;const auto mid=(slings[i].a+slings[i].b)*.5;
  const auto delta=slings[i].b-slings[i].a;
  Vec n=unit({delta.s,-delta.x});if(i==1)n=n*-1;
  s.testBall(mid+n*(radius+railRadius+.002),n*-1.5);ticks(s,4);
  assert(saw(s,EventKind::Sling,i)&&s.view().score==100);
 }
 // Real moving paddle tip meets an incoming ball and changes velocity.
 for(unsigned i=0;i<2;++i){
  Game held,rest;
  const auto tip=flipperTip(i,restAngles[i]);
  const auto dir=Vec{std::cos(restAngles[i]),std::sin(restAngles[i])};
  const auto normal=i==0?Vec{-dir.s,dir.x}:Vec{dir.s,-dir.x};
  const Vec ball=tip-dir*.025+normal*(radius+flipperRadius+.003);
  held.testBall(ball,{0,-.7});rest.testBall(ball,{0,-.7});
  Input in{};if(i==0)in.left=true;else in.right=true;
  ticks(held,5,in);ticks(rest,5);
  const auto hd=held.view().velocity,rd=rest.view().velocity;
  assert(norm(hd-rd)>.25);
 }
 Game life;
 life.testBall({0,-.033},{0,-2});ticks(life,2);
 assert(life.view().phase==Phase::Ready&&life.view().ballNumber==2);
 life.testBall({0,-.04},{0,-1});ticks(life,1);
 assert(life.view().phase==Phase::Ready&&life.view().ballNumber==3);
 life.testBall({0,-.04},{0,-1});ticks(life,1);
 assert(life.view().phase==Phase::GameOver&&life.view().ballNumber==3&&saw(life,EventKind::GameOver));
 ticks(life,60,{true,true,true});assert(life.view().phase==Phase::GameOver);
 life.testScore(scoreCap-10);life.restart();assert(life.view().best==scoreCap-10&&life.view().score==0&&life.view().ballNumber==1);
 Game cap;cap.testScore(scoreCap-10);physicalCircle(cap,bumpers[0],bumperRadius,EventKind::Pop,0);
 assert(cap.view().score==scoreCap&&cap.view().events[(cap.view().eventSerial-1)%16].awarded==10);
 Game fpsA,fpsB;for(unsigned i=0;i<30;++i)fpsA.advance(1./60.,{true,false,false});
 for(unsigned i=0;i<15;++i)fpsB.advance(1./30.,{true,false,false});
 assert(std::abs(fpsA.view().charge-fpsB.view().charge)<1.e-10);
 for(unsigned i=0;i<120;++i)fpsA.advance(1./60.,{false,true,false});
 for(unsigned i=0;i<60;++i)fpsB.advance(1./30.,{false,true,false});
 assert(fpsA.view().score==fpsB.view().score&&norm(fpsA.view().ball-fpsB.view().ball)<1.e-8);
 // Repeated launch/flipper patterns exercise bounds, no tunneling or NaNs.
 Game soak;
 for(unsigned i=0;i<120000;++i){
  if(soak.view().phase==Phase::GameOver)soak.restart();
  ticks(soak,1,{(i%480)<192,(i%97)<32,(i%109)<40});
  const auto& v=soak.view();assert(std::isfinite(v.ball.x)&&std::isfinite(v.ball.s)&&norm(v.velocity)<=speedLimit+1.e-8);
  assert(v.score<=scoreCap&&v.ballNumber>=1&&v.ballNumber<=3);
  if(v.phase==Phase::Playing)assert(std::abs(v.ball.x)<=.36&&v.ball.s>=-.035&&v.ball.s<=1.26);
 }
 std::cout<<"Pinball Midnight Express PASS: physical launch deflection, 3 pop/2 sling/5 target/3 lane/spinner hits and bonuses, both moving paddles, 3-ball drain/restart/best/cap, fixed-step 30/60 fps equality, 120000 bounded soak steps\n";
}
