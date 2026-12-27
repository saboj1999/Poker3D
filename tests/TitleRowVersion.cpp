#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PokerMenus.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Poker3D;
int main(){
 assert(!BuildVersion::value.empty());assert(BuildVersion::label()=="v"+std::string(BuildVersion::value));
 Caldera::Engine::Engine e;TitleV010 title(e);GLFWwindow win;
 const unsigned art=e.addTexture("hud-title-v010.png"),glyph=e.addTexture(DecoHudArt::glyphAtlas),dark=e.addTexture("hud-station-dark-glyphs-v010.png");
 for(auto [w,h]:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160},std::pair{720,1280},std::pair{2560,1080}}){
  win.w=w;win.h=h;win.lw=w;win.lh=h;HudViewport vp(&win);const float s=HudViewport::scale(w,h),ox=(w-1920*s)/2,oy=(h-1080*s)/2;
  for(unsigned selected=0;selected<4;++selected){
   assert(title.draw(vp,true,false,selected,"",true));
   unsigned rowSprites=0,settingGlyphs=0,versionGlyphs=0,darkGlyphs=0;float minX=99999,maxX=-1;
   for(auto& [name,a]:e.screenSprites().sprites){
    assert(a.w>0&&a.h>0&&a.x>=-.01f&&a.y>=-.01f&&a.x+a.w<=w+.01f&&a.y+a.h<=h+.01f);
    const float x=(a.x-ox)/s,y=(a.y-oy)/s,ww=a.w/s,hh=a.h/s;
    if(a.tex==art&&std::abs(x-77)<.01f&&std::abs(ww-585)<.01f&&std::abs(hh-82)<.01f){
      const auto idx=static_cast<unsigned>(std::round((y-365)/94));assert(idx<4);++rowSprites;
      if(idx==2)assert(std::abs(a.v*2048-(selected==2?862.f:604.f))<.01f);
    }
    if((a.tex==glyph||a.tex==dark)&&y>553&&y<635){++settingGlyphs;minX=std::min(minX,x);maxX=std::max(maxX,x+ww);if(a.tex==dark)++darkGlyphs;}
    if(a.tex==glyph&&y>990){++versionGlyphs;assert(x>70&&x+ww<640&&y+hh<1080);}
   }
   assert(rowSprites==4&&settingGlyphs==8&&std::abs((minX+maxX)/2-369.5f)<.05f);
   assert(std::abs(maxX-minX-103.68f)<.05f);
   assert(darkGlyphs==(selected==2?8u:0u));assert(versionGlyphs==BuildVersion::label().size());
   auto count=e.screenSprites().sprites.size();assert(title.draw(vp,true,false,selected,"",true)&&count==e.screenSprites().sprites.size());
  }
  assert(title.draw(vp,true,true,2,"Connecting... Esc cancels",true));
  for(auto& [k,a]:e.screenSprites().sprites)if(a.tex==art&&std::abs((a.y-oy)/s-553)<.01f&&std::abs(a.w/s-585)<.01f)assert(std::abs(a.v*2048-518)<.01f);
 }
 // Preserve original title routing (Settings only when available, Escape idle no exit).
 PokerMenus menus(e);menus.bindSettings([]{return SettingsV002::Snapshot{{100,false,"Only"}};},[](auto){});
 win.w=1920;win.h=1080;win.lw=1920;win.lh=1080;menus.openTitle();menus.tick(&win,true);
 win.key[GLFW_KEY_DOWN]=1;menus.tick(&win,true);win.key[GLFW_KEY_DOWN]=0;menus.tick(&win,true);
 win.key[GLFW_KEY_DOWN]=1;menus.tick(&win,true);win.key[GLFW_KEY_DOWN]=0;menus.tick(&win,true);
 win.key[GLFW_KEY_ENTER]=1;assert(menus.tick(&win,true).action==MenuAction::None);win.key[GLFW_KEY_ENTER]=0;menus.tick(&win,true);
 bool hasSettings=false;for(auto& [k,a]:e.screenSprites().sprites)hasSettings|=k.starts_with("zz.settings.v002.");assert(hasSettings);
 std::cout<<"Title Settings uniform row, centered title-case text, selected dark glyphs, dynamic build version, 4 focus x6 viewport bounds, pending and merged Settings routing PASS\n";
}
