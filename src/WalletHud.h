#pragma once
#include "LocalWallet.h"
#include "NeutralHud.h"

namespace Poker3D {
class WalletHud {
    const LocalWallet& wallet_;
    NeutralHud& hud_;
    bool suppressed_=false;
public:
    WalletHud(NeutralHud& hud,const LocalWallet& wallet):wallet_(wallet),hud_(hud) {}
    void suppress(bool value) {
        if(value && !suppressed_) clear();
        suppressed_=value;
    }
    void clear() const {
#ifdef POKER3D_SCREEN_HUD
        hud_.remove("wallet.cash");
        hud_.remove("wallet.chips");
        hud_.remove("wallet.tickets");
#endif
    }
    void refresh(unsigned seat,std::optional<int> stack,std::optional<unsigned> tickets={},bool showTickets=false,bool settling=false) const {
        refreshBalances(wallet_.cash(seat),stack,tickets,showTickets,settling);
    }
    void refreshBalances(std::optional<int> money,std::optional<int> stack,
                         std::optional<unsigned> tickets={},bool showTickets=false,bool settling=false) const {
#ifdef POKER3D_SCREEN_HUD
        if(suppressed_) return;
        using Icon=NeutralHud::Icon;
        using Tone=NeutralHud::Tone;
        hud_.set("wallet.cash","Money "+(money?std::to_string(*money):std::string("--")),
                 HudAnchor::TopRight,-24.f,120.f,Tone::Normal,Icon::Money);
        hud_.set("wallet.chips",settling?"Chips | Playing hand":"Chips "+(stack?std::to_string(*stack):std::string("--")),
                 HudAnchor::TopRight,-24.f,168.f,Tone::Normal,Icon::Chips);
        if(showTickets)
            hud_.set("wallet.tickets","Tickets "+(!settling && tickets?std::to_string(*tickets):std::string("--")),
                     HudAnchor::TopRight,-24.f,216.f,Tone::Normal,Icon::Tickets);
        else hud_.remove("wallet.tickets");
#endif
    }
};
}
