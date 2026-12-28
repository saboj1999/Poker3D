#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PokerTableHud.h"
#include "InventoryReference.h"
#include <cassert>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <string>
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
 PokerResultUi::Context c;c.street=Street::Complete;c.showdown=true;c.local=0;c.boardCount=5;c.pot=20;c.dealer=0;
 c.board={{{10,0},{8,1},{12,2},{4,0},{2,2}}};
 c.players[0]={0,true,true,false,10,20,{{{14,1},{14,2}}}};
 c.players[1]={1,true,true,false,10,0,{{{13,1},{13,2}}}};
 c.own=c.players[0].revealed;
 const auto awards=PokerResultUi::awards(c);assert(awards.size()==1&&awards[0].contested&&awards[0].best.score);
 struct Case{const char* name;NextHand::Status state;unsigned seconds;const char* expected;};
 const Case cases[]{
   {"dwell",{0,0,3,0,1,2,true,false,false},15,"Review results"},
   {"ready",{0,0,3,0,1,2,true,true,false},12,"Ready for next hand"},
   {"voted",{0,0,3,1,1,2,true,true,true},11,"You are ready"},
   {"after-leave",{0,0,2,0,1,3,true,true,false},9,"Ready for next hand"},
   {"legacy",{0,0,0,0,1,0,false,false,false},5,"Next hand in 5s"},
   {"wallet-gate",{0,0,3,0,1,4,true,false,false},0,"Waiting to deal"},
 };
 unsigned casesPassed=0;
 for(auto[w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{1292,515},std::pair{1885,1021},std::pair{720,960},std::pair{640,480},std::pair{640,960},std::pair{3840,2160}}){
  for(const auto& v:cases){
   GLFWwindow win;win.w=w;win.h=h;
   assert(NextHand::valid(v.state));
   setPokerTableStatus(hud,"test",true,true,"",20,"Hand complete",false,"Player 1 paid 20");
   setPokerTableControls(hud,"test",nextHandControls(v.state,v.seconds),true,true,true,v.seconds?"Next hand in "+std::to_string(v.seconds)+"s":"Hand complete");
   hud.draw(w,h);
   const auto text=glyphs(e,"test.actions.styled.");
   assert(text.find(compact(v.expected))!=std::string::npos);
   if(v.state.localEligible)assert(text.find(std::to_string(v.state.ready)+"/"+std::to_string(v.state.eligible)+"ready")!=std::string::npos);
   const auto items=nextHandControls(v.state,v.seconds);
   const auto keyed=std::count_if(items.begin(),items.end(),[](const auto& item){return item.key=="N";});
   assert(keyed==(v.state.open&&!v.state.voted ?1:0));
   // Same source result render, test every output sprite is within viewport and
   // non-overlapping with both action/utility strips.
   result.drawPokerResult(HudViewport(&win),c,true);
   for(auto&[k,s]:e.s.sprites){
    assert(s.x>=-0.02&&s.y>=-0.02&&s.x+s.w<=w+.02&&s.y+s.h<=h+.02);
    if(!k.starts_with("result."))continue;
    for(auto&[j,a]:e.s.sprites)if(j.starts_with("test.actions.styled.")||j.starts_with("test.views.styled.")){
     const bool overlap=a.x<s.x+s.w&&s.x<a.x+a.w&&a.y<s.y+s.h&&s.y<a.y+a.h;assert(!overlap);
    }
   }
   if(argc==2&&std::string(argv[1])=="--export"&&(w==1920||w==1280))for(const auto& [key,s]:e.s.sprites){
     std::string texName;for(const auto& [name,id]:e.textures)if(id==s.tex)texName=name;
     std::cout<<w<<','<<h<<','<<v.name<<','<<key<<','<<texName<<','<<s.x<<','<<s.y<<','<<s.w<<','<<s.h<<','<<s.u<<','<<s.v<<','<<s.u1<<','<<s.v1<<'\n';
   }
   result.drawPokerResult(HudViewport(&win),c,false);clearPokerTableHud(hud,"test");hud.draw(w,h);assert(e.s.sprites.empty());
   ++casesPassed;
  }
 }
 std::cerr<<casesPassed<<" actual HUD vote states across 8 viewports; text, N eligibility, result coexistence and cleanup PASS\n";
}
