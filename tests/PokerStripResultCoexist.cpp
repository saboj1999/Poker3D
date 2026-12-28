#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PokerTableHud.h"
#include "InventoryReference.h"
#include <cassert>
#include <bit>
#include <cmath>
#include <iostream>
#include <string>
#include <algorithm>
using namespace Poker3D;
static std::string glyphs(Caldera::Engine::Engine& e,std::string prefix){
 std::vector<std::pair<int,char>> seen;
 const auto tex=e.textures.at(DecoHudArt::glyphAtlas);
 for(auto& [k,s]:e.s.sprites)if(k.starts_with(prefix)&&s.tex==tex){
  bool found=false;char c='?';
  for(unsigned ch=33;ch<=126&&!found;++ch)for(unsigned tone=0;tone<4;++tone){
   auto t=DecoHudArt::inkGlyph(ch,tone);
   if(std::abs(t.u-s.u)<1e-6&&std::abs(t.v-s.v)<1e-6&&std::abs(t.u1-s.u1)<1e-6&&std::abs(t.v1-s.v1)<1e-6){c=char(ch);found=true;break;}
  }
  assert(found);seen.push_back({std::stoi(k.substr(k.rfind('.')+1)),c});
 }
 std::sort(seen.begin(),seen.end());std::string r;for(auto [i,c]:seen)r+=c;return r;
}
static std::string compact(std::string s){s.erase(std::remove(s.begin(),s.end(),' '),s.end());return s;}
int main(int argc,char** argv){
 Caldera::Engine::Engine e;NeutralHud hud(e);InventoryReference result(e,"result.");
 PokerResultUi::Context c;c.street=Street::Complete;c.showdown=true;c.local=0;c.boardCount=5;c.pot=100;c.dealer=0;c.board={{{10,0},{11,0},{12,0},{13,0},{14,0}}};
 for(int i=0;i<4;++i){const int stake=(i+1)*10;c.players[i]={i,true,true,false,stake,stake,{{{static_cast<unsigned>(2+i),1},{static_cast<unsigned>(6+i),2}}}};}
 c.own=c.players[0].revealed;
 const auto rows=PokerResultUi::awards(c);
 assert(rows.size()==10);
 unsigned expectedFaces=0;
 for(const auto& a:rows)if(a.contested&&a.best.score){assert(std::popcount(a.best.used)==5);expectedFaces+=7;}
 assert(expectedFaces==63);
 for(auto[w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{1292,515},std::pair{1885,1021},std::pair{720,960},std::pair{640,480},std::pair{640,960},std::pair{3840,2160}}){
  GLFWwindow win;win.w=w;win.h=h;
  setPokerTableStatus(hud,"test",true,true,"",100,"Hand complete",false,"Players tied");
  setPokerLeave(hud,true,true);
  setPokerTableControls(hud,"test",{{"Next hand","N"}},true,true,true,"Hand complete");hud.draw(w,h);
  float actionTop=1e9;for(auto&[k,s]:e.s.sprites)if(k.starts_with("test.actions.styled."))actionTop=std::min(actionTop,s.y);
  result.drawPokerResult(HudViewport(&win),c,true);
  const auto text=glyphs(e,"result.");size_t offset=0;
  for(const auto& a:rows)for(const auto& line:PokerResultUi::awardLines(a))if(!line.empty()){
   auto pos=text.find(compact(line),offset);assert(pos!=std::string::npos);offset=pos+compact(line).size();
  }
  float resultBottom=0;unsigned faces=0;
  for(auto&[k,s]:e.s.sprites)if(k.starts_with("result.")){
   resultBottom=std::max(resultBottom,s.y+s.h);assert(s.x>=0&&s.y>=0&&s.x+s.w<=w+.02&&s.y+s.h<=h+.02);
   faces+=s.tex==e.textures.at("hud-poker-card-atlas.png");
   for(auto&[j,a]:e.s.sprites)if(j.starts_with("test.actions.styled.")||j.starts_with("test.views.styled.")||j.starts_with("room.poker-leave.styled.")){
    const bool overlap=a.x<s.x+s.w&&s.x<a.x+a.w&&a.y<s.y+s.h&&s.y<a.y+a.h;assert(!overlap);
   }
  }
  assert(faces==expectedFaces&&resultBottom<=actionTop-11.9f*PokerStripLayout::scale(w,h)+.02f);
  std::cerr<<w<<"x"<<h<<" 10 actual awards, "<<faces<<" card sprites, gap "<<actionTop-resultBottom<<"px PASS\n";
  if(argc==2&&std::string(argv[1])=="--export"&&w==1920)for(const auto& [key,s]:e.s.sprites){
   std::string texName;for(const auto& [name,id]:e.textures)if(id==s.tex)texName=name;
   std::cout<<w<<','<<h<<",showdown,"<<key<<','<<texName<<','<<s.x<<','<<s.y<<','<<s.w<<','<<s.h<<','<<s.u<<','<<s.v<<','<<s.u1<<','<<s.v1<<'\n';
  }
  result.drawPokerResult(HudViewport(&win),c,false);for(auto&[k,s]:e.s.sprites)assert(!k.starts_with("result."));
  clearPokerTableHud(hud,"test");setPokerLeave(hud,false,false);hud.draw(w,h);assert(e.s.sprites.empty());
 }
}
