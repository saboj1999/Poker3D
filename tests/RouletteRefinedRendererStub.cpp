#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "RouletteRefined.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(){
 Caldera::Engine::Engine e; RouletteHud::View v(e);
 GLFWwindow win;
 unsigned states=0;
 for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{3840,2160},std::pair{640,480},std::pair{720,1280},std::pair{3440,1440}}){
  win.w=w;win.h=h;HudViewport vp(&win);
  for(bool menu:{false,true})for(bool wheel:{false,true})for(bool result:{false,true})for(bool open:{false,true})for(bool pending:{false,true}){
   RouletteHud::State s{"Bets close: 15s","Balance limit: smaller bet",10000,5000,menu,wheel,false,result,false,{5000,1075000,10000},open,pending,1075000};
   s.lastPocket=1;s.lastResult={1,1,{{{5000,10000},{1000,0},{500,18000},{100,0}}}};s.viewer=0;
   assert(v.draw(vp,s)&&!e.s.sprites.empty());
   for(const auto& [id,p]:e.s.sprites){
    assert(p.x>=0&&p.y>=0&&p.x+p.w<=w+.01f&&p.y+p.h<=h+.01f);
    assert(p.u>=0&&p.v>=0&&p.u1<=1&&p.v1<=1&&p.u1>p.u&&p.v1>p.v);
   }
   s.inventory=true;assert(v.draw(vp,s)&&e.s.sprites.empty());
   assert(v.drawPublic(vp,s.lastResult,1,1)&&!e.s.sprites.empty());v.clearPublic();assert(e.s.sprites.empty());
   ++states;
  }
 }
 std::cout<<"PASS "<<states<<" actual refined draw-call bounds/UV/modal cleanup under test stub (not renderer)\n";
}
