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
#include <tuple>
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
 namespace BJ=BlackjackPresentation;namespace CW=CasinoTableWire;
 InventoryBalances before{5432,876543,987},debit{5432,876523,987},payout{5432,876563,988};
 // Card reveal projection may withhold a result, but it may not mask or
 // freeze the separately confirmed ledger received while still seated.
 CW::State bs{};bs.key={CW::Game::Blackjack,0};bs.ownSeat={1,1};bs.ownStakes[0]=20;bs.ownReturns[0]=40;
 bs.phase=CW::Phase::Resolved;
 const auto staged=BJ::display(bs,false);assert(staged.phase==CW::Phase::Playing&&staged.ownReturns[0]==0);
 assert(BJ::display(bs,true).ownReturns[0]==40);
 Caldera::Engine::Engine e;InventoryReference ref(e,"proof.inv.");PrizeSession items(3);GLFWwindow win;
 unsigned checks=0;
 for(auto [w,h]:{std::pair{640,480},std::pair{720,960},std::pair{1280,720},std::pair{1920,1080}}){
  win.w=w;win.h=h;HudViewport vp(&win);
  for(bool compact:{false,true}){
   for(const auto& [raw,expected]:std::array<std::pair<InventoryBalances,const char*>,3>{{{before,"Money5,432Chips876,543Tickets987"},{debit,"Money5,432Chips876,523Tickets987"},{payout,"Money5,432Chips876,563Tickets988"}}}){
    ref.clear();if(compact)ref.drawCompactStats(vp,{80,75},raw);
    else ref.draw(vp,items,0,0,{},nullptr,nullptr,{},InventoryVitals{80,75},raw);
    auto glyph=text(e,"proof.inv.");assert(glyph.find(expected)!=std::string::npos);assert(glyph.find("Hidden")==std::string::npos);
    for(const auto&[k,s]:e.s.sprites)assert(s.x>=-.02f&&s.y>=-.02f&&s.x+s.w<=w+.02f&&s.y+s.h<=h+.02f);
    ++checks;
   }
  }
 }
 ref.clear();assert(e.s.sprites.empty());
 NeutralHud hud(e);LocalWallet local;WalletHud wallet(hud,local);
 for(const auto& [raw,chips,tickets]:std::array<std::tuple<InventoryBalances,const char*,const char*>,3>{{{before,"876543","987"},{debit,"876523","987"},{payout,"876563","988"}}}){
  wallet.refreshBalances(raw.money,raw.chips,raw.tickets,true);hud.draw(1280,720);
  assert(text(e,"wallet.chips.styled.").find(chips)!=std::string::npos);
  assert(text(e,"wallet.tickets.styled.").find(tickets)!=std::string::npos);
 }
 std::cout<<checks<<" actual full/compact inventory confirmed debit/payout layouts, wallet parity, independent staged card receipt PASS\n";
}
