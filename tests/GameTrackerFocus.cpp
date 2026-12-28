#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "GameTrackerLayout.h"
#include "NeutralHud.h"
#include "ActiveGameCards.h"
#include "ActiveGameMiniBoard.h"
#include "PlayerMapV004.h"
#include "PersistentGameDetails.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Poker3D;
namespace T=GameTrackerLayout;
using H=ActiveGamesHud;
using Mount=Caldera::Engine::HudAnchor;
using Tone=NeutralHud::Tone;
static unsigned boxesChecked=0;
void check(const std::vector<T::Card>& cards,int w,int h){
 for(bool deco:{false,true}){
  const float s=HudViewport::scale(w,h);
  std::vector<HudStyleLayout::Box> boxes;
  for(auto& c:cards){
   boxes.push_back(HudStyleLayout::box(c.text,Mount::TopRight,c.x,c.y,w,h,0,deco,T::panelWidth));
   for(unsigned r=0;r<c.art.size();++r){
    float yy=c.boardY+r*T::cardRowReserve;
    boxes.push_back(HudStyleLayout::box(c.art[r].label,Mount::TopRight,c.x,yy,w,h,0,deco,T::panelWidth));
    boxes.push_back({float(w)+(c.x-T::panelWidth)*s,(yy+T::cardLabelHeight)*s,T::panelWidth*s,T::cardPanelHeight*s,s});
   }
   if(c.board)boxes.push_back({float(w)+(c.x-(T::panelWidth+T::miniature)*.5f)*s,c.boardY*s,T::miniature*s,T::miniature*s,s});
  }
  const auto mini=PlayerMapV004::miniBounds(w,h);
  for(unsigned i=0;i<boxes.size();++i){
   auto a=boxes[i];assert(a.x>=-.01&&a.y>=-.01&&a.x+a.w<=w+.01&&a.y+a.h<=h+.01);
   assert(!PlayerMapV004::intersects(mini,{a.x,a.y,a.w,a.h}));
   for(unsigned j=i+1;j<boxes.size();++j){
    auto b=boxes[j];assert(a.x+a.w<=b.x+.02||b.x+b.w<=a.x+.02||a.y+a.h<=b.y+.02||b.y+b.h<=a.y+.02);
   }++boxesChecked;
  }
 }
}
void exportSprites(std::ostream& out,H const& h,std::string name,int w,int v,const std::vector<T::Card>& cards){
 Caldera::Engine::Engine e;NeutralHud hud(e);ActiveGameMiniBoard chess(e);ActiveGameCards art(e);
 const float s=HudViewport::scale(w,v);art.begin();
 for(auto& c:cards){
  auto key="fixture."+std::to_string(c.slot)+"."+std::to_string(c.part);
  const auto& e0=h.entries[c.slot];
  const bool urgent=name!="standing"&&c.slot!=H::Blackjack1&&T::compactUrgent(e0.live);
  hud.setTracker(key,c.text,Mount::TopRight,c.x,c.y,urgent?Tone::Emphasis:e0.live.empty()?(e0.result.find("Net -")!=std::string::npos?Tone::Warning:Tone::Emphasis):Tone::Normal);
  if(c.board)chess.draw(*h.chessBoard(3),float(w)+(c.x-(T::panelWidth+T::miniature)*.5f)*s,c.boardY*s,26*s);
  for(unsigned r=0;r<c.art.size();++r){
   auto yy=c.boardY+r*T::cardRowReserve;
   hud.setTracker(key+".cards."+std::to_string(r),c.art[r].label,Mount::TopRight,c.x,yy,Tone::Normal);
   art.row(c.art[r],float(w)+(c.x-T::panelWidth)*s,(yy+T::cardLabelHeight)*s,s);
  }
 }
 art.flush();hud.draw(w,v);
 for(auto& [key,sp]:e.s.sprites){
  std::string tex;for(auto& [n,id]:e.textures)if(id==sp.tex)tex=n;
  out<<w<<','<<v<<','<<name<<','<<key<<','<<tex<<','<<sp.x<<','<<sp.y<<','<<sp.w<<','<<sp.h<<','<<sp.u<<','<<sp.v<<','<<sp.u1<<','<<sp.v1<<'\n';
 }
}
int main(int argc,char** argv){
 H h;chess::Room room;assert(room.sit(1,0)&&room.sit(2,1));
 h.live(H::Chess,1,"Chess: Your move when you return | White\nBoard a8-h1: W light/B dark");
 h.chessBoard(1,{room.state().board,-1,-1},false);
 h.live(H::Blackjack1,1,"Blackjack 1: Your turn | Stake 500\nYou AS KD\nDealer AC + ?");
 std::ofstream file(argc>1?argv[1]:"/tmp/tracker401.csv");
 for(auto [w,v]:{std::pair{640,400},std::pair{640,480},std::pair{720,960},std::pair{1280,720},std::pair{1920,1080},std::pair{1292,515},std::pair{3840,2160}}){
  const auto mini=PlayerMapV004::miniBounds(w,v);const auto cols=T::columnsAvailable(w,HudViewport::scale(w,v),mini.x+mini.w+8.f);
  const bool art=HudViewport::scale(w,v)>=.6f;
  auto full=T::plan(h,3,true,cols,art);
  auto focus=T::plan(h,3,true,cols,art,{true,H::Blackjack1});
  auto restored=T::plan(h,3,true,cols,art,{});
  assert(full.size()==2&&focus.size()==2&&restored.size()==full.size());
  assert(full[0].board&&focus[0].slot==H::Blackjack1&&focus[0].art.size()==(art?2:0));
  assert(focus[1].slot==H::Chess&&!focus[1].board&&focus[1].art.empty()&&focus[1].text=="Chess: Your move");
  assert(restored[0].board&&h.entries[H::Chess].liveId==1&&h.chessBoard(3));
  check(full,w,v);check(focus,w,v);check(restored,w,v);
  if(w==640&&v==480||w==1280){exportSprites(file,h,"standing",w,v,full);exportSprites(file,h,"focused",w,v,focus);}
 }
 H all=h;
 all.finish(H::Roulette1,1,"Roulette 1: 0 Green | Net -4294967295",1);
 all.live(H::Roulette1,2,"Roulette 1: Bet accepted 100 | Closes in 9s");
 all.finish(H::Roulette2,1,"Roulette 2: 22 Black | Net +4294967295",1);
 all.live(H::Poker1,2,"Poker 1: Flop | Pot 50 | Action: You\nYou AS KC\nBoard 2S 3D 4H");
 all.live(H::Poker2,2,"Poker 2: Turn | Action: Player 3\nYou QS JH");
 all.live(H::Baccarat1,2,"Baccarat 1: Tie | Payout pending");
 all.finish(H::Baccarat2,1,"Baccarat 2: Banker wins | Net +4294967295",1);
 all.live(H::Baccarat2,2,"Baccarat 2: Bet accepted 400");
 all.live(H::Blackjack2,2,"Blackjack 2: Your turn | Auto-stand in 15s\nYou AS AH\nDealer KC + ?");
 all.finish(H::Blackjack2,1,"Blackjack 2: No payout | Net -4294967295",1);
 unsigned scenarios=0;
 for(auto [w,v]:{std::pair{640,400},std::pair{640,480},std::pair{720,960},std::pair{1280,720},std::pair{1920,1080},std::pair{1292,515},std::pair{3840,2160}}){
  for(int cols:{2,3,4})for(unsigned i=0;i<=H::Count;++i)for(double now:{3.0,11.0}) {
   auto focus=T::Focus{true,static_cast<H::Slot>(i)};
   auto cards=T::plan(all,now,true,cols,true,focus);
   std::array<bool,H::Count> seen{};
   for(auto& c:cards){
    seen[c.slot]=true;
    if(c.slot!=focus.slot){
     assert(!c.board&&c.art.empty());
     assert(c.text.find("Your hand")==std::string::npos&&c.text.find("Dealer")==std::string::npos);
     if(c.slot==H::Chess)assert(c.text.find("Your move")!=std::string::npos);
     if(c.slot==H::Poker1)assert(c.text.find("Your turn")!=std::string::npos);
     if(c.slot==H::Blackjack2){auto line=c.text;std::replace(line.begin(),line.end(), '\n', ' ');assert(line.find("Your turn")!=std::string::npos && line.find("15s")!=std::string::npos);}
     if(c.slot==H::Roulette1&&now<11)assert(c.text.find("-4294967295")!=std::string::npos);
    }
   }
   for(unsigned j=0;j<H::Count;++j)assert(seen[j]==!all.display(static_cast<H::Slot>(j),now).empty());
   check(cards,w,v);++scenarios;
  }
 }
 exportSprites(file,all,"multi",1280,720,T::plan(all,3,true,3,true,{true,H::Blackjack1}));
 assert(T::compactStatus("Blackjack 2: Table away turn | Auto-stand in 1s",false)=="Away turn 1s");
 assert(!T::compactUrgent("Blackjack 2: Table away turn | Auto-stand in 1s"));
 assert(!T::compactUrgent("Blackjack 2: Action: Player 2 | Auto-stand in 1s"));
 assert(T::compactUrgent("Blackjack 2: Auto-stand in 1s"));
 assert(T::compactStatus("Blackjack 2: Action: Player 2 | Auto-stand in 1s",false)=="Other turn");
 assert(T::compactStatus("Roulette 1: Bet accepted 500 | Closes in 9s",false)=="Closes 9s");
 std::cout<<"Focused station: "<<scenarios<<" simultaneous-state scenarios, "<<boxesChecked<<" actual renderer bounds, no overlap, recipient art untouched; expiry, urgent status and standing restoration PASS\n";
}
