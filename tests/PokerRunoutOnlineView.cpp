#define POKER3D_SCREEN_HUD 1
#include <Caldera/Engine/Caldera.h>
#include <GLFW/glfw3.h>
#include "OnlineTableView.h"
#include "PokerResultUi.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
static std::vector<std::string> sounds;
static void cue(std::string_view s){sounds.emplace_back(s);}
int main(){
 Caldera::Engine::Engine e;NeutralHud h(e);
 const std::array<SeatTrigger,4> seats{{{{-.98f,0,.73f}},{{-.45f,0,.85f}},{{.45f,0,.85f}},{{.98f,0,.73f}}}};
 OnlineTableView v(e,seats,h,{},true,cue);
 Phase2::Snapshot before{};before.handId=3;before.revision=8;before.street=Street::Preflop;before.actor=0;before.recipient=0;
 before.ownHole={Card{14,0},Card{14,1}};before.committedByStool={10,20,0,0};before.pot=30;
 for(unsigned i=0;i<2;++i){before.players[i].stool=i;before.players[i].handStool=i;before.players[i].connected=true;before.players[i].inHand=true;before.players[i].stack=100;}
 v.apply(before);const auto none=[](int){return 0.f;};v.tick(.05f,none,true,true,true);
 auto paid=before;paid.revision++;paid.street=Street::Complete;paid.actor=-1;paid.showdown=true;paid.boardCount=5;paid.countdownSeconds=12;
 paid.board={Card{2,0},Card{4,1},Card{9,2},Card{10,3},Card{12,1}};paid.players[0].payout=30;paid.players[0].stack=130;
 paid.players[0].revealed=paid.ownHole;paid.players[1].revealed={Card{5,0},Card{6,1}};
 // Tracker can poll ahead of apply: raw complete must never escape.
 assert(v.presentationFor(paid).street!=Street::Complete);
 v.apply(paid);assert(!v.resultReady(paid.handId));unsigned observed=0;
 for(int i=0;i<240&&!v.resultReady(paid.handId);++i){
    auto d=v.presentationFor(paid);assert(d.street!=Street::Complete && !d.players[0].payout && !d.players[1].revealed[0].rank);
    assert(std::find(sounds.begin(),sounds.end(),"win")==sounds.end());
    observed|=1u<<d.boardCount;
    assert(!v.tick(.05f,[](int){return 1.f;},true,true,true));
    if(!v.resultReady(paid.handId)){h.draw(640,480);const auto& labels=e.screenHud().labels;
        assert(labels.at("online.pot").text.find("Revealing cards")!=std::string::npos);
        assert(labels.at("online.pot").text.find("Paid")==std::string::npos);
        assert(labels.at("online.actions").text.find("Ready for next hand")==std::string::npos);}
 }
 assert(v.resultReady(paid.handId));
 assert((observed&(1u<<0))&&(observed&(1u<<3))&&(observed&(1u<<4))&&(observed&(1u<<5)));
 auto final=v.presentationFor(paid);assert(final.street==Street::Complete && final.players[0].payout==30);
 assert(std::count(sounds.begin(),sounds.end(),"win")==1);
 v.apply(paid);v.tick(.05f,none,true,true,true);assert(std::count(sounds.begin(),sounds.end(),"win")==1);
 std::cout<<"Actual online view PASS: projected stages 0,3,4,5, real renderer readiness, no premature action/award/cue, exactly one result.\n";
}
