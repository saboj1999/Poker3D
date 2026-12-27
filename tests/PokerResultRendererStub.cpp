#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "InventoryReference.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(){
  // Each placed left-column result line must end before the board header.
  for(unsigned pot=0;pot<=4;++pot)for(int player=0;player<4;++player)for(int kind=0;kind<4;++kind){
    PokerResultUi::Award a{pot,player,2147483647,-2147483647,kind==0,kind==1,{8u<<20,31},{},kind==2};
    const auto lines=PokerResultUi::awardLines(a);
    for(unsigned i=0;i<lines.size();++i){
      float width=0;for(unsigned char c:lines[i])width+=DecoHudArt::advance(c)*PokerResultUi::awardLineSizes[i]/16.f;
      assert(22.f+width+9.f<271.f);
    }
  }
  Caldera::Engine::Engine e;InventoryReference p(e);PokerResultUi::Context c;c.street=Street::Complete;c.showdown=true;c.local=0;c.boardCount=5;c.pot=80;c.dealer=0;c.own={{{8,2},{9,3}}};c.board={{{5,1},{6,0},{7,1},{13,3},{2,0}}};
  c.players[0]={0,true,true,false,40,80,c.own};c.players[1]={1,true,true,false,40,0,{{{13,0},{12,1}}}};
  GLFWwindow win;
  for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{720,960}}){
    win.w=w;win.h=h;HudViewport vp(&win);p.drawPokerResult(vp,c,true);
    assert(!e.s.sprites.empty());
    for(auto [key,s]:e.s.sprites){assert(s.x>=0 && s.y>=0 && s.x+s.w<=w+.01 && s.y+s.h<=h+.01 && s.u>=0 && s.v>=0 && s.u1<=1 && s.v1<=1);}
    p.drawPokerResult(vp,c,false);assert(e.s.sprites.empty());
  }
  std::cout<<"Stub-bound layout syntax/UV/viewport and cleanup checks passed (not SDK)\n";
}
