#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include <Caldera/Engine/Engine.h>
#include "CasinoArrivalDirectory.h"
#include "TableWaypoints.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Poker3D;
using namespace CasinoArrivalDirectory;
int main(){
 const auto start=CasinoGameplayLayout::lobbySpawn;
 const glm::vec3 inward{0,0,-1};
 assert(atFoyer(start,inward));
 assert(!atFoyer(start,{0,0,1})&&!atFoyer(start,{1,0,0}));
 assert(!atFoyer(start,{0,1,0})&&!atFoyer(start,{0,0,NAN}));
 assert(!atFoyer(start+glm::vec3(0,5.44f,0),inward));
 assert(!atFoyer(start+glm::vec3(0,0,4000),inward));
 assert(!atFoyer(start+glm::vec3(0,0,-4.f),inward));
 assert(atFoyer(start+glm::vec3(0,0,-3.f),inward));
 for(auto&st:TableWaypoints::stations)
    assert(glm::length(glm::vec2(st.floor.x-start.x,st.floor.z-start.z))>=TableWaypoints::range);
 // Source doorway/title labels, no obsolete brand.
 assert(std::string_view(EntrancePreview::interior.title).find("Grand Palace")==std::string_view::npos);
 unsigned scenarios=0,glyphs=0,bounds=0,clears=0;
 for(auto [w,h]:{std::pair{640,400},std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{720,1280},std::pair{3440,1440}})
 for(bool deco:{false,true}){
  Caldera::Engine::Engine e;if(!deco)e.missing=DecoHudArt::atlas;
  NeutralHud hud(e);GLFWwindow win;win.w=w;win.h=h;win.lw=w/2;win.lh=h/2;
  const auto glyph=e.addTexture(deco?DecoHudArt::glyphAtlas:"hud-neutral-atlas.png");
  for(bool map:{false,true})for(bool arcade:{false,true}){
   const auto t=text(map,arcade);assert((t.find("M Map")!=std::string::npos)==map);
   assert((t.find("Arcade")!=std::string::npos)==arcade);
   assert(t.find("Cashier right")!=std::string::npos&&t.find("Prizes left")!=std::string::npos);
   const auto b=layout(w,h,t,deco);assert(b&&b->scale>=.75f&&b->y>h*.5f&&b->y+b->h<=h*.85f+.01f);
   draw(hud,HudViewport(&win),true,start,inward,map,arcade);hud.draw(w,h);
   assert(!e.screenSprites().sprites.empty());++scenarios;
   for(auto&[_,s]:e.screenSprites().sprites){
    assert(s.x>=b->x-.05f&&s.y>=b->y-.05f&&s.x+s.w<=b->x+b->w+.05f&&s.y+s.h<=b->y+b->h+.05f);++bounds;
    if(s.tex==glyph){assert(s.h>=11.99f);++glyphs;}
   }
   // All independently owned inputs and scene changes use the same allowed=false gate.
   draw(hud,HudViewport(&win),false,start,inward,map,arcade);hud.draw(w,h);assert(e.screenSprites().sprites.empty());++clears;
   draw(hud,HudViewport(&win),true,start,inward,map,arcade);hud.draw(w,h);
   draw(hud,HudViewport(&win),true,start,{0,0,1},map,arcade);hud.draw(w,h);assert(e.screenSprites().sprites.empty());++clears;
   draw(hud,HudViewport(&win),true,start,inward,map,arcade);hud.draw(w,h);
   draw(hud,HudViewport(&win),true,start+glm::vec3(0,0,-4),inward,map,arcade);hud.draw(w,h);assert(e.screenSprites().sprites.empty());++clears;
   // Room loss/title transitions remove retained sprites immediately, since
   // the next title engine draw need not call roomHud.draw.
   draw(hud,HudViewport(&win),true,start,inward,map,arcade);hud.draw(w,h);
   assert(!e.screenSprites().sprites.empty());hud.remove(CasinoArrivalDirectory::key);
   assert(e.screenSprites().sprites.empty());++clears;
  }
 }
 assert(!layout(480,360,text(true,true),true));
 std::cout<<scenarios<<" actual foyer HUD layouts, "<<glyphs<<" glyph cells >=12px, "<<bounds<<" sprite containment, "<<clears<<" hide/leave/turn cases PASS\n";
}
