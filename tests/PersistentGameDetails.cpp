#include "../src/ActiveCardGamesHud.h"
#include "../src/RouletteFeedback.h"
#include "../src/PersistentGameDetails.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace D=PersistentGameDetails;
namespace R=RouletteRound;
int main(){
    ActiveGamesHud h;using H=ActiveGamesHud;
    CardGameHud::Memory cache;Phase2::Snapshot p;p.recipient=0;p.handId=1;p.street=Street::Flop;p.actor=2;p.smallBlind=0;p.bigBlind=1;p.pot=100;
    p.players[0].connected=p.players[0].inHand=true;p.players[0].stool=2;p.players[0].handStool=2;p.committedByStool[2]=40;p.ownHole={Card{14,3},Card{13,2}};
    p.boardCount=3;p.board={Card{2,0},Card{7,1},Card{9,2},Card{},Card{}};
    CardGameHud::poker(h,H::Poker1,"Poker 1: ",p,0,cache,0);
    auto live=h.text(H::Poker1,0);assert(live.find("Action: Player 3")!=std::string::npos&&live.find("Stake 40")!=std::string::npos&&live.find("SB You | BB P2")!=std::string::npos);
    p.players[0].stool=-1;p.ownHole={};CardGameHud::poker(h,H::Poker1,"Poker 1: ",p,0,cache,1);
    assert(h.text(H::Poker1,1).find("You AS KH")!=std::string::npos&&h.text(H::Poker1,1).find("Stake 40")!=std::string::npos);
    p.street=Street::Complete;p.players[0].payout=100;CardGameHud::poker(h,H::Poker1,"Poker 1: ",p,0,cache,2);
    assert(h.text(H::Poker1,2).find("Net +60")!=std::string::npos);
    RouletteFeedback::Details d;d.remainingMs=2201;d.own[46]=10;d.own[0]=5;
    assert(!RouletteFeedback::observe(h,0,8,R::Phase::Betting,15,{},0,&d));assert(h.text(H::Roulette1,0).find("Closes in 3s")!=std::string::npos);
    assert(h.text(H::Roulette1,0).find("00 5 | Red 10")!=std::string::npos);
    d.pocket=37;assert(!RouletteFeedback::observe(h,0,8,R::Phase::Result,15,{0,1},2,&d));assert(h.text(H::Roulette1,2).find("00 Green | Net -15")!=std::string::npos);
    assert(D::pocket(0)=="0 Green"&&D::pocket(36)=="36 Red"&&D::pocket(2)=="2 Black"&&D::pocket(255).empty());
    chess::Room room;auto state=room.state();assert(D::chess(state,"Chess: Your move",false).empty());
    state.phase=chess::Phase::Playing;state.plyCount=1;state.lastMove={12,28};state.whiteToMove=false;
    auto text=D::chess(state,"Chess: Opponent's move",true);assert(text.find("Last e2-e4 | Black")!=std::string::npos&&text.find("Position ")!=std::string::npos);
    assert(D::board(chess::RoomState{})=="8/8/8/8/8/8/8/8");
    assert(h.text(H::Roulette1,12).empty()&&h.text(H::Poker1,12).empty());
    std::cout<<"Tracker: own/stable-stool poker away details, actual card masks; roulette confirmed pockets/timer/net/own zones; participant-only Chess move and board position; 10s result expiry PASS\n";
}
