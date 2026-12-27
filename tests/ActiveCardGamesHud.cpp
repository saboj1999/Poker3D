
#include "../src/ActiveCardGamesHud.h"
#include "../src/BlackjackSoloClock.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main() {
    using H=ActiveGamesHud;
    namespace A=CardGameHud;
    namespace W=CasinoTableWire;
    H hud;
    A::Memory poker,blackjack,baccarat;
    Phase2::Snapshot p;
    p.recipient=0;p.handId=19;p.players[0].connected=p.players[0].inHand=true;
    p.street=Street::Flop;p.actor=0;p.pot=48;p.ownHole={Card{14,3},Card{13,2}};
    p.boardCount=3;p.board={Card{2,0},Card{7,1},Card{9,2},Card{8,3},Card{14,0}};
    p.players[1].revealed={Card{12,0},Card{12,1}};
    A::poker(hud,H::Poker2,"Poker 2: ",p,0,poker,0);
    assert(hud.text(H::Poker2,0)=="Poker 2: Flop | Pot 48 | Action: You\nYou AS KH\nBoard 2C 7D 9H");
    p.ownHole={}; A::poker(hud,H::Poker2,"Poker 2: ",p,0,poker,1);
    assert(hud.text(H::Poker2,1).find("You AS KH")!=std::string::npos);
    p.players[0].folded=true;A::poker(hud,H::Poker2,"Poker 2: ",p,0,poker,1);
    assert(hud.text(H::Poker2,1).find("You AS KH")==std::string::npos);
    p.handId++;p.players[0].folded=false;A::poker(hud,H::Poker2,"Poker 2: ",p,0,poker,1);
    assert(hud.text(H::Poker2,1).find("You AS KH")==std::string::npos);
    W::State b;
    b.key={W::Game::Blackjack,1};b.recipient=0;b.round=10;b.ownStakes[0]=10;
    b.phase=W::Phase::Playing;b.ms=12'001;b.turnSlot=0;b.turn=1;b.dealerUp=11;
    b.ownSeat={1,1};b.occupant[2]=0;b.blackjack[2][0]={2,{1,16}};b.blackjack[1][0]={2,{13,26}};
    b.revealedDealerTail={1,{26}}; // malformed input must never reveal dealer hole before resolution
    A::casino(hud,H::Blackjack2,"Blackjack 2: ",b,0,blackjack,2);
    assert(hud.text(H::Blackjack2,2)=="Blackjack 2: Your turn | Auto-stand in 13s | Stake 10\nYou 2C 4D\nDealer QC + ?");
    b.ownSeat={1,0};b.occupant[2]=1;b.blackjack[2][0]={2,{13,26}};b.turnSlot=W::noTurn;b.turn=0;
    A::casino(hud,H::Blackjack2,"Blackjack 2: ",b,0,blackjack,3);
    assert(hud.text(H::Blackjack2,3)=="Blackjack 2: Table away turn | Auto-stand in 13s | Stake 10\nLast confirmed: You 2C 4D\nDealer QC + ?");
    b.phase=W::Phase::Resolved;b.ms=2000;b.ownReturns[0]=20;
    A::casino(hud,H::Blackjack2,"Blackjack 2: ",b,0,blackjack,4);
    assert(hud.text(H::Blackjack2,4)=="Blackjack 2: 20 chips returned\nLast confirmed: You 2C 4D\nDealer QC AD | Net +10");
    W::State a;
    a.recipient=0;a.key={W::Game::Baccarat,0};a.round=8;a.phase=W::Phase::Betting;a.ownStakes={10,0,20};a.ms=1001;
    A::casino(hud,H::Baccarat1,"Baccarat 1: ",a,0,baccarat,4);
    assert(hud.text(H::Baccarat1,4)=="Baccarat 1: Bet 30 accepted | Closes in 2s\nPlayer 10 | Tie 20");
    assert(hud.text(H::Blackjack2,4).find("20 chips returned")!=std::string::npos);
    a.phase=W::Phase::Resolved;a.ownReturns[0]=20;
    A::casino(hud,H::Baccarat1,"Baccarat 1: ",a,0,baccarat,5);
    assert(hud.text(H::Baccarat1,5)=="Baccarat 1: 20 chips returned\nPlayer 10 | Tie 20 | Net -10");
    a.round=9;a.baccarat[0]={2,{7,13}};a.baccarat[1]={2,{6,12}};a.ownReturns={};
    A::casino(hud,H::Baccarat1,"Baccarat 1: ",a,0,baccarat,6);
    assert(hud.entries[H::Baccarat1].live=="Baccarat 1: Player wins | Payout pending\nPlayer 10 | Tie 20");
    assert(hud.display(H::Baccarat1,6).find("Last: ")!=std::string::npos);
    a.ownReturns[0]=20;
    A::casino(hud,H::Baccarat1,"Baccarat 1: ",a,0,baccarat,7);
    assert(hud.text(H::Baccarat1,7)=="Baccarat 1: Player wins | 20 chips returned\nPlayer 10 | Tie 20 | Net -10");
    assert(hud.entries[H::Baccarat1].resultAt==7);
    a.round=10;a.ownReturns={};A::casino(hud,H::Baccarat1,"Baccarat 1: ",a,0,baccarat,8);
    A::casino(hud,H::Baccarat1,"Baccarat 1: ",a,0,baccarat,25);
    assert(hud.display(H::Baccarat1,25).find("Payout pending")!=std::string::npos);
    a.ownReturns[0]=20;A::casino(hud,H::Baccarat1,"Baccarat 1: ",a,0,baccarat,26);
    assert(hud.entries[H::Baccarat1].resultAt==26&&hud.hasResult(H::Baccarat1,35.9)&&!hud.hasResult(H::Baccarat1,36));
    a.recipient=1;A::casino(hud,H::Baccarat1,"Baccarat 1: ",a,0,baccarat,27);
    assert(hud.display(H::Baccarat1,27).empty());

    assert(hud.text(H::Blackjack2,14).empty() && !hud.text(H::Poker2,14).empty());
    BlackjackSoloClock clock;
    assert(!clock.awaySeconds(0)); clock.left(4000);
    assert(clock.awaySeconds(4000)==30 && clock.awaySeconds(33500)==1 && clock.awaySeconds(34000)==0);
    std::cout<<"Card HUD PASS: recipient masks, away retention, real timers, confirmed results, independent live entries\n";
}

