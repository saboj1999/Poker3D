#pragma once
#include "CrapsSoloRules.h"
#include <string>
#ifdef POKER3D_SCREEN_HUD
#include "NeutralHud.h"
#endif

namespace Poker3D::CrapsSoloHud {
struct Text {std::string status,selection,controls;};
inline Text active(const CrapsSolo::Rules& round,unsigned chip,const std::string& notice,CrapsSolo::Bet bet=CrapsSolo::Bet::Pass){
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
    const std::string held=isComeOdds(bet)?"Base "+std::to_string(round.come(betNumber(bet)))+"  Odds "+std::to_string(round.amount(bet)):
        "Held "+std::to_string(round.amount(bet));
    auto help=round.help(bet);
    if(bet==Bet::Field)help="2/12 pay 2:1\n3/4/9/10/11 pay 1:1";
    else if(bet==Bet::Pass&&round.point())help=round.hasWagers()?"Point wins; 7 loses\nContract locked":"ENTER: free point roll\nNo chips at risk";
    else if(bet==Bet::Come&&round.point())help="7/11 win; 2/3/12 lose\nOther point numbers travel";
    else if(bet==Bet::DontPass&&!round.point())help="2/3 win; 12 pushes\n7/11 lose";
    else help+="\n"+(round.removable(bet)?std::string("X takes this bet down"):std::string(" "));
    std::string selection=name(bet)+"  ("+std::to_string(current==menu.end()?1:current-menu.begin()+1)+"/"+std::to_string(menu.size())+")"+
        "\n"+(round.allowed(bet)?"ADD "+std::to_string(std::uint64_t(chip)*round.unit(bet)):"BET LOCKED")+"  |  "+held+
        "\n"+help;
    return {status,selection,
        std::string("LEFT / RIGHT Bet   UP / DOWN Size\nB Place   X Take down   BACKSPACE Undo\n")+
         (!round.hasWagers()&&round.point()?"ENTER Free roll   E / ESC Leave":"ENTER Roll   E / ESC Leave")};
}
#ifdef POKER3D_SCREEN_HUD
inline void draw(NeutralHud& hud,bool standing,bool prompt,bool busy,const Text& text){
    using A=Caldera::Engine::HudAnchor;
    hud.setGameText("craps.status",standing?text.status:"",A::TopLeft,24.f,60.f,1.5f);
    hud.setGameText("craps.selection",standing?text.selection:"",A::TopLeft,24.f,300.f,1.4f);
    hud.setGameText("craps.controls",standing?text.controls:"",A::BottomLeft,24.f,-128.f,1.15f);
    hud.set("craps.prompt",!standing&&prompt?"E: Play Craps":"",A::Center,0.f,130.f);
    hud.set("craps.away",!standing&&busy?"Craps round pending | Return to table to finish":"",A::TopLeft,24.f,104.f);
}
#endif
}
