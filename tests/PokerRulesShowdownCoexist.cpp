#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PokerTableHud.h"
#include "InventoryReference.h"
#include "TableRulesHud.h"
#include "RoomPokerTables.h"
#include <cassert>
#include <chrono>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::Phase2;
using namespace std::chrono_literals;
namespace TR=TableRules;
int main(int argc,char** argv) {
 // Source-emitted exact ten result awards and all card sprites, plus closed
 // Rules button and actual next-hand/utility rows across eight viewports.
 Caldera::Engine::Engine e;NeutralHud hud(e),rulesHud(e);InventoryReference result(e,"result.");
 PokerResultUi::Context c;c.street=Street::Complete;c.showdown=true;c.local=0;c.boardCount=5;c.pot=100;c.dealer=0;
 c.board={{{10,0},{11,0},{12,0},{13,0},{14,0}}};
 for(int i=0;i<4;++i){const int stake=(i+1)*10;c.players[i]={i,true,true,false,stake,stake,{{{static_cast<unsigned>(2+i),1},{static_cast<unsigned>(6+i),2}}}};}
 c.own=c.players[0].revealed;assert(PokerResultUi::awards(c).size()==10);
 unsigned checked=0;
 for(auto[w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{1292,515},std::pair{1885,1021},std::pair{720,960},std::pair{640,480},std::pair{640,960},std::pair{3840,2160}}){
  GLFWwindow win;win.w=w;win.h=h;HudViewport vp(&win);
  TR::Controller ctrl;TR::Input in{};in.seat=TR::Seat{TR::Game::Poker,0,0};in.focus=true;in.neutral=true;ctrl.update(in);
  setPokerTableStatus(hud,"test",true,true,"",100,"Hand complete",false,"Players tied");
  setPokerTableControls(hud,"test",{},true,true,true,"Next hand in 12s");
  setPokerLeave(hud,true,true);
  hud.draw(w,h);result.drawPokerResult(vp,c,true);TR::draw(rulesHud,ctrl,vp,true);
  const auto layout=TR::Layout::make(w,h,true,TR::Game::Poker,0);
  assert(layout.open.contains(layout.open.x+layout.open.w/2,layout.open.y+layout.open.h/2));
  unsigned button=0;
  for(auto&[k,s]:e.s.sprites){
   assert(s.x>=-.02&&s.y>=-.02&&s.x+s.w<=w+.02&&s.y+s.h<=h+.02);
   if(!k.starts_with("rules.open."))continue;++button;
   for(auto&[other,a]:e.s.sprites)if(!other.starts_with("rules.")){
    const bool overlap=s.x<a.x+a.w&&a.x<s.x+s.w&&s.y<a.y+a.h&&a.y<s.y+s.h;
    if(overlap)std::cerr<<w<<"x"<<h<<" "<<k<<" overlaps "<<other<<"\n";
    assert(!overlap);
   }
  }
  assert(button>0);
  if(argc>1&&(w==1920||w==640))for(auto&[key,s]:e.s.sprites){
   std::string tex;for(auto&[n,id]:e.textures)if(id==s.tex)tex=n;
   std::cout<<w<<','<<h<<",closed,"<<key<<','<<tex<<','<<s.x<<','<<s.y<<','<<s.w<<','<<s.h<<','<<s.u<<','<<s.v<<','<<s.u1<<','<<s.v1<<'\n';
  }
  in.f7=true;in.neutral=false;assert(ctrl.update(in).consume&&ctrl.open());
  hud.draw(w,h,false);result.drawPokerResult(vp,c,false);TR::draw(rulesHud,ctrl,vp,true);
  for(auto&[k,s]:e.s.sprites)assert(k.starts_with("rules.")&&!k.starts_with("rules.open."));
  if(argc>1&&(w==1920||w==640))for(auto&[key,s]:e.s.sprites){
   std::string tex;for(auto&[n,id]:e.textures)if(id==s.tex)tex=n;
   std::cout<<w<<','<<h<<",modal,"<<key<<','<<tex<<','<<s.x<<','<<s.y<<','<<s.w<<','<<s.h<<','<<s.u<<','<<s.v<<','<<s.u1<<','<<s.v1<<'\n';
  }
  TR::draw(rulesHud,ctrl,vp,false);clearPokerTableHud(hud,"test");setPokerLeave(hud,false,false);hud.draw(w,h);assert(e.s.sprites.empty());
  ++checked;
 }
 std::cerr<<checked<<" viewports with all 10 awards, actual Poker Rules button and existing countdown/utility strips; modal hides all ten awards PASS\n";
}
