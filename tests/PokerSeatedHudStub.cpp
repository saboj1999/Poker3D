#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PokerTableHud.h"
#include "PokerPresentation.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <algorithm>
using namespace Poker3D;
using Sprite=Caldera::Engine::Sprite;
namespace D=DecoHudArt;
struct Bounds{float x=1e10f,y=1e10f,r=-1,b=-1;unsigned count=0;};
static Bounds bounds(Caldera::Engine::Engine& e,std::string prefix){
 Bounds q;
 for(auto& [k,s]:e.s.sprites)if(k.starts_with(prefix)){
  q.x=std::min(q.x,s.x);q.y=std::min(q.y,s.y);q.r=std::max(q.r,s.x+s.w);q.b=std::max(q.b,s.y+s.h);++q.count;
 }
 return q;
}
static std::string glyphs(Caldera::Engine::Engine& e,std::string prefix){
 std::vector<std::pair<int,char>> seen;
 const auto tex=e.textures.at(D::glyphAtlas);
 for(auto& [k,s]:e.s.sprites)if(k.starts_with(prefix)&&s.tex==tex) {
  char c='?'; bool found=false;
  for(unsigned ch=33;ch<=126&&!found;++ch)for(unsigned tone=0;tone<4;++tone){
   auto t=D::inkGlyph(ch,tone);
   if(std::abs(t.u-s.u)<1e-6&&std::abs(t.v-s.v)<1e-6&&std::abs(t.u1-s.u1)<1e-6&&std::abs(t.v1-s.v1)<1e-6){c=char(ch);found=true;break;}
  }
  assert(found);
  seen.push_back({std::stoi(k.substr(k.rfind('.')+1)),c});
 }
 std::sort(seen.begin(),seen.end());
 std::string result;for(auto [i,c]:seen)result+=c;return result;
}
int main(int argc,char** argv){
 Caldera::Engine::Engine engine;
 NeutralHud hud(engine);
 bool exportSprites=argc==2&&std::string(argv[1])=="--export";
 unsigned cases=0;
 struct Case {std::string name;std::vector<PokerHudItem> actions;bool hand,board;std::string idle,actionGlyphs,viewGlyphs;};
 using T=NeutralHud::Tone;
 const std::vector<Case> states{
  {"passive",{},true,false,"Action: Player 1","Action:Player1","HHoldforhandIInventory"},
  {"passive-board",{},true,true,"Action: Player 4","Action:Player4","HHoldforhandKHoldforboardIInventory"},
  {"own",{{"Check","C",T::Emphasis},{"Fold","F"},{"Bet 25","R"},{"Size","Up/Dn",T::Muted},{"All-in","A"}},true,true,"","CCheckFFoldRBet25Up/DnSizeAAll-in","HHoldforhandKHoldforboardIInventory"},
  {"large",{{PokerPresentation::callLabel(999999999,999999999),"C",T::Emphasis},{"Fold","F"},{PokerPresentation::betLabel(true,2147483647),"R"},{"Size","Up/Dn",T::Muted},{"All-in","A"}},true,true,"","CCallall-in999999999FFoldRRaiseto2147483647Up/DnSizeAAll-in","HHoldforhandKHoldforboardIInventory"},
  {"next",{{"Next hand","N"}},true,true,"","NNexthand","HHoldforhandKHoldforboardIInventory"},
  {"empty",{},false,false,"Waiting for players","Waitingforplayers","IInventory"}};
 for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{1885,1021},std::pair{1292,515},std::pair{720,960},std::pair{640,480},std::pair{640,960},std::pair{3840,2160}}){
  for(auto& st:states){
   setPokerTableControls(hud,"test",st.actions,st.hand,st.board,true,st.idle);
   hud.draw(w,h);
   auto a=bounds(engine,"test.actions.styled.");auto v=bounds(engine,"test.views.styled.");
   assert(a.count&&v.count);
   for(auto q:{a,v}){
    assert(q.x>=0&&q.y>=h*.7f&&q.r<=w+.02f&&q.b<=h+.02f);
    assert(std::abs((q.x+q.r)*.5f-w*.5f)<.02f);
   }
   const float scale=std::min({std::max(HudViewport::scale(w,h),.75f),w/1100.f,h/232.f});
   assert(v.y-a.b>=13.9f*scale-.02f);
   if(w>=1280 && h>=515){assert(a.b-a.y>=42.f-.02f&&v.b-v.y>=42.f-.02f);}
   assert(h-v.b>=47.9f*scale-.02f && h-v.b>=15.f);
   assert(glyphs(engine,"test.actions.styled.")==st.actionGlyphs);
   assert(glyphs(engine,"test.views.styled.")==st.viewGlyphs);
   unsigned gold=0,dark=0,legacyCaps=0;
   for(auto& [k,sp]:engine.s.sprites)if(sp.tex==engine.textures.at(D::atlas)){
    if(std::abs(sp.u-(1418.f+.25f)/2048.f)<1e-6 && std::abs(sp.u1-(1418.f+.75f)/2048.f)<1e-6){
     gold+=std::abs(sp.v-(863.f+.25f)/2048.f)<1e-6;
     dark+=std::abs(sp.v-(924.f+.25f)/2048.f)<1e-6;
    }
    const auto btn=D::uv(D::Tile::BtnNormal);
    legacyCaps+=(sp.u1-sp.u)>1.f/2048.f&&sp.u>=btn.u-1e-6&&sp.u1<=btn.u1+1e-6&&sp.v>=btn.v-1e-6&&sp.v1<=btn.v1+1e-6;
   }
   const unsigned caps=st.actions.size()+1u+unsigned(st.hand)+unsigned(st.board);
   assert(gold==caps*2&&dark==caps*2&&legacyCaps==0);
   if(exportSprites && (st.name=="passive"||st.name=="own"||st.name=="large") && (w==1920||w==1280||w==1292)){
    for(const auto& [k,s]:engine.s.sprites){
     std::string texName;
     for(const auto& [name,id]:engine.textures)if(id==s.tex)texName=name;
     std::cout<<w<<','<<h<<','<<st.name<<','<<k<<','<<texName<<','<<s.x<<','<<s.y<<','<<s.w<<','<<s.h<<','<<s.u<<','<<s.v<<','<<s.u1<<','<<s.v1<<'\n';
    }
   }
   ++cases;
   setPokerTableControls(hud,"test",{},false,false,false);hud.draw(w,h);assert(engine.s.sprites.empty());
  }
  setPokerTableStatus(hud,"test",true,false,"Flop",80,"Action: Player 1",false);
  setPokerLeave(hud,true,true);
  setPokerTableControls(hud,"test",{},true,true,true,"Action: Player 1");hud.draw(w,h);
  assert(bounds(engine,"test.pot").count&&bounds(engine,"room.poker-leave").count);
  clearPokerTableHud(hud,"test");hud.draw(w,h);
  assert(!bounds(engine,"test.").count&&bounds(engine,"room.poker-leave").count);
  setPokerLeave(hud,false,false);hud.draw(w,h);assert(engine.s.sprites.empty());
 }
 std::cerr<<"PASS "<<cases<<" actual emitted poker strips: centered independent rows, legal keycaps/labels exact, safe margins, no overlap, modal cleanup, top status and Leave After Hand intact\n";
}
