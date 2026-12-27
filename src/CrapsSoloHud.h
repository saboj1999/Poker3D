#pragma once
#include "CrapsRound.h"
#include <string>
#ifdef POKER3D_SCREEN_HUD
#include "NeutralHud.h"
#endif

namespace Poker3D::CrapsSoloHud {
struct Text {std::string status,controls;};
inline Text active(const CrapsRound::Round& round,unsigned amount,const std::string& notice){
    const auto dice=round.lastDice();
    const auto stake=*round.stake(0);
    const auto outcome=dice.valid()?"Dice "+std::to_string(dice.first)+" + "+
        std::to_string(dice.second)+" = "+std::to_string(dice.total()):"Awaiting roll";
    return {
        "CRAPS | "+std::string(round.point()?"POINT "+std::to_string(round.point()):"POINT OFF")+
        "\n"+outcome+"\nPASS "+std::to_string(stake.pass)+" | DON'T "+std::to_string(stake.dont)+"\n"+notice,
        round.point()?"ENTER Roll again | E / ESC Leave":
            "UP/DOWN Chip "+std::to_string(amount)+" | P Pass | O Don't\nBACKSPACE Undo | ENTER Roll | E Leave"
    };
}
#ifdef POKER3D_SCREEN_HUD
inline void draw(NeutralHud& hud,bool standing,bool prompt,bool busy,const Text& text){
    using A=Caldera::Engine::HudAnchor;
    hud.set("craps.status",standing?text.status:"",A::TopLeft,24.f,64.f);
    hud.set("craps.controls",standing?text.controls:"",A::BottomLeft,24.f,-160.f);
    hud.set("craps.prompt",!standing&&prompt?"E: Play Craps":"",A::Center,0.f,130.f);
    hud.set("craps.away",!standing&&busy?"Craps round pending | Return to table to finish":"",A::TopLeft,24.f,104.f);
}
#endif
}
