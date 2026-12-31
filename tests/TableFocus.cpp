#include "TableFocus.h"
#include "PokerTableLayout.h"
#include "BlackjackCardLayout.h"
#include "CrapsPreview.h"
#include "BubblePreview.h"
#include "ChessTableView.h"
#include "RouletteBettingPreview.h"
#include "RouletteSeatPose.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <iomanip>
using namespace Poker3D;
namespace F=TableFocus;namespace V=PlayView;
struct FixtureCamera {glm::vec3 position{},forward{},right{},up{};float fov{},yaw{},pitch{};
  void updateVectors(){const auto y=glm::radians(yaw),p=glm::radians(pitch);forward=glm::normalize(glm::vec3(std::cos(y)*std::cos(p),std::sin(p),std::sin(y)*std::cos(p)));right=glm::normalize(glm::cross(forward,glm::vec3(0,1,0)));up=glm::normalize(glm::cross(right,forward));}
};
int main(int argc,char**){
 constexpr std::array sizes{glm::ivec2(1920,1080),glm::ivec2(1280,720),glm::ivec2(640,480),glm::ivec2(720,960),glm::ivec2(1292,515),glm::ivec2(3840,2160),glm::ivec2(540,1080),glm::ivec2(1024,768)};
 using G=F::Game;
 const std::array bjSeats{glm::vec3(1.46863f,0,.38925f),glm::vec3(.58073f,0,1.14069f),glm::vec3(-.58073f,0,1.14069f),glm::vec3(-1.46863f,0,.38925f)};
 unsigned corners=0,chess=0,card=0,roulette=0;float worst=1.f;
 ChessTableView board;
 for(auto g:{G::Poker,G::Blackjack,G::Chess,G::Craps,G::Roulette,G::Bubble})for(unsigned table=0;table<2;++table) {
  const auto o=table?glm::vec3(30,0,-14):glm::vec3(0);
  const unsigned seats=g==G::Chess?2:4;
  for(unsigned seat=0;seat<seats;++seat)for(auto size:sizes){
   glm::vec3 foot=o;
   switch(g){case G::Poker:foot+=PokerTableLayout::localSeats[seat].anchor;break;case G::Blackjack:foot+=bjSeats[seat];break;case G::Chess:foot+=board.seatAnchor(seat);break;case G::Craps:foot+=CrapsPreview::stands[seat];break;case G::Roulette:foot+=RouletteSeatPose::anchors[seat];break;case G::Bubble:foot+=BubblePreview::seat[seat];break;default:break;}
   const float ratio=V::aspect(size.x,size.y);const auto frame=g==G::Roulette?F::roulette(o,foot,size.x,size.y):F::fit(g,o,foot,ratio);FixtureCamera cam;assert(F::apply(cam,frame)==frame.fov);
   assert(g==G::Roulette?(cam.pitch<-89.f&&cam.pitch>-90.f&&std::abs(cam.yaw+90.f)<.002f):(cam.pitch<-40.f&&cam.pitch>-55.f));auto side=foot-o;side.y=0;auto viewSide=cam.position-o;viewSide.y=0;if(g!=G::Roulette)assert(glm::dot(side,viewSide)>0);auto basis=V::basis(cam);assert(glm::length(basis.forward-frame.basis.forward)<.0001f&&glm::length(basis.right-frame.basis.right)<.0001f);
   auto box=F::bounds(g,o);float x=0,y=0;
   for(auto p:(g==G::Roulette?[] (glm::vec3 a){auto q=V::corners(F::rouletteFeltBounds(a));return std::vector<glm::vec3>(q.begin(),q.end());}(o):F::points(g,o))){auto q=V::project(basis,p,cam.fov,ratio);assert(std::abs(q.x)<(g==G::Roulette?.926f:F::halfX+.001f));if(g==G::Roulette){assert(q.y<.881f);assert((1-q.y)*size.y*.5f<RouletteSelector::Layout::make(size.x,size.y).band.y);}else assert(std::abs(q.y)<F::verticalLimit(g)+.001f);x=std::max(x,std::abs(q.x));y=std::max(y,std::abs(q.y));++corners;}
   worst=std::min(worst,std::max(x/F::halfX,y/F::verticalLimit(g)));assert(g==G::Roulette?(x>=.65f||y>=.35f):(x>=.65f||y>=.65f));
   if(g==G::Chess){auto near=board.squareCenter(seat==0?0:63)+o;auto far=board.squareCenter(seat==0?56:7)+o;assert(V::project(basis,near,cam.fov,ratio).y<V::project(basis,far,cam.fov,ratio).y);}
   if(g==G::Chess&&table==0)for(int i=0;i<64;++i){auto p=board.squareCenter(i);auto q=V::project(basis,p,cam.fov,ratio);auto l=glm::vec2(size)*.5f;assert(board.pickAt(cam,cam.fov,size.x/2,size.y/2,size.x,size.y,(q.x+1)*l.x/2,(1-q.y)*l.y/2)==i);++chess;}
   if(g==G::Blackjack)for(unsigned s=0;s<4;++s)for(unsigned h=0;h<2;++h)for(unsigned i=0;i<12;++i){auto p=BlackjackCards::player(s,h,true,i);auto q=V::project(basis,o+glm::vec3(p.x,p.y,p.z),cam.fov,ratio);assert(std::abs(q.x)<.91f&&std::abs(q.y)<.76f);++card;}
   if(g==G::Roulette&&table==0)for(unsigned z=0;z<RoulettePreview::zones.size();++z){const auto& zone=RoulettePreview::zones[z];for(unsigned v=0;v<=zone.count;++v){const auto p=v==zone.count?zone.center:glm::mix(zone.center,zone.polygon[v],.95f);const auto q=V::project(basis,{p.x,RoulettePreview::feltHeight,p.y},cam.fov,ratio);const auto px=glm::vec2((q.x+1)*size.x*.5f,(1-q.y)*size.y*.5f);assert(px.y<RouletteSelector::Layout::make(size.x,size.y).band.y);auto at=RoulettePlacement::originAt(0);assert(RoulettePreview::pick(px*glm::vec2(size/2)/glm::vec2(size),size/2,size,cam.position+at,cam.forward,cam.right,cam.up,cam.fov,0)==int(z));++roulette;}}
   if(argc>1&&table==0&&seat==0) std::cout<<int(g)<<','<<size.x<<','<<size.y<<','<<cam.position.x<<','<<cam.position.y<<','<<cam.position.z<<','<<cam.forward.x<<','<<cam.forward.y<<','<<cam.forward.z<<','<<cam.up.x<<','<<cam.up.y<<','<<cam.up.z<<','<<cam.fov<<'\n';
  }
 }
 std::cerr<<corners<<" focus-bound points, "<<chess<<" actual chess HiDPI picks, "<<card<<" Blackjack actual split card target projections, "<<roulette<<" roulette zone ray round-trips; min utilized safe axis "<<worst<<" PASS\n";
}
