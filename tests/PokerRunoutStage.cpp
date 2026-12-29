#include "PokerRunoutStage.h"
#include "PokerResultUi.h"
#include "CardMotion.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(){
 Phase2::Snapshot before,paid;
 before.handId=8;before.revision=38;before.recipient=0;before.actor=0;before.street=Street::Preflop;before.pot=30;
 before.ownHole={Card{14,0},Card{14,1}};before.players[0].stack=50;before.players[1].stack=65;
 for(int i=0;i<2;++i){before.players[i].connected=true;before.players[i].inHand=true;before.players[i].stool=i;before.players[i].handStool=i;}
 before.committedByStool={10,20,0,0};
 paid=before;paid.revision=39;paid.street=Street::Complete;paid.actor=-1;paid.showdown=true;paid.pot=0;paid.countdownSeconds=12;
 paid.boardCount=5;paid.board={Card{2,0},Card{4,1},Card{9,2},Card{10,3},Card{12,1}};
 paid.players[0].revealed=paid.ownHole;paid.players[1].revealed={Card{5,0},Card{6,1}};
 paid.players[0].stack=80;paid.players[0].payout=30;
 PokerPresentation::RunoutStage stage;assert(stage.accept(before));assert(stage.accept(paid));assert(stage.running());
 assert(stage.hud()->boardCount==0);
 auto assertHidden=[&](int count){auto h=*stage.hud();assert(h.boardCount==count && !h.showdown && h.actor==-1 && !h.countdownSeconds && h.pot==30);
  for(unsigned i=count;i<5;++i)assert(h.board[i].rank==0);
  for(auto p:h.players){assert(!p.payout && !p.revealed[0].rank && !p.revealed[1].rank);}
  assert(h.players[0].stack==50 && h.ownHole==before.ownHole);
  assert(PokerResultUi::awards(PokerResultUi::project(h)).empty());};
 assertHidden(0);
 // Late frames/readiness must never consume a future board stage.
 for(int i=0;i<200;++i)assert(!stage.tick(.25f,false));
 const auto step=[&]{for(int i=0;i<3;++i)assert(!stage.tick(.25f,true));assert(stage.tick(.25f,true));};
 step();assertHidden(3);step();assertHidden(4);step();assertHidden(5);
 auto repeated=paid;++repeated.revision;--repeated.countdownSeconds;assert(stage.accept(repeated));assertHidden(5);
 step();assertHidden(5);assert(stage.visual()->showdown && stage.visual()->players[1].revealed==paid.players[1].revealed);
 assert(!stage.visual()->players[0].payout && stage.visual()->players[0].stack==50);
 for(int i=0;i<10;++i)assert(!stage.tick(.25f,false));
 step();assert(!stage.running() && stage.hud()->players[0].payout==30 && stage.hud()->countdownSeconds==11);
 assert(PokerResultUi::awards(PokerResultUi::project(*stage.hud())).size()>0);
 assert(!stage.accept(before));
 PokerPresentation::RunoutStage late;late.accept(paid);assert(!late.running());
 PokerPresentation::RunoutStage skipped;skipped.accept(before);skipped.accept(paid);auto next=before;++next.handId;++next.revision;
 skipped.accept(next);assert(!skipped.running());const auto receipt=skipped.takeSkippedReceipt();assert(receipt&&receipt->players[0].payout==30);assert(!skipped.takeSkippedReceipt());
 PokerPresentation::RunoutStage fold;fold.accept(before);auto nonshow=paid;nonshow.showdown=false;nonshow.boardCount=0;fold.accept(nonshow);assert(!fold.running());
 // Real all-in core action, not an invented outcome.
 Holdem g;g.players[0].stack=100;g.players[1].stack=100;g.players[2].stack=0;g.players[3].stack=0;
 assert(g.startHand(481));assert(g.actor>=0);const int a=g.actor;assert(g.act(a,Action::Raise,g.players[a].stack+g.players[a].bet));assert(g.inHand());
 const auto capture=[&](unsigned rev){Phase2::Snapshot s{};s.handId=15;s.revision=rev;s.recipient=0;s.street=g.street;s.showdown=g.showdown;s.actor=g.actor;s.boardCount=g.boardCount;s.board=g.board;s.pot=g.pot();
  for(int i=0;i<4;++i){const auto& v=g.players[i];auto& p=s.players[i];p.connected=true;p.stool=i;p.handStool=v.hole[0].rank?i:-1;p.inHand=v.hole[0].rank!=0;p.folded=v.folded;p.stack=v.stack;p.payout=g.payouts[i];s.committedByStool[i]=v.committed;if(g.showdown&&!v.folded)p.revealed=v.hole;}s.ownHole=g.players[0].hole;return s;};
 const auto live=capture(1);assert(g.actor>=0&&g.act(g.actor,Action::Call));assert(!g.inHand()&&g.showdown&&g.boardCount==5);
 const auto terminal=capture(2);assert(terminal.players[0].payout+terminal.players[1].payout==200);
 PokerPresentation::RunoutStage actual;actual.accept(live);actual.accept(terminal);assert(actual.running()&&actual.hud()->boardCount==0);
 assert(!actual.hud()->players[0].stack&&!actual.hud()->players[1].stack);
 for(int i=0;i<100&&actual.running();++i)actual.tick(.25f,true);
 assert(!actual.running()&&actual.hud()->players[0].payout==g.payouts[0]&&actual.hud()->players[1].payout==g.payouts[1]);
 std::cout<<"Poker staged recipient runout PASS: hidden future board and opponents, frozen visible stacks, no award/turn/timer until actual-ready final reveal; stale, late baseline and fold unchanged.\n";
}
