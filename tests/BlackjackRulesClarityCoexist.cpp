#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#define GLFW_KEY_UP 265
#define GLFW_KEY_END 269
#define GLFW_KEY_LEFT_SHIFT 340
#define GLFW_KEY_RIGHT_SHIFT 344
#define GLFW_KEY_DOWN 264
#define GLFW_KEY_N 78
#define GLFW_KEY_H 72
#define GLFW_KEY_S 83
#define GLFW_KEY_D 68
#define GLFW_KEY_P 80
#include "BlackjackTableUi.h"
#include "WalletHud.h"
#include "TableRulesHud.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
static std::string glyphs(Caldera::Engine::Engine& e,std::string prefix){
 std::vector<std::pair<int,char>> seen;auto tex=e.textures.at(DecoHudArt::glyphAtlas);
 for(auto&[k,s]:e.s.sprites)if(k.starts_with(prefix)&&s.tex==tex){
  bool found=false;char c='?';
  for(unsigned ch=33;ch<=126&&!found;++ch)for(unsigned tone=0;tone<4;++tone){
   auto t=DecoHudArt::inkGlyph(ch,tone);
   if(std::abs(t.u-s.u)<1e-6&&std::abs(t.v-s.v)<1e-6&&std::abs(t.u1-s.u1)<1e-6&&std::abs(t.v1-s.v1)<1e-6){c=char(ch);found=true;break;}
  }
  assert(found);seen.push_back({std::stoi(k.substr(k.rfind('.')+1)),c});
 }
 std::sort(seen.begin(),seen.end());std::string out;for(auto[i,c]:seen)out+=c;return out;
}
static BlackjackRound::Deck rig(std::initializer_list<Card> cards) {
 auto d=BlackjackRound::shuffled(7);auto a=d.begin();
 for(auto c:cards){auto f=std::find(a,d.end(),c);assert(f!=d.end());std::iter_swap(a++,f);}return d;
}
int main(int argc,char**argv){
 float minGap=1.e6f,minGlyph=1.e6f; unsigned glyphPairs=0;
 using R=BlackjackRound;using M=R::Move;unsigned count=0;BlackjackTableUi ui;
 int chips=100;ui.seated=true;
 const auto capture=[&](std::string tag,std::string status,std::string action,bool cards){
  for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{640,480},std::pair{720,960},std::pair{1292,515},std::pair{3840,2160},std::pair{1024,768},std::pair{2560,1080}}){
   Caldera::Engine::Engine e;NeutralHud hud(e),rulesHud(e);LocalWallet local;WalletHud wallet(hud,local);wallet.refreshBalances(5000,chips,100,true);
   ui.hud(hud,false,chips,true,0,true);hud.draw(w,h);
   GLFWwindow win{w,h};HudViewport vp(&win);
   TableRules::Controller ctrl;TableRules::Input input{};input.seat=TableRules::Seat{TableRules::Game::Blackjack,0,0};input.focus=true;input.neutral=true;assert(!ctrl.update(input).consume);
   TableRules::draw(rulesHud,ctrl,vp,true);
   bool rulesVisible=false;
   for(auto&[key,r]:e.s.sprites)if(key.starts_with("rules.open.")){
    rulesVisible=true;
    for(auto&[other,b]:e.s.sprites)if(other.starts_with("blackjack.")||other.starts_with("wallet."))
      assert(!(r.x<b.x+b.w&&b.x<r.x+r.w&&r.y<b.y+b.h&&b.y<r.y+r.h));
   }
   assert(rulesVisible);
   auto u=glyphs(e,"blackjack.utilities.styled."),a=glyphs(e,"blackjack.controls.styled."),s=glyphs(e,"blackjack.status.styled.");
   assert(s.find(status)!=std::string::npos&&a.find(action)!=std::string::npos);
   assert(u.find("Leaveseat")!=std::string::npos&&u.find("Standup")==std::string::npos);
   assert((u.find("Holdhand")!=std::string::npos)==cards&&(u.find("Holddealer")!=std::string::npos)==cards);
   const auto playing=ui.round.phase()==R::Phase::Playing;
   if(playing)for(auto [name,move]:{std::pair{"Hit",M::Hit},std::pair{"Stand",M::Stand},std::pair{"Double",M::Double},std::pair{"Split",M::Split}})
    assert((a.find(name)!=std::string::npos)==ui.round.legal(move,chips));
   else assert(a.find("Hit")==std::string::npos&&a.find("Double")==std::string::npos&&a.find("Split")==std::string::npos);
   // Compare complete source panel sprite boxes; same-panel border/glyph
   // intersections intentional, cross-panel and wallet intersections not.
   for(auto&[k,b]:e.s.sprites)if(k.starts_with("blackjack.")){
    assert(b.x>=-.02&&b.y>=-.02&&b.x+b.w<=w+.02&&b.y+b.h<=h+.02);
    auto panel=k.substr(0,k.find('.',10));
    for(auto&[other,c]:e.s.sprites)if(other.starts_with("wallet.")||(other.starts_with("blackjack.")&&!other.starts_with(panel+".")))
     assert(!(b.x<c.x+c.w&&c.x<b.x+b.w&&b.y<c.y+c.h&&c.y<b.y+b.h));
   }
   const auto glyphId=e.textures.at(DecoHudArt::glyphAtlas);
   for(auto&[key,b]:e.s.sprites)if(b.tex==glyphId){
      const bool bj=key.starts_with("blackjack.");
      if(bj)minGlyph=std::min(minGlyph,b.h);
      for(auto&[other,c]:e.s.sprites)if(c.tex==glyphId && key!=other){
        const bool sameRow=b.y<c.y+c.h-.001f&&c.y<b.y+b.h-.001f;
        assert(!(sameRow&&b.x<c.x+c.w-.001f&&c.x<b.x+b.w-.001f));
        if(bj&&other.starts_with("blackjack.")&&sameRow&&c.x>=b.x+b.w-.001f){
          minGap=std::min(minGap,c.x-b.x-b.w);++glyphPairs;
        }
      }
   }
   if(argc>1)for(auto&[key,v]:e.s.sprites){std::string tex;for(auto&[n,id]:e.textures)if(id==v.tex)tex=n;std::cout<<w<<','<<h<<','<<tag<<','<<key<<','<<tex<<','<<v.x<<','<<v.y<<','<<v.w<<','<<v.h<<','<<v.u<<','<<v.v<<','<<v.u1<<','<<v.v1<<'\n';}
   input.f7=true;input.neutral=false;assert(ctrl.update(input).consume&&ctrl.open());
   hud.draw(w,h,false);TableRules::draw(rulesHud,ctrl,vp,true);
   for(auto&[key,v]:e.s.sprites)assert(!key.starts_with("blackjack."));
   input.f7=false;input.escape=true;assert(ctrl.update(input).consume&&!ctrl.open());
   input.escape=false;assert(ctrl.update(input).consume);
   input.neutral=true;assert(ctrl.update(input).consume&&!ctrl.update(input).consume);
   TableRules::draw(rulesHud,ctrl,vp,false);
   // Actual seated cleanup removes all three UI panels, not just action row.
   ui.seated=false;ui.hud(hud,false,chips,true,0,true);hud.draw(w,h);
   for(auto&[key,v]:e.s.sprites)assert(!key.starts_with("blackjack."));
   ui.seated=true;++count;
  }
 };
 capture("ready","Setyourstake","Deal|Bet10",false);
 assert(ui.round.start(10,chips,rig({{8,0},{10,0},{8,1},{7,0},{13,0},{8,2}})));
 capture("pair","Dealerup:10ofclubsHolecardhidden","Split",true);
 assert(ui.round.act(M::Split,chips));capture("split-first","Yourturn|Hand1","Stand",true);
 assert(ui.round.act(M::Stand,chips));capture("split-second","Yourturn|Hand2","Stand",true);
 assert(ui.round.act(M::Stand,chips));assert(chips==100&&ui.round.hand(0).returned==20&&ui.round.hand(1).returned==0);
 capture("split-even","Net0|20returned","Deal|Bet10",true);
 assert(ui.round.start(10,chips,rig({{14,0},{9,1},{13,0},{8,0}})));
 assert(chips==115);capture("natural","You21|Blackjack|Bet10","Deal|Bet10",true);
 assert(ui.round.start(10,chips,rig({{10,0},{14,1},{8,0},{13,0}})));
 capture("dealer-natural","Dealerblackjack(21)","Deal|Bet10",true);
 ui=BlackjackTableUi{};ui.seated=true;chips=sharedChipLimit-5;
 capture("cap-five","Chipbalancelimit","Chipbalancelimit",false);
 chips=sharedChipLimit-1;capture("cap-one","Chipbalancelimit","Chipbalancelimit",false);
 chips=sharedChipLimit-15;assert(ui.round.start(10,chips,rig({{5,0},{10,0},{6,0},{7,0},{10,1}})));
 capture("cap-double","Yourturn","Stand",true);
 ui=BlackjackTableUi{};ui.seated=true;chips=100;
 assert(ui.round.start(10,chips,rig({{14,0},{10,0},{6,0},{7,0},{3,0}})));
 capture("soft-hand","You17soft","Double",true);
 assert(ui.round.act(M::Hit,chips));capture("soft-hit","You20soft","Stand",true);
 // Online guest joined next hand: dealer preview available, own preview absent.
 std::vector<NeutralHud::PanelItem> util;BlackjackHud::seatControls(util,true,false,true);
 assert(util.size()==4&&util[1].key=="K");
 assert(glyphPairs>0&&minGap>=1.9f&&minGlyph>=9.5f);
 std::cerr<<"Glyph-level minimum gap "<<minGap<<" px, minimum ink-cell height "<<minGlyph<<" px; "<<glyphPairs<<" ordered comparisons.\n";
 std::cerr<<"Blackjack clarity + Rules coexist PASS: "<<count<<" eight-viewport states, disjoint action/utility/status/wallet, legal prompts, mixed split and naturals, cleanup, online preview eligibility.\n";
}
