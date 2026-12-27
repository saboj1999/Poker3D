#pragma once
#include "RouletteRound.h"
#include <array>
#include <cstdint>
#include <string>
namespace Poker3D::RouletteOutcome {
namespace R=RouletteRound;
struct Player {
    std::uint32_t stake{},gross{};
    constexpr std::int64_t net() const {return std::int64_t(gross)-stake;}
    bool operator==(const Player&) const=default;
};
struct Last {
    std::uint64_t round{};
    std::uint8_t pocket=R::noPocket;
    std::array<Player,R::SeatCount> players{};
    bool operator==(const Last&)const=default;
};
inline constexpr bool valid(const Last& v) {
    if(v.round ? v.pocket>37 : v.pocket!=R::noPocket) return false;
    for(const auto& p:v.players) {
        if((!v.round&&(p.stake||p.gross)) || p.stake>R::MaxActions*R::chipAmounts.back() ||
            p.gross>R::chipLimit || std::uint64_t(p.gross)>std::uint64_t(p.stake)*36u) return false;
    }
    return true;
}
inline Last fromSettlement(const R::Snapshot& s,std::array<bool,R::SeatCount> eligible={true,true,true,true}) {
    Last v{};
    if(s.phase!=R::Phase::Result || !s.roundId || s.pocket>37)return v;
    v.round=s.roundId;v.pocket=s.pocket;
    for(unsigned p=0;p<eligible.size();++p)
        if(eligible[p]&&s.staked[p])v.players[p]={s.staked[p],s.awards[p].chips};
    return valid(v)?v:Last{};
}
inline std::string pocketText(unsigned pocket) {
    if(pocket>37)return "--";
    const auto number=pocket==37?std::string("00"):std::to_string(pocket);
    if(pocket==0||pocket==37)return number+" Green";
    // From the exact authored v022 RED coverage, not guessed styling.
    return number+((R::rules[46].coverage&(std::uint64_t{1}<<pocket))?" Red":" Black");
}
inline std::string amount(std::uint64_t n) {
    auto out=std::to_string(n);for(std::size_t i=out.size();i>3;) {i-=3;out.insert(i,1,',');}return out;
}
inline std::string signedNet(std::int64_t n) {
    return n>0?"+"+amount(static_cast<std::uint64_t>(n)):
        n<0?"-"+amount(static_cast<std::uint64_t>(-(n+1))+1u):"0";
}
}
