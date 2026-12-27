#pragma once
#include "NeutralHud.h"

namespace Poker3D {
#ifdef POKER3D_SCREEN_HUD
inline void clearPokerTableHud(NeutralHud& hud,std::string_view keyPrefix) {
    for(const char* suffix:{".pot",".turn",".actions",".views"})
        hud.remove(std::string(keyPrefix)+suffix);
}
using PokerHudItem=NeutralHud::PanelItem;
// Display data comes from the currently occupied table. Membership remains
// independent so leaving your seat can still show the existing urgent notice.
inline void setPokerTableStatus(NeutralHud& hud,std::string_view prefix,bool seated,bool complete,
                               std::string street,int pot,std::string turn,bool localTurn,
                               std::string winners={}) {
    const std::string key(prefix);
    if(!seated){clearPokerTableHud(hud,key);return;}
    using T=NeutralHud::Tone;
    if(complete){
        if(winners.empty())winners="No payout";
        hud.setPanel(key+".pot",{NeutralHud::PanelAnchor::TopLeft,"HAND COMPLETE",
            {{std::move(winners),{},T::Emphasis,1.75f},{"Paid "+std::to_string(pot)+" chips",{},T::Normal,1.f}},316.f,true});
    }else{
        for(auto& c:street)if(c>='a' && c<='z')c-=32;
        hud.setPanel(key+".pot",{NeutralHud::PanelAnchor::TopLeft,street.empty()?"POKER":"POKER / "+street,
            {{"Pot "+std::to_string(pot),{},T::Normal,1.75f},{std::move(turn),{},localTurn?T::Emphasis:T::Muted,1.f}},
            316.f,true});
    }
}
inline void setPokerTableControls(NeutralHud& hud,std::string_view prefix,std::vector<PokerHudItem> actions,
                                  bool hand,bool board) {
    using A=NeutralHud::PanelAnchor;
    const std::string key(prefix);
    hud.setPanel(key+".actions",{A::BottomCenter,{},std::move(actions)});
    std::vector<PokerHudItem> views;
    if(hand)views.push_back({"Hold to view hand","H",NeutralHud::Tone::Muted});
    if(board)views.push_back({"Hold to view board","K",NeutralHud::Tone::Muted});
    hud.setPanel(key+".views",{A::BottomRight,{},std::move(views)});
}
inline void setPokerLeave(NeutralHud& hud,bool visible,bool queued) {
    if(!visible) {hud.remove("room.poker-leave"); return;}
    hud.setPanel("room.poker-leave",{NeutralHud::PanelAnchor::TopCenter,{},
        {{queued?"Leaving after hand / Cancel":"Leave after hand","L",
            queued?NeutralHud::Tone::Emphasis:NeutralHud::Tone::Muted}},260.f});
}
inline void setPokerCountdown(NeutralHud& hud,std::string label) {
    if(label.empty()) hud.remove("room.poker-countdown");
    else hud.setPanel("room.poker-countdown",{NeutralHud::PanelAnchor::TopCenter,{},{{std::move(label),{},NeutralHud::Tone::Emphasis,1.12f}},372.f});
}
#endif
}
