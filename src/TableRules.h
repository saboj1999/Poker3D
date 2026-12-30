#pragma once
#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "CrapsSoloHud.h"
namespace Poker3D::TableRules {
enum class Game {Poker,Blackjack,Baccarat,Roulette,Chess,Craps};
struct Seat {Game game;unsigned station{},chair{};bool operator==(const Seat&)const=default;};
inline const char* label(Game g){switch(g){case Game::Poker:return "TEXAS HOLD'EM";case Game::Blackjack:return "BLACKJACK";case Game::Baccarat:return "BACCARAT";case Game::Roulette:return "ROULETTE";case Game::Chess:return "CHESS";case Game::Craps:return "TRADITIONAL CRAPS";}return "";}
using Pages=std::vector<std::string>;
inline const Pages& pages(Game g){
 static const Pages poker{
 "Make the best five-card hand, or win by folds.\nTwo private cards; the board is shared.\nFlop: 3 cards. Turn: 1 more. River: 1 more.\nPlay when it is your turn. Blinds start the pot.",
 "Check if free; Call matches; Fold exits the hand.\nRaise at least the shown minimum unless all-in.\nAll-in uses your remaining stack.\nBest 5 of your 2 cards and 5 shared cards.\nEqual hands split the pot. Side pots may apply.",
 "Rank order, low to high:\nHigh card, pair, two pair, three of a kind\nStraight, flush, full house, quads, straight flush\nStraight: 5 ranks in order; flush: same suit.\nAce can also complete A-2-3-4-5."};
 static const Pages bj{
 "Beat the dealer without going over 21.\nFace cards count 10; Ace counts 1 or 11.\nHit draws a card. Stand finishes your hand.\nDouble on 2 cards: extra stake, one draw, stand.\nSplit equal ranks: extra stake, two hands.",
 "Split once; split aces receive one card each.\nDealer draws below 17; stands on all 17s.\nOrdinary win: 1:1 profit; natural: 3:2.\nNatural = unsplit two-card 21, beats ordinary 21.\nEqual result pushes (stake back); bust loses.",
 "Example: 10-chip ordinary win returns 20;\na natural returns 25. Lost stake is not returned.\nHUD chip presets 10 to 1000 (host even 2 to 1000).\nUse the currently displayed legal controls.\nDealer hole card stays hidden until reveal."};
 static const Pages bac{
 "Choose Player, Banker or Tie before cards deal.\nHand closest to 9 wins; you do not draw.\nAce = 1; 2-9 face value; 10/J/Q/K = 0.\nOnly the last digit counts: 7 + 8 = 5.\nThird cards follow automatic house draw rules.",
 "Player pays 1:1 profit. Banker: 95%, round down.\nTie pays 8:1; Player/Banker stakes return on tie.\nExample: 20 on Banker wins 19, returns 39.\nBets close on the displayed timer.\nClear before betting closes to refund."};
 static const Pages rou{
 "Choose a chip value, then select a felt zone.\nAmerican wheel: 1-36, 0 and 00.\nFirst bet starts a 15-second betting timer.\nUndo before bets close to recover that bet.\nWinning zones pay stake back plus profit.",
 "Single number (including 0 or 00): 35:1.\nOne dozen or column: 2:1.\nRed/black, even/odd, 1-18/19-36: 1:1.\n0 and 00 lose all outside bets.\nSplit/corner/street bets are not supported."};
 static const Pages chess{
 "Checkmate the opposing king. White moves first.\nChoose a piece, then a legal destination.\nKing: 1 square. Queen: straight or diagonal.\nRook: straight. Bishop: diagonal.\nKnight: L-shape; can jump over other pieces.",
 "Pawn: forward 1 (or 2 on first move);\ncaptures one diagonal. Promote at the far edge.\nCastling and en passant work when legal.\nEscape check; never leave your king in check.\nCheckmate wins; no legal move without check draws.",
 "Untimed casual game; no wager required.\nThreefold repetition and 50-move rule auto-draw.\nInsufficient mating material also draws."};
 // The exact #39 rulebook owns all odds, house limits and bet restrictions.
 static const Pages craps=[](){Pages result;for(unsigned page=1;page<=CrapsSolo::rulePageCount;++page){auto text=CrapsSoloHud::postedRules(page);auto head=text.find(" | ");result.push_back(head==std::string::npos?text:text.substr(head+3));}return result;}();
 switch(g){case Game::Poker:return poker;case Game::Blackjack:return bj;case Game::Baccarat:return bac;case Game::Roulette:return rou;case Game::Chess:return chess;case Game::Craps:return craps;}return poker;
}
struct Input{std::optional<Seat> seat;bool focus{},f7{},escape{},left{},right{},alt{},click{},pointerNormal{},neutral{};bool hitOpen{},hitPrev{},hitNext{},hitClose{},restoreWhenLost{};};
class Controller{
 std::optional<Seat> seat_; bool open_{},pointer_{},fenced_{},savedCaptured_{},wasF7_{},wasEscape_{},wasLeft_{},wasRight_{},wasClick_{},wasAlt_{};
 unsigned page_{};
public:
 struct Result{bool consume{};std::optional<bool> captureCursor;};
 bool needsNeutral()const{return open_||pointer_||fenced_;}
 bool open()const{return open_;} bool pointer()const{return pointer_;} unsigned page()const{return page_;}
 const std::optional<Seat>& seat()const{return seat_;}
 Result update(Input i){
  Result out; const bool freshF7=i.f7&&!wasF7_, freshEsc=i.escape&&!wasEscape_, freshLeft=i.left&&!wasLeft_,freshRight=i.right&&!wasRight_,freshClick=i.click&&!wasClick_,freshAlt=i.alt&&!wasAlt_;
  wasF7_=i.f7;wasEscape_=i.escape;wasLeft_=i.left;wasRight_=i.right;wasClick_=i.click;wasAlt_=i.alt;
  const bool changed=i.seat!=seat_;
  if(changed||!i.focus||!i.seat){
   if(open_||pointer_){ if(!changed&&i.seat)out.captureCursor=savedCaptured_; else if(changed&&i.restoreWhenLost&&savedCaptured_)out.captureCursor=true; open_=pointer_=false;fenced_=true; }
   seat_=i.seat;page_=0;
   if(fenced_&&i.focus&&i.neutral)fenced_=false;
   out.consume=fenced_;return out; // no entry on claim/seat change frame
  }
  if(!open_&&!pointer_&&!fenced_&&freshAlt&&!i.pointerNormal){
   savedCaptured_=true;pointer_=true;out.captureCursor=false;
  }
  if(!open_&&!fenced_&&(freshF7||(freshClick&&i.hitOpen&&(i.pointerNormal||pointer_)))){
   if(!pointer_) savedCaptured_=!i.pointerNormal;
   open_=true;pointer_=false;page_=0;out.captureCursor=false;
  }else if(open_){
   if(freshF7||freshEsc||(freshClick&&i.hitClose)){
     open_=false;pointer_=false;fenced_=true;out.captureCursor=savedCaptured_;
   }else{
     const auto count=pages(seat_->game).size();
     if(freshLeft||(freshClick&&i.hitPrev))page_=(page_+count-1)%count;
     else if(freshRight||(freshClick&&i.hitNext))page_=(page_+1)%count;
   }
  }else if(pointer_&&!i.alt){pointer_=false;fenced_=true;out.captureCursor=savedCaptured_;}
  // Do not admit a fresh game action on the close frame, or until physical release.
  const bool captured=open_||pointer_||fenced_;
  if(fenced_&&i.neutral&&!open_&&!pointer_&&!out.captureCursor.has_value())fenced_=false;
  out.consume=captured;return out;
 }
};
}
