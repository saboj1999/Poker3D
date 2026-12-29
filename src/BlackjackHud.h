#pragma once
#include "Blackjack.h"
#include "BlackjackStake.h"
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
// The visible card name is explicit without relying on a suit-letter legend.
inline std::string dealerUp(Card c) {
    constexpr const char* ranks[]{"2","3","4","5","6","7","8","9","10","Jack","Queen","King","Ace"};
    constexpr const char* suits[]{"clubs","diamonds","hearts","spades"};
    if(c.rank<2 || c.rank>14 || c.suit>=4)return "Dealer: hidden";
    return std::string("Dealer up: ")+ranks[c.rank-2]+" of "+suits[c.suit];
}
inline std::string dealerResult(int total,unsigned count) {
    if(total==21 && count==2)return "Dealer blackjack (21)";
    return "Dealer "+std::to_string(total)+(total>21?" | Bust":"");
}
inline std::string outcome(std::int64_t stake,std::int64_t returned,int total,bool resolved) {
    if(!resolved || stake<=0) return {};
    if(total>21) return "Bust";
    if(returned>stake && returned*2==stake*5) return "Blackjack";
    if(returned>stake) return "Won";
    return returned==stake?"Push":"Lost";
}
inline std::string settlement(std::int64_t stake,std::int64_t returned,bool split=false) {
    const auto net=returned-stake;
    const auto lead=net>0?"Won ":net<0?"Lost ":"Push";
    if(!net) return std::string(split?"Net 0":lead)+" | "+std::to_string(returned)+" returned";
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
inline void stakeControls(std::vector<NeutralHud::PanelItem>& into,int amount,int cap,std::string key,bool deal){
    into.push_back(line((deal?"Deal | Bet ":"Bet ")+std::to_string(amount),std::move(key),NeutralHud::Tone::Emphasis));
    if(cap>=BlackjackStake::defaultBet){into.push_back(line("Chip value","Up/Dn",NeutralHud::Tone::Muted));into.push_back(line("Highest preset","End",NeutralHud::Tone::Muted));}
}
inline void seatControls(std::vector<NeutralHud::PanelItem>& into,bool engaged,bool yourCards,bool dealerCards) {
    into.push_back(line(engaged?"Seat view":"Focus","B",NeutralHud::Tone::Muted));
    if(yourCards)into.push_back(line("Hold hand","J",NeutralHud::Tone::Muted));
    if(dealerCards)into.push_back(line("Hold dealer","K",NeutralHud::Tone::Muted));
    into.push_back(line("Inventory","I",NeutralHud::Tone::Muted));
    into.push_back(line("Leave seat","E",NeutralHud::Tone::Muted));
}
inline NeutralHud::Panel status(std::vector<NeutralHud::PanelItem> items) {
    return {NeutralHud::PanelAnchor::TopLeft,"BLACKJACK",std::move(items),276.f,true,true,true};
}
inline NeutralHud::Panel controls(std::vector<NeutralHud::PanelItem> items) {
    return {NeutralHud::PanelAnchor::PokerActionRow,{},std::move(items),172.f,false,false,true};
}
inline NeutralHud::Panel utilities(std::vector<NeutralHud::PanelItem> items) {
    return {NeutralHud::PanelAnchor::PokerUtilityRow,{},std::move(items),172.f,false,false,true};
}
#endif
}
