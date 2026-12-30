#include "BaccaratPresentation.h"
#include "BaccaratHostRound.h"
#include "CardMotion.h"
#include <cassert>
#include <iostream>
#include <iomanip>
using namespace Poker3D;
namespace V=PlayView;namespace P=BaccaratPresentation;namespace B=Baccarat;namespace C=CardMotion;
struct Camera {glm::vec3 position{},forward{},right{},up{};float yaw{},pitch{};};
int main(){
 static_assert(B::Rules{}.bettingMs==15000&&B::Rules{}.resultMs==9000&&B::Rules{}.chipStep==20);
 for(unsigned i=0;i<P::amounts.size();++i){const auto v=P::amounts[i];assert(v==20*(i+1));assert(B::credit({0,0,int(v)},B::Choice::Banker)==39*(i+1));}
 unsigned frames=0,picks=0;float minFill=100.f;
 for(unsigned seat=0;seat<4;++seat)for(float ratio:{2.38889f,16.f/9,4.f/3,1.f,.75f,.5625f,.5f}){
  Camera old,newCam;const auto o=glm::vec3(0);
  CardTableLook::overhead(old,{0,.8f,.10f},P::seats[seat],2.36f);
  const auto oldB=V::basis(old);const auto oldP=V::corners(V::cardBounds(o,false));
  const float oldFov=V::fov(oldB,oldP,ratio,32.f,.80f,.60f);
  const float lens=P::focus(newCam,o,seat,ratio);const auto basis=V::basis(newCam);
  float xmax=0,ymax=0;
  for(auto p:P::focusPoints(o,seat)){auto q=V::project(basis,p,lens,ratio);assert(std::abs(q.x)<=.961f&&std::abs(q.y)<=.881f);xmax=std::max(xmax,std::abs(q.x));ymax=std::max(ymax,std::abs(q.y));++frames;}
  const float fill=std::max(xmax/.96f,ymax/.88f);minFill=std::min(minFill,fill);assert(fill>.98f);
  for(unsigned chair=0;chair<4;++chair)for(unsigned i=0;i<3;++i)for(float d:{-.025f,0.f,.025f}){
    auto pt=P::bets[chair][i]+glm::vec3(d,0,d);
    auto ndc=V::project(basis,pt,lens,ratio);auto ray=V::ray(basis,ndc,lens,ratio);
    auto hit=basis.eye+ray*((pt.y-basis.eye.y)/ray.y);assert(P::pick(hit,chair)==i);assert(!P::coversControl(ndc,int(ratio*1080),1080));++picks;
  }
  Camera closed;const float closedLens=P::resultFocus(closed,o,seat,ratio);const auto closedB=V::basis(closed);
  assert(closedLens==lens&&glm::length(closed.position-newCam.position)<.00001f&&glm::length(closed.up-newCam.up)<.00001f);
  assert(newCam.pitch<-40.f&&newCam.pitch>-55.f); auto radial=P::seats[seat];auto cameraSide=newCam.position;cameraSide.y=0.f;assert(glm::dot(radial,cameraSide)>0);
  for(auto pt:P::resultPoints(o)){auto n=V::project(closedB,pt,closedLens,ratio);assert(std::abs(n.x)<=.961f&&std::abs(n.y)<=.881f);++frames;}
  // Every exact card corner within the printed box, below its label,
  // for solo viewer and network (no viewer); 9mm between adjacent cards.
  for(unsigned side=0;side<2;++side)for(unsigned count:{2u,3u})for(unsigned i=0;i<count;++i){
   auto c=P::card(side,count,i,seat),host=P::card(side,count,i);
   assert(c.yaw==0.f&&host.yaw==0.f&&glm::length(c.center-host.center)<.00001f);
   const auto right=glm::vec3(1,0,0),along=glm::vec3(0,0,1);
   if(i){auto prev=P::card(side,count,i-1,seat);assert(std::abs(glm::dot(c.center-prev.center,right)-.072f)<.00001f);}
   const float lo=side?.0916f:-.4197f,hi=side?.4211f:-.0902f;
   for(float dx:{-.0315f,.0315f})for(float dz:{-.044f,.044f}){
    auto pt=c.center+right*dx+along*dz;assert(pt.x>lo+.006f&&pt.x<hi-.006f&&pt.z>.065f+.006f&&pt.z<.1971f-.006f);
    auto n=V::project(closedB,pt,closedLens,ratio);assert(std::abs(n.x)<=.961f&&std::abs(n.y)<=.881f&&!P::coversControl(n,int(ratio*1080),1080));++frames;
   }
  }
  if(ratio>1.7f&&ratio<1.9f)std::cout<<"seat "<<seat<<" 16:9 tabletop fill "<<xmax<<"x"<<ymax<<" FOV "<<lens<<" stable result\n";
 }
 // Live authorized result: no card leaps face-up on first frame, exact
 // sequential order, every card visibly settles, and original default unaffected.
 for(unsigned count:{4,5,6}){
  C::Track<6,C::BaccaratTiming> slow;C::Track<6> normal;std::array<C::Target,6> targets{};
  slow.observe({1,1},targets,{},{});
  normal.observe({1,1},targets,{},{});
  for(unsigned i=0;i<count;++i)targets[i]={C::Surface::Face,std::uint8_t(i+1),{float(i)*.1f,.795f,.1f,0},i};
  slow.observe({1,2},targets,{},{});normal.observe({1,2},targets,{},{});
  assert(!slow.settled()&&!normal.settled());
  for(unsigned k=0;k<30;++k){slow.tick(.01f);normal.tick(.01f);}
  assert(slow.sample(0).card.surface==C::Surface::Back&&!slow.sample(1).card.visible());
  for(unsigned k=0;k<70;++k){slow.tick(.01f);normal.tick(.01f);}
  assert(normal.settled()&&!slow.settled());
  double t=1.;while(!slow.settled()&&t<5.){slow.tick(.01f);t+=.01;for(unsigned i=1;i<count;++i)if(slow.sample(i).card.surface==C::Surface::Face)assert(slow.sample(i-1).card.surface==C::Surface::Face);}
  assert(slow.settled()&&t<4.0&&t>2.4);for(unsigned i=0;i<count;++i)assert(slow.sample(i).card.face==i+1);
  assert(B::Rules{}.resultMs/1000.0-t>5.0);
 }
 int cash=1000,hostCash=1000,deals=0,hostDeals=0;
 B::Table solo;B::HostRound host;
 auto wallet=[&](std::int64_t d){cash+=int(d);return true;};
 auto hw=[&](B::WalletOwner,std::int64_t d){hostCash+=int(d);return B::WalletResult::Applied;};
 auto deal=[] {B::Deal d;d.winner=B::Choice::Banker;return d;};
 auto draw=[&]{++deals;return deal();};auto hostDraw=[&]{++hostDeals;return deal();};
 assert(solo.bet(B::Choice::Banker,40,0,wallet));assert(host.bet(0,{1,1},B::Choice::Banker,40,0,hw));
 solo.advance(14999,wallet,draw);host.advance(14999,hw,hostDraw);assert(!deals&&!hostDeals&&cash==960&&hostCash==960);
 solo.advance(15000,wallet,draw);host.advance(15000,hw,hostDraw);assert(deals==1&&hostDeals==1&&cash==1038&&hostCash==1038);
 assert(!solo.bet(B::Choice::Player,20,15001,wallet)&&!host.bet(0,{1,1},B::Choice::Player,20,15001,hw));
 solo.advance(23999,wallet,draw);host.advance(23999,hw,hostDraw);assert(solo.stage()==B::Stage::Result&&host.stage()==B::Stage::Result);
 solo.advance(24000,wallet,draw);host.advance(24000,hw,hostDraw);assert(solo.stage()==B::Stage::Waiting&&host.stage()==B::Stage::Waiting&&cash==1038&&hostCash==1038);
 // Solo renderer may settle late; only actual readable start owns five seconds.
 B::Table delayed;int delayedCash=1000,delayedDeals=0;
 auto lateWallet=[&](std::int64_t d){delayedCash+=int(d);return true;};
 auto lateDraw=[&]{++delayedDeals;return deal();};
 assert(delayed.bet(B::Choice::Banker,40,0,lateWallet));
 delayed.advance(15000,lateWallet,lateDraw);assert(delayedCash==1038);
 delayed.visualResult(26000,false);delayed.advance(26000,lateWallet,lateDraw);
 assert(delayed.stage()==B::Stage::Result&&delayedCash==1038&&delayedDeals==1);
 delayed.visualResult(28000,true);assert(delayed.resultSeconds(28000)==5);
 delayed.visualResult(30000,true);assert(delayed.resultSeconds(30000)==3);
 delayed.advance(32999,lateWallet,lateDraw);assert(delayed.stage()==B::Stage::Result);
 delayed.advance(33000,lateWallet,lateDraw);assert(delayed.stage()==B::Stage::Waiting&&delayedCash==1038&&delayedDeals==1);
 std::cout<<frames<<" focus bounds, "<<picks<<" actual physical bet picks, min full-table fit utilization "<<minFill<<"; 4/5/6 exact sequential deals, 15s/9s solo+host receipt parity PASS\n";
}
