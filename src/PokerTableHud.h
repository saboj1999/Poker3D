#pragma once
#include "NeutralHud.h"

namespace Poker3D {
#ifdef POKER3D_SCREEN_HUD
inline void clearPokerTableHud(NeutralHud& hud,std::string_view keyPrefix) {
    for(const char* suffix:{".pot",".turn",".actions",".views"})
        hud.remove(std::string(keyPrefix)+suffix);
}
// Table information belongs to the occupied seat, not ongoing hand membership.
// Deliberately do not touch the player's wallet or independent turn warning.
inline void setPokerTableStatus(NeutralHud& hud,std::string_view keyPrefix,bool seated,
                                bool complete,int pot,std::string turn,
                                bool currentTurn=false,std::string event={}) {
    const std::string key(keyPrefix);
    if(!seated) {
        hud.remove(key+".pot");
        hud.remove(key+".turn");
        return;
    }
    const auto semantic=event+"/"+std::to_string(complete)+"/"+std::to_string(pot)+"/"+turn;
    hud.setPassive(key+".pot",std::string(complete ? "Paid " : "Pot ")+
            std::to_string(pot),HudAnchor::TopLeft,24.f,24.f,semantic);
    hud.setPassive(key+".turn",std::move(turn),HudAnchor::TopLeft,24.f,72.f,
                   semantic,currentTurn,NeutralHud::Tone::Muted);
}
#endif
}
