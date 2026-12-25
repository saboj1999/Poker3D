#pragma once

#include "RouletteBettingPreview.h"
#include "RouletteRound.h"

namespace Poker3D::RouletteWinner {
inline std::string_view label(unsigned pocket) {
    const auto index=pocket<=37u ? pocket : RouletteRound::noPocket;
    if(index==RouletteRound::noPocket) return {};
    const auto single=std::uint64_t{1}<<index;
    for(unsigned i=0;i<RouletteRound::rules.size();++i) {
        const auto rule=RouletteRound::rules[i];
        if(rule.netOdds==35 && rule.coverage==single) return RoulettePreview::zones[i].label;
    }
    return {};
}
inline constexpr unsigned noZone=static_cast<unsigned>(RouletteRound::rules.size());
inline unsigned zoneFor(RouletteRound::Phase phase,unsigned pocket) {
    if(phase!=RouletteRound::Phase::Result || pocket>37u) return noZone;
    const auto single=std::uint64_t{1}<<pocket;
    for(unsigned i=0;i<RouletteRound::rules.size();++i) {
        const auto rule=RouletteRound::rules[i];
        if(rule.netOdds==35 && rule.coverage==single) return i;
    }
    return noZone;
}
inline std::array<glm::vec2,4> edge(const RoulettePreview::Zone& zone,unsigned i) {
    const auto a=zone.polygon[i]-zone.center,b=zone.polygon[(i+1)%zone.count]-zone.center;
    const auto scale=[&](glm::vec2 p,float fraction){return zone.center+p*fraction;};
    // Inset the complete ring so adjacent numbers remain untouched and
    // the central printing/physical chips aren't covered.
    return {scale(a,.965f),scale(b,.965f),scale(b,.825f),scale(a,.825f)};
}
}
