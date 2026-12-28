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
 static_assert(B::Rules{}.bettingMs==15000&&B::Rules{}.resultMs==12000&&B::Rules{}.chipStep==20);
 for(unsigned i=0;i<P::amounts.size();++i){const auto v=P::amounts[i];assert(v==20*(i+1));assert(B::credit({0,0,int(v)},B::Choice::Banker)==39*(i+1));}
 unsigned frames=0,picks=0;float worstGain=100.f,worstResult=100.f;
 for(unsigned seat=0;seat<4;++seat)for(float ratio:{2.38889f,16.f/9,4.f/3,1.f,.75f,.5625f,.5f}){
  Camera old,newCam;const auto o=glm::vec3(0);
  CardTableLook::overhead(old,{0,.8f,.10f},P::seats[seat],2.36f);
  const auto oldB=V::basis(old);const auto oldP=V::corners(V::cardBounds(o,false));
  const float oldFov=V::fov(oldB,oldP,ratio,32.f,.80f,.60f);
  const float lens=P::focus(newCam,o,seat,ratio);const auto basis=V::basis(newCam);
  for(auto p:P::focusPoints(o,seat)){auto q=V::project(basis,p,lens,ratio);assert(std::abs(q.x)<=.881f&&std::abs(q.y)<=.681f);++frames;}
  for(unsigned i=0;i<3;++i)for(float d:{-.025f,0.f,.025f}){
    auto pt=P::bets[seat][i]+glm::vec3(d,0,d);
    auto ndc=V::project(basis,pt,lens,ratio);auto ray=V::ray(basis,ndc,lens,ratio);
    auto hit=basis.eye+ray*((pt.y-basis.eye.y)/ray.y);assert(P::pick(hit,seat)==i);assert(!P::coversControl(ndc,int(ratio*1080),1080));++picks;
  }
  const auto span=[&](V::Basis b,float f){return glm::length(V::project(b,{-.29f,.795f,.126f},f,ratio)-V::project(b,{-.22f,.795f,.126f},f,ratio));};
  const float gain=span(basis,lens)/span(oldB,oldFov);worstGain=std::min(worstGain,gain);assert(gain>1.f);
  Camera closed;const float closedLens=P::resultFocus(closed,o,seat,ratio);const auto closedB=V::basis(closed);
  for(auto pt:P::resultPoints(o)){auto n=V::project(closedB,pt,closedLens,ratio);assert(std::abs(n.x)<=.881f&&std::abs(n.y)<=.611f);++frames;}
  // Every actual card corner in the source close framing; local right
  // pitch exceeds the physical card width even when a seat rotates the row.
  for(unsigned side=0;side<2;++side)for(unsigned count:{2u,3u})for(unsigned i=0;i<count;++i){
   auto c=P::card(side,count,i,seat);auto right=glm::vec3(std::cos(c.yaw),0,-std::sin(c.yaw));auto along=glm::vec3(std::sin(c.yaw),0,std::cos(c.yaw));
   if(i){auto prev=P::card(side,count,i-1,seat);assert(std::abs(glm::dot(c.center-prev.center,right)-.072f)<.00001f);}
   for(float dx:{-.0315f,.0315f})for(float dz:{-.044f,.044f}){auto pt=c.center+right*dx+along*dz;auto n=V::project(closedB,pt,closedLens,ratio);assert(std::abs(n.x)<=.881f&&std::abs(n.y)<=.611f);++frames;}
  }
  const float resultGain=span(closedB,closedLens)/span(oldB,oldFov);worstResult=std::min(worstResult,resultGain);assert(resultGain>1.75f);
  if(ratio>1.7f&&ratio<1.9f)std::cout<<"seat "<<seat<<"16:9 bet gain "<<gain<<" / result gain "<<resultGain<<" FOV "<<oldFov<<"->"<<lens<<"->"<<closedLens<<"\n";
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
  assert(B::Rules{}.resultMs/1000.0-t>8.0);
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
 solo.advance(26999,wallet,draw);host.advance(26999,hw,hostDraw);assert(solo.stage()==B::Stage::Result&&host.stage()==B::Stage::Result);
 solo.advance(27000,wallet,draw);host.advance(27000,hw,hostDraw);assert(solo.stage()==B::Stage::Waiting&&host.stage()==B::Stage::Waiting&&cash==1038&&hostCash==1038);
 std::cout<<frames<<" focus bounds, "<<picks<<" actual physical bet picks, min card gain "<<worstGain<<", min result gain "<<worstResult<<"; 4/5/6 exact sequential deals, 15s/12s solo+host receipt parity PASS\n";
}
