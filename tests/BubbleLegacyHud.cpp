#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include <Caldera/Engine/Caldera.h>
#include "BubbleRoomClient.h"
#include "BubbleLegacySeat.h"
#include "WalletHud.h"
#include <cassert>
#include <iostream>
#include <map>
using namespace Poker3D;
struct Rect{float x=1e9f,y=1e9f,r=-1e9f,b=-1e9f;bool overlaps(Rect q)const{return x<q.r&&r>q.x&&y<q.b&&b>q.y;}};
int main(){
 BubbleRoom::OwnState state;state.recipient=0;state.stand=0;state.token={1,1};state.occupants[0]=0;state.acknowledged=4;state.receipt=BubbleRoom::Status::Applied;state.ownBets[0]=10;
 state.ownLast=CrapsSolo::Report{20,10,10,10,false,false};
 BubbleRoom::ClientControls controls;
 unsigned checked=0;
 for(auto phase:{BubbleSolo::Phase::Waiting,BubbleSolo::Phase::Betting,BubbleSolo::Phase::Shooter,BubbleSolo::Phase::Rolling,BubbleSolo::Phase::Result})
 for(unsigned shooter:{0u,1u})for(unsigned page=0;page<=7;++page){
  state.display.phase=phase;state.display.point=6;state.display.seconds=10;state.display.shooter=shooter;
  state.display.settledDice=phase==BubbleSolo::Phase::Result?std::optional<BubbleRoom::Dice>{BubbleRoom::Dice{3,3}}:std::nullopt;
  controls.reset();std::optional<BubbleRoom::OwnState> o=state;
  auto ignored=[](auto){return false;};auto input=[&](CrapsSolo::Keys k){controls.update(k,true,0,o,10,ignored);};
  input({});if(page){input({.rules=true});input({});for(unsigned n=1;n<page;++n){input({.right=true});input({});}}
  assert(controls.readingRules()==bool(page));
  auto t=controls.text(state);if(page){assert(t.selection.find("Take down anytime")==std::string::npos);assert(t.selection.find("WHITE HOUSE SOLO")==std::string::npos);}
  for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{720,960},std::pair{1024,768},std::pair{2560,1080},std::pair{800,600},std::pair{640,480}}){
   Caldera::Engine::Engine e;NeutralHud hud(e);LocalWallet walletStub;WalletHud money(hud,walletStub);
   money.refreshBalances(5000,990,17,true);
   BubbleRoom::drawLegacyHud(hud,true,t);hud.draw(w,h);
   std::map<std::string,Rect> groups;for(auto& [k,s]:e.s.sprites){
    assert(s.x>=0&&s.y>=0&&s.x+s.w<=w+.02f&&s.y+s.h<=h+.02f);
    auto& b=groups[k.substr(0,k.find(".styled."))];b.x=std::min(b.x,s.x);b.y=std::min(b.y,s.y);b.r=std::max(b.r,s.x+s.w);b.b=std::max(b.b,s.y+s.h);
   }
   const float scale=HudViewport::scale(w,h),hw=(53+66*4)*scale;
   Rect hot{(w-hw)*.5f,h-80*scale,(w+hw)*.5f,float(h)};
   for(auto [name,a]:groups)if(name.starts_with("craps.")){assert(!a.overlaps(hot));for(auto [other,b]:groups)if(name!=other&&a.overlaps(b)){
    std::cerr<<"phase "<<int(phase)<<" "<<w<<" "<<name<<" overlaps "<<other<<"\n";assert(false);}
    if(!page)for(unsigned seat=0;seat<4;++seat){auto view=BubbleLegacySeat::focus(seat,PlayView::aspect(w,h));assert(view);
     for(auto p:BubblePreview::placements)if(p.seat==seat+1&&(p.module==BubblePreview::Module::control_help||p.module==BubblePreview::Module::control_wait)){
      auto ndc=PlayView::project(view->basis,BubblePreview::origin+p.local,view->lens,view->ratio);
      float x=(ndc.x+1)*w*.5f,y=(1-ndc.y)*h*.5f;
      assert(!(x>=a.x&&x<=a.r&&y>=a.y&&y<=a.b));
     }}
   }
   ++checked;
  }
 }
 std::cout<<"Legacy Bubble HUD "<<checked<<" actual emitted sprite layouts: wallet, hotbar, physical controls and panels disjoint.\n";
}
