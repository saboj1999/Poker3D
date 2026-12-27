#pragma once
#include "Blackjack.h"
#ifdef POKER3D_SCREEN_HUD
#include "NeutralHud.h"
#endif
#include <array>
#include <cstdint>
#include <string>

namespace Poker3D::BlackjackHud {
inline std::string cardLabel(Card c) {
    constexpr char ranks[]="23456789TJQKA",suits[]="CDHS";
    if(c.rank<2 || c.rank>14 || c.suit>=4) return "?";
    return (c.rank==10?std::string("10"):std::string(1,ranks[c.rank-2]))+suits[c.suit];
}
inline std::string outcome(std::int64_t stake,std::int64_t returned,int total,bool resolved) {
    if(!resolved || stake<=0) return {};
    if(total>21) return "Bust";
    if(returned>stake) return "Won";
    return returned==stake?"Push":"Lost";
}
inline std::string settlement(std::int64_t stake,std::int64_t returned) {
    const auto net=returned-stake;
    const auto lead=net>0?"Won ":net<0?"Lost ":"Push";
    if(!net) return std::string(lead)+" | "+std::to_string(returned)+" returned";
    return lead+std::to_string(net>0?net:-net)+" | "+std::to_string(returned)+" returned";
}
#ifdef POKER3D_SCREEN_HUD
inline auto line(std::string label,std::string key={},NeutralHud::Tone tone=NeutralHud::Tone::Normal,float scale=1.f) {
    return NeutralHud::PanelItem{std::move(label),std::move(key),tone,scale};
}
inline void actions(std::vector<NeutralHud::PanelItem>& into,unsigned legal) {
    constexpr std::array names{"Hit","Stand","Double","Split"};
    constexpr std::array keys{"H","S","D","P"};
    for(unsigned j=0;j<names.size();++j)if(legal&(1u<<j))
        into.push_back(line(names[j],keys[j],j==1?NeutralHud::Tone::Emphasis:NeutralHud::Tone::Normal));
}
inline void seatControls(std::vector<NeutralHud::PanelItem>& into,bool engaged) {
    into.push_back(line(engaged?"Seat view":"Focus","B",NeutralHud::Tone::Muted));
    into.push_back(line("Your cards","J",NeutralHud::Tone::Muted));
    into.push_back(line("Dealer cards","K",NeutralHud::Tone::Muted));
    into.push_back(line("Inventory","I",NeutralHud::Tone::Muted));
    into.push_back(line("Stand up","E",NeutralHud::Tone::Muted));
}
inline NeutralHud::Panel status(std::vector<NeutralHud::PanelItem> items) {
    return {NeutralHud::PanelAnchor::TopLeft,"BLACKJACK",std::move(items),276.f,true};
}
inline NeutralHud::Panel controls(std::vector<NeutralHud::PanelItem> items) {
    return {NeutralHud::PanelAnchor::BottomCenter,{},std::move(items),172.f};
}
#endif
}
