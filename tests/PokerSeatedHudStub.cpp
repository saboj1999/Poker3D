#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PokerTableHud.h"
#include <cassert>
int main(){
 using namespace Poker3D;
 Caldera::Engine::Engine engine;
 NeutralHud hud(engine);
 for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{720,960}}){
   setPokerTableStatus(hud,"test",true,false,"Flop",80,"Action: Player 1",false);
   setPokerTableControls(hud,"test",{},true,true,true,"Action: Player 1");
   hud.draw(w,h);
   bool bottom=false;
   for(auto& [k,s]:engine.s.sprites) {
      assert(s.x>=0&&s.y>=0&&s.x+s.w<=w+.01&&s.y+s.h<=h+.01);
      assert(k.find("test.views")==std::string::npos);
      if(k.find("test.actions")!=std::string::npos) bottom|=s.y>h*.7f;
   }
   assert(bottom);
   setPokerTableControls(hud,"test",{},false,false,false);hud.draw(w,h);
   for(auto& [k,s]:engine.s.sprites) assert(k.find("test.actions")==std::string::npos);
   clearPokerTableHud(hud,"test");hud.draw(w,h);
   assert(engine.s.sprites.empty());
 }
}
