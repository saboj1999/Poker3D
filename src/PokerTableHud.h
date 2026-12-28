#pragma once
#include "NeutralHud.h"
#include "PokerNextHand.h"

namespace Poker3D {
#ifdef POKER3D_SCREEN_HUD
inline void clearPokerTableHud(NeutralHud& hud,std::string_view keyPrefix) {
    for(const char* suffix:{".pot",".turn",".actions",".views"})
        hud.remove(std::string(keyPrefix)+suffix);
}
using PokerHudItem=NeutralHud::PanelItem;
inline std::vector<PokerHudItem> nextHandControls(const NextHand::Status& state,unsigned countdown) {
    if(!state.localEligible)return {};
    using T=NeutralHud::Tone;
    std::vector<PokerHudItem> out;
    if(!state.open)out.push_back({countdown?"Review results":"Waiting to deal",{},T::Muted});
    else if(state.voted)out.push_back({"You are ready",{},T::Emphasis});
    else out.push_back({"Ready for next hand","N",T::Emphasis});
    out.push_back({std::to_string(state.ready)+"/"+std::to_string(state.eligible)+" ready",{},T::Normal});
    if(countdown)out.push_back({"Next hand in "+std::to_string(countdown)+"s",{},T::Muted});
    return out;
}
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
        if(winners.size()>32)winners="See results";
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
                                  bool hand,bool board,bool available=false,std::string idle={}) {
    using A=NeutralHud::PanelAnchor;
    const std::string key(prefix);
    if(!available){hud.remove(key+".actions");hud.remove(key+".views");return;}
    // Keep the current status/legality separate from always-available views.
    // Each panel is independently centered: no unkeyed status consumes the
    // horizontal spacing of the H/K/I keycaps.
    if(actions.empty()&&!idle.empty()) actions.push_back({std::move(idle),{},NeutralHud::Tone::Muted});
    hud.setPanel(key+".actions",{A::PokerActionRow,{},std::move(actions)});
    std::vector<PokerHudItem> utilities;
    if(hand)utilities.push_back({"Hold for hand","H",NeutralHud::Tone::Muted});
    if(board)utilities.push_back({"Hold for board","K",NeutralHud::Tone::Muted});
    utilities.push_back({"Inventory","I",NeutralHud::Tone::Muted});
    hud.setPanel(key+".views",{A::PokerUtilityRow,{},std::move(utilities)});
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
