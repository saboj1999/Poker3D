#pragma once
#include "NeutralHud.h"

namespace Poker3D {
#ifdef POKER3D_SCREEN_HUD
// Table information belongs to the occupied seat, not ongoing hand membership.
// Deliberately do not touch the player's wallet or independent turn warning.
inline void setPokerTableStatus(NeutralHud& hud,std::string_view keyPrefix,bool seated,
                                bool complete,int pot,std::string turn) {
    const std::string key(keyPrefix);
    if(!seated) {
        hud.remove(key+".pot");
        hud.remove(key+".turn");
        return;
    }
    hud.set(key+".pot",std::string(complete ? "Pot paid: " : "Pot: ")+
            std::to_string(pot),HudAnchor::TopLeft,24.f,24.f);
    hud.set(key+".turn",std::move(turn),HudAnchor::TopLeft,24.f,72.f,NeutralHud::Tone::Muted);
}
#endif
}
