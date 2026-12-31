#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "RouletteRefined.h"
#include "TableFocus.h"
#include "RouletteSeatPose.h"
#include <cassert>
#include <iostream>
#include <iomanip>
using namespace Poker3D;
namespace F=TableFocus;namespace V=PlayView;namespace P=RoulettePreview;namespace R=RoulettePlacement;
struct Box{float x0,y0,x1,y1;bool overlap(const Caldera::Engine::Sprite&p)const{return x0<p.x+p.w&&x1>p.x&&y0<p.y+p.h&&y1>p.y;}};
int main(){
 Caldera::Engine::Engine e;RouletteHud::View hud(e);GLFWwindow win;
 unsigned layouts=0,checks=0;float minWidth=1e6f,minHeight=1e6f;
 for(auto [w,h]:{std::pair{1920,1080},std::pair{1905,1074},std::pair{1280,720},std::pair{3840,2160},std::pair{640,480},std::pair{720,960},std::pair{480,1280},std::pair{3440,1440},std::pair{1292,515},std::pair{2560,1600},std::pair{1024,768},std::pair{1080,2160}}){
  win.w=w;win.h=h;HudViewport vp(&win);
  const auto origin=R::originAt(0);const auto cam=F::roulette(origin,origin+RouletteSeatPose::anchors[0],w,h);
  auto project=[&](glm::vec2 p){auto n=V::project(cam.basis,origin+glm::vec3(p.x,P::feltHeight,p.y),cam.fov,float(w)/h);return (glm::vec2(n.x,-n.y)+1.f)*glm::vec2(w,h)*.5f;};
  std::array<Box,P::zones.size()> box{};
  for(unsigned i=0;i<P::zones.size();++i){
   box[i]={1e6f,1e6f,-1e6f,-1e6f};
   for(unsigned j=0;j<P::zones[i].count;++j){auto p=project(P::zones[i].polygon[j]);auto& b=box[i];b.x0=std::min(b.x0,p.x);b.y0=std::min(b.y0,p.y);b.x1=std::max(b.x1,p.x);b.y1=std::max(b.y1,p.y);}
   auto b=box[i];minWidth=std::min(minWidth,b.x1-b.x0);minHeight=std::min(minHeight,b.y1-b.y0);
  }
  for(bool result:{false,true})for(bool open:{false,true})for(bool pending:{false,true})for(unsigned wins=0;wins<=4;++wins){
   RouletteHud::State s{"Bets close: 15s","Balance limit: smaller bet",10000,5000,true,false,false,result,false,{5000,107500,10000},open,pending,107500};
   s.controlRound=77;s.controlTable=0;s.lastPocket=1;s.lastResult.round=1;
   for(unsigned p=0;p<4;++p)s.lastResult.players[p]={5000,p<wins?10000u:0u};
   s.viewer=0;assert(hud.draw(vp,s)&&!e.s.sprites.empty());
   for(const auto& [id,p]:e.s.sprites){
    assert(p.x>=0&&p.y>=0&&p.x+p.w<=w+.01f&&p.y+p.h<=h+.01f);
    for(auto b:box){if(b.overlap(p)){std::cerr<<w<<"x"<<h<<" overlap "<<id<<" sprite "<<p.x<<","<<p.y<<","<<p.w<<","<<p.h<<" felt "<<b.x0<<","<<b.y0<<","<<b.x1<<","<<b.y1<<"\n";assert(false);}++checks;}
   }
   ++layouts;
  }
 }
 std::cout<<"Roulette fullscreen actual emitted HUD: "<<layouts<<" layouts, "<<checks<<" sprite/zone box separation checks, narrowest cell "<<minWidth<<"x"<<minHeight<<" pixels PASS.\n";
}
