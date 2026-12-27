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
  const auto textWidth=[](std::string_view s,float sz){float w=0;for(unsigned char c:s)w+=DecoHudArt::advance(c)*sz/16.f;return w;};
  assert(24+textWidth("PLAYER",15)+9<320-textWidth("COMMITTED",12));
  assert(320+9<526-textWidth("STATUS",12));
  Caldera::Engine::Engine e;InventoryReference p(e);PokerResultUi::Context c;c.street=Street::Complete;c.showdown=true;c.local=0;c.boardCount=5;c.pot=80;c.dealer=0;c.own={{{8,2},{9,3}}};c.board={{{5,1},{6,0},{7,1},{13,3},{2,0}}};
  c.players[0]={0,true,true,false,40,80,c.own};c.players[1]={1,true,true,false,40,0,{{{13,0},{12,1}}}};
  GLFWwindow win;
  for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{720,960}}){
    win.w=w;win.h=h;HudViewport vp(&win);p.drawPokerResult(vp,c,true);
    assert(!e.s.sprites.empty());
    for(auto [key,s]:e.s.sprites){assert(s.x>=0 && s.y>=0 && s.x+s.w<=w+.01 && s.y+s.h<=h+.01 && s.u>=0 && s.v>=0 && s.u1<=1 && s.v1<=1);}
    p.drawPokerResult(vp,c,false);assert(e.s.sprites.empty());
    PrizeSession items(3);
    p.draw(vp,items,0,0,{},nullptr,nullptr,{},InventoryVitals{},InventoryBalances{},&c);
    assert(!e.s.sprites.empty());
    for(auto [key,s]:e.s.sprites){assert(s.x>=0 && s.y>=0 && s.x+s.w<=w+.01 && s.y+s.h<=h+.01 && s.u>=0 && s.v>=0 && s.u1<=1 && s.v1<=1);}
    // Ten-digit theoretical input (wire normally bounded to 1M per player):
    // emitted glyphs on the numeric row must stay in their three columns.
    p.clear();auto huge=c;huge.street=Street::Turn;huge.actor=0;huge.pot=2147483647;huge.toCall=2147483647;huge.players[0].committed=2147483647;
    p.draw(vp,items,0,0,{},nullptr,nullptr,{},InventoryVitals{},InventoryBalances{},&huge);
    const float sc=InventoryTileLayout::overlayScale(vp),left=32.f*sc,top=InventoryTileLayout::topInset(vp);
    for(auto [key,s]:e.s.sprites){
      // Font glyphs at the numeric row: exclude background nine-slices whose height exceeds 35px.
      const float yy=(s.y-top)/sc,xx=(s.x-left)/sc,ww=s.w/sc;
      if(yy>=120.f&&yy<132.f&&s.h/sc<=28.1f&&xx>=24.f&&xx<526.f){
        if(xx<194.f)assert(xx+ww<=174.1f);
        else if(xx<366.f)assert(xx+ww<=344.1f);
        else assert(xx+ww<=526.1f);
      }
    }
    p.clear();assert(e.s.sprites.empty());
    const auto missing=PokerResultUi::inventoryContext(true,{});assert(missing&&!missing->stateKnown);
    p.draw(vp,items,0,0,{},nullptr,nullptr,{},InventoryVitals{},InventoryBalances{},&*missing);
    assert(!e.s.sprites.empty());
    for(auto [key,s]:e.s.sprites){assert(s.x>=0 && s.y>=0 && s.x+s.w<=w+.01 && s.y+s.h<=h+.01);}
    p.clear();
  }
  std::cout<<"Stub-bound layout syntax/UV/viewport and cleanup checks passed (not SDK)\n";
}
