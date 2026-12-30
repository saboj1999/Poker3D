#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "InventoryReference.h"
#include "WalletHud.h"
#include "BlackjackPresentationGate.h"
#include "PokerRunoutStage.h"
#include "BaccaratPresentation.h"
#include <cassert>
#include <iostream>
#include <map>
using namespace Poker3D;
static std::string text(Caldera::Engine::Engine& e,std::string prefix){
 std::map<unsigned,char> glyphs;
 for(const auto& [k,s]:e.s.sprites)if(k.starts_with(prefix)&&s.tex==e.textures.at(DecoHudArt::glyphAtlas)){
  bool found=false;char c='?';
  for(unsigned ch=33;ch<=126&&!found;++ch)for(unsigned tone=0;tone<4;++tone){
    const auto uv=DecoHudArt::inkGlyph(ch,tone);
    if(std::abs(uv.u-s.u)<1e-6&&std::abs(uv.v-s.v)<1e-6&&std::abs(uv.u1-s.u1)<1e-6&&std::abs(uv.v1-s.v1)<1e-6){c=char(ch);found=true;break;}
  }
  assert(found);glyphs[std::stoul(k.substr(k.rfind('.')+1))]=c;
 }
 std::string out;for(auto [n,c]:glyphs)out+=c;return out;
}
int main(){
 namespace BJ=BlackjackPresentation;namespace CW=CasinoTableWire;namespace PK=PokerPresentation;
 InventoryBalances raw{5432,876543,987};const auto hidden=raw.forPresentation(true);
 assert(raw.chips==876543&&raw.tickets==987&&hidden.money==5432&&!hidden.chips&&!hidden.tickets&&hidden.presentationHidden);
 CW::State bs{};bs.key={CW::Game::Blackjack,0};bs.ownSeat={1,2};bs.ownStakes[0]=10;
 for(auto phase:{CW::Phase::Betting,CW::Phase::Playing,CW::Phase::Resolved}){
  bs.phase=phase;assert(BJ::hideWallet(bs,false));assert(BJ::hideWallet(bs,true)==(phase!=CW::Phase::Resolved));
 }
 auto away=bs;away.ownSeat.seatGeneration=0;assert(!BJ::hideWallet(away,false));
 auto bac=bs;bac.key.game=CW::Game::Baccarat;assert(!BJ::hideWallet(bac,false));
 assert(BaccaratPresentation::hideWallet(bac,false)&&!BaccaratPresentation::hideWallet(bac,true));
 bac.phase=CW::Phase::Betting;assert(BaccaratPresentation::hideWallet(bac,true));bac.ownSeat.seatGeneration=0;assert(!BaccaratPresentation::hideWallet(bac,false));
 auto noBet=bs;noBet.ownStakes={};assert(!BJ::hideWallet(noBet,false));
 Phase2::Snapshot ps{};ps.recipient=0;ps.players[0].inHand=true;
 for(auto street:{Street::Preflop,Street::Flop,Street::Turn,Street::River,Street::Complete}){
  ps.street=street;assert(PK::hideWallet(ps,true,false));assert(!PK::hideWallet(ps,false,false));
  assert(PK::hideWallet(ps,true,true)==(street!=Street::Complete));
 }
 ps.players[0].inHand=false;assert(!PK::hideWallet(ps,true,false));
 Caldera::Engine::Engine e;InventoryReference ref(e,"proof.inv.");PrizeSession items(3);GLFWwindow win;
 unsigned checks=0;
 for(auto [w,h]:{std::pair{640,480},std::pair{720,960},std::pair{1280,720},std::pair{1920,1080}}){
  win.w=w;win.h=h;HudViewport vp(&win);
  for(bool compact:{false,true}){
   ref.clear();if(compact)ref.drawCompactStats(vp,{80,75},hidden);
   else ref.draw(vp,items,0,0,{},nullptr,nullptr,{},InventoryVitals{80,75},hidden);
   auto glyph=text(e,"proof.inv.");assert(glyph.find("Money5,432ChipsHiddenTicketsHidden")!=std::string::npos);
   assert(glyph.find("876,543")==std::string::npos&&glyph.find("987")==std::string::npos);
   if(w==640)std::cout<<(compact?"Compact":"Full")<<" masked source glyphs: "<<glyph<<"\n";
   for(const auto&[k,s]:e.s.sprites)assert(s.x>=-.02f&&s.y>=-.02f&&s.x+s.w<=w+.02f&&s.y+s.h<=h+.02f);
   // Restore fresh authoritative amounts on leaving or completed presentation.
   if(compact)ref.drawCompactStats(vp,{80,75},raw.forPresentation(false));
   else ref.draw(vp,items,0,0,{},nullptr,nullptr,{},InventoryVitals{80,75},raw.forPresentation(false));
   glyph=text(e,"proof.inv.");assert(glyph.find("Money5,432Chips876,543Tickets987")!=std::string::npos);
   assert(glyph.find("Hidden")==std::string::npos);
   if(w==640)std::cout<<(compact?"Compact":"Full")<<" restored source glyphs: "<<glyph<<"\n";++checks;
  }
 }
 ref.clear();assert(e.s.sprites.empty());
 // Wallet fallback is masked from that same decision, while cash remains visible.
 NeutralHud hud(e);LocalWallet local;WalletHud wallet(hud,local);
 wallet.refreshBalances(raw.money,raw.chips,raw.tickets,true,true);hud.draw(1280,720);
 assert(text(e,"wallet.chips.styled.").find("876543")==std::string::npos);
 assert(text(e,"wallet.tickets.styled.").find("987")==std::string::npos);
 wallet.refreshBalances(raw.money,raw.chips,raw.tickets,true,false);hud.draw(1280,720);
 assert(text(e,"wallet.chips.styled.").find("876543")!=std::string::npos);
 assert(text(e,"wallet.tickets.styled.").find("987")!=std::string::npos);
 std::cout<<checks<<" actual full/compact inventory mask/restore layouts, wallet parity, Poker/BJ seated and away phase fences, actual balances preserved PASS\n";
}
