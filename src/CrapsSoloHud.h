#pragma once
#include "CrapsSoloRules.h"
#include <string>
#ifdef POKER3D_SCREEN_HUD
#include "NeutralHud.h"
#endif

namespace Poker3D::CrapsSoloHud {
struct Text {std::string status,selection,controls;};
inline std::string oddsText(CrapsSolo::Ratio x){return std::to_string(x.win)+":"+std::to_string(x.unit);}
inline std::string postedRules(unsigned page){
    using namespace CrapsSolo;
    std::string header="TABLE RULES "+std::to_string(page)+"/"+std::to_string(rulePageCount)+" | ";
    switch(page){
    case 1:return header+"PASS LINE\nCome-out 7/11 win; 2/3/12 lose\n4/5/6/8/9/10 sets point\nPoint wins; 7 loses (1:1)\nLocked at point; new on come-out";
    case 2:return header+"DON'T PASS\nCome-out 2/3 win; 12 pushes\n7/11 lose; else point is ON\n7 wins; point loses (1:1)\nTake down anytime; no new at point";
    case 3:return header+"COME\nNew bet only when point is ON\n7/11 win; 2/3/12 lose\n4/5/6/8/9/10 travels\nOwn number wins; 7 loses (1:1)\nTraveled base locked";
    case 4:return header+"FIELD (ONE ROLL)\n2/12 pay "+std::to_string(fieldPay(2))+":1 (house rule)\n3/4/9/10/11 pay "+std::to_string(fieldPay(3))+":1\n5/6/7/8 lose\nSettles on next roll";
    case 5:return header+"PLACE\n4/10 "+oddsText(placeOdds(4))+"; 5/9 "+oddsText(placeOdds(5))+"; 6/8 "+oddsText(placeOdds(6))+"\nOFF on come-out; ON at point\nNumber wins (stays); 7 loses ON\nTake down anytime; whole chips";
    case 6:return header+"LINKED ODDS\nPass / Come: 4/10 "+oddsText(trueOdds(4))+"\n5/9 "+oddsText(trueOdds(5))+"; 6/8 "+oddsText(trueOdds(6))+"\nDon't: "+oddsText(trueOdds(4,true))+", "+oddsText(trueOdds(5,true))+", "+oddsText(trueOdds(6,true))+" respectively\nCome odds OFF on come-out\nLinked base required; X take down";
    case 7:return header+"WHITE HOUSE SOLO\nOFF Come odds returned if base settles\nOdds show profit; winning return adds stake\nWhole-chip units; " + std::to_string(CrapsRound::chipLimit) + " cap incl. exposure\nAt cap: winning Place may cash out\nEmpty point: free roll; no reward\nOnly fictional game chips";
    default:return {};
    }
}
inline Text active(const CrapsSolo::Rules& round,unsigned chip,const std::string& notice,CrapsSolo::Bet bet=CrapsSolo::Bet::Pass,unsigned rulePage=0){
    using namespace CrapsSolo;
    const auto dice=round.lastDice();
    const auto outcome=dice.valid()?"Dice "+std::to_string(dice.first)+" + "+
        std::to_string(dice.second)+" = "+std::to_string(dice.total()):"Awaiting roll";
    const auto menu=round.menu();const auto current=std::find(menu.begin(),menu.end(),bet);
    const auto r=round.report();
    const auto sign=r.net>0?"+":"";
    std::string status="CRAPS  |  "+std::string(round.point()?"POINT "+std::to_string(round.point()):"COME-OUT: OFF")+
        "\n"+outcome+"\nLIVE CHIPS "+std::to_string(round.total())+
        "\nLAST RETURN "+std::to_string(r.returned)+"  |  NET "+sign+std::to_string(r.net)+
        "\n"+notice;
    if(rulePage && rulePage<=rulePageCount)
        return {status,postedRules(rulePage),"LEFT / RIGHT Page   R Back\nRead only - bets and dice paused\nE / ESC Leave table"};
    const std::string held=isComeOdds(bet)?"Base "+std::to_string(round.come(betNumber(bet)))+"  Odds "+std::to_string(round.amount(bet)):
        "Held "+std::to_string(round.amount(bet));
    auto help=round.help(bet);
    if(bet==Bet::Field)help="2/12 pay 2:1; 3/4/9/10/11 1:1\n5/6/7/8 lose; one roll";
    else if(bet==Bet::Pass&&round.point())help=round.hasWagers()?(round.amount(Bet::Pass)?"Point wins; 7 loses\nContract locked":"New Pass waits for come-out\nPoint before 7 wins"):"ENTER: free point roll\nNo chips at risk";
    else if(bet==Bet::Come&&round.point())help="7/11 win; 2/3/12 lose\nOther point numbers travel";
    else if(bet==Bet::DontPass&&!round.point())help="2/3 win; 12 pushes\n7/11 lose";
    else if(isComeOdds(bet))help=help+(round.point()?"\nLinked Come number before 7 wins":"\nIf base settles, odds returned");
    else if(bet==Bet::PassOdds||bet==Bet::DontOdds)help+="\nFollows linked line; X take down";
    else help+="\n"+(round.removable(bet)?std::string("X takes this bet down"):std::string(" "));
    std::string selection=name(bet)+"  ("+std::to_string(current==menu.end()?1:current-menu.begin()+1)+"/"+std::to_string(menu.size())+")"+
        "\n"+(round.allowed(bet)?"ADD "+std::to_string(std::uint64_t(chip)*round.unit(bet)):"BET LOCKED")+"  |  "+held+
        "\n"+help;
    return {status,selection,
        std::string("FIELD 2/12 double | PLACE / COME ODDS OFF on come-out\nLEFT / RIGHT Bet   UP / DOWN Size\nB Place   X Take down   BACKSPACE Undo\n")+
         (!round.hasWagers()&&round.point()?"ENTER Free roll   R Rules   E/ESC Leave":"ENTER Roll   R Rules   E/ESC Leave")};
}
#ifdef POKER3D_SCREEN_HUD
inline void draw(NeutralHud& hud,bool standing,bool prompt,bool busy,const Text& text){
    using A=Caldera::Engine::HudAnchor;
    hud.setGameText("craps.status",standing?text.status:"",A::TopLeft,24.f,60.f,1.5f);
    hud.setGameText("craps.selection",standing?text.selection:"",A::TopLeft,24.f,300.f,1.4f);
    hud.setGameText("craps.controls",standing?text.controls:"",A::BottomLeft,24.f,-128.f,1.15f);
    hud.set("craps.prompt",!standing&&prompt?"E: Play Craps | Rules at table":"",A::Center,0.f,130.f);
    hud.set("craps.away",!standing&&busy?"Craps round pending | Return to table to finish":"",A::TopLeft,24.f,104.f);
}
#endif
}
