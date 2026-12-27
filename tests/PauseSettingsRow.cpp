#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PokerMenus.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Poker3D;
int main(){
 using namespace PauseV010;
 Caldera::Engine::Engine e;View view(e);GLFWwindow win;
 const unsigned atlas=e.addTexture("hud-pause-v010.png"),glyph=e.addTexture(DecoHudArt::glyphAtlas),dark=e.addTexture("hud-station-dark-glyphs-v010.png");
 unsigned combos=0;
 for(auto [w,h]:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160},std::pair{720,1280},std::pair{2560,1080}}){
  win.w=w;win.h=h;win.lw=w;win.lh=h;HudViewport vp(&win);
  for(bool host:{false,true}){
   const auto l=Layout::make(w,h,host,true);
   for(unsigned focus:settingsOrder(host,true)){
    if(focus==noRow)continue;
    assert(view.draw(vp,host,focus,"",true));++combos;
    assert(l.hit(l.settings.x+l.settings.w*.5f,l.settings.y+l.settings.h*.5f)==settingsRow);
    unsigned chars=0,darkChars=0,selectedTiles=0;float left=1e6f,right=-1.f;
    for(auto& [k,a]:e.screenSprites().sprites){
     assert(a.w>0&&a.h>0&&a.x>=-.01f&&a.y>=-.01f&&a.x+a.w<=w+.01f&&a.y+a.h<=h+.01f);
     if((a.tex==glyph||a.tex==dark)&&l.settings.contains(a.x+.01f,a.y+.01f)){
      ++chars;if(a.tex==dark)++darkChars;left=std::min(left,a.x);right=std::max(right,a.x+a.w);
      assert(std::abs(a.h/l.scale-25.6f)<.01f);
     }
     if(a.tex==atlas&&l.settings.contains(a.x+.01f,a.y+.01f)&&a.u>=192.f/1024.f&&a.u1<=272.f/1024.f+.01f)++selectedTiles;
    }
    assert(chars==8&&darkChars==(focus==settingsRow?8u:0u));
    assert(std::abs((right-left)/l.scale-97.2f)<.05f);
    assert(std::abs((left+right)/2-(l.settings.x+l.settings.w/2))<.05f);
    assert(selectedTiles==(focus==settingsRow?9u:0u));
   }
  }
 }
 // Missing dark texture retains accessible Settings, with contrast fallback.
 Caldera::Engine::Engine missing;missing.missing="hud-station-dark-glyphs-v010.png";View fallback(missing);
 assert(fallback.settingsReady()&&fallback.draw(HudViewport(&win),false,settingsRow,"",true));
 // Actual routed title/pause menus already support Settings; verify returning to selected Pause row.
 PokerMenus menus(e);menus.bindSettings([]{return SettingsV002::Snapshot{{100,false,"Only"}};},[](auto){});
 win.w=1920;win.h=1080;win.lw=1920;win.lh=1080;menus.openPause(false);menus.tick(&win,true);
 auto tap=[&](int k){win.key[k]=1;auto out=menus.tick(&win,true).action;win.key[k]=0;menus.tick(&win,true);return out;};
 tap(GLFW_KEY_DOWN);assert(tap(GLFW_KEY_ENTER)==MenuAction::None);
 bool settings=false;for(auto& [k,a]:e.screenSprites().sprites)settings|=k.starts_with("zz.settings.v002.");assert(settings);
 assert(tap(GLFW_KEY_ESCAPE)==MenuAction::None);assert(tap(GLFW_KEY_ENTER)==MenuAction::None);
 assert(tap(GLFW_KEY_ESCAPE)==MenuAction::None);tap(GLFW_KEY_DOWN);
 assert(tap(GLFW_KEY_ENTER)==MenuAction::LeaveToTitle);
 menus.openPause(false);menus.tick(&win,true);tap(GLFW_KEY_DOWN);tap(GLFW_KEY_DOWN);tap(GLFW_KEY_DOWN);assert(tap(GLFW_KEY_ENTER)==MenuAction::Exit);
 menus.openPause(true);menus.tick(&win,true);tap(GLFW_KEY_DOWN);tap(GLFW_KEY_DOWN);assert(tap(GLFW_KEY_ENTER)==MenuAction::Invite);
 std::cout<<"Pause Settings row "<<combos<<" host/guest focus/viewport combinations; exact glyph width/center, contrast, selected tile, return/Leave routing PASS\n";
}
