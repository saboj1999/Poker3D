#pragma once
#include "RouletteRound.h"
#include "RouletteOutcome.h"
#include <algorithm>
#include <array>
#include <string>

namespace Poker3D::RouletteHistory {
inline constexpr std::size_t limit=8;
using Pockets=std::array<std::uint8_t,limit>;
inline constexpr auto empty=[] {
    Pockets p{};
    p.fill(RouletteRound::noPocket);
    return p;
}();
inline bool valid(const Pockets& pockets) noexcept {
    bool ended=false;
    for(auto p:pockets) {
        if(p==RouletteRound::noPocket) ended=true;
        else if(ended || p>37) return false;
    }
    return true;
}
inline std::string label(std::uint8_t p) {
    if(p<=36) return std::to_string(p);
    return p==37?"00":"";
}
class History {
    Pockets newest_=empty;
    std::uint64_t lastRound_{};
    RouletteOutcome::Last outcome_{};
public:
    const Pockets& pockets() const noexcept { return newest_; }
    const RouletteOutcome::Last& outcome() const noexcept {return outcome_;}
    void forgetPeer(unsigned peer) noexcept {
        if(peer<outcome_.players.size())outcome_.players[peer]={};
    }
    bool append(const RouletteRound::Snapshot& result,
                std::array<bool,RouletteRound::SeatCount> eligible={true,true,true,true}) noexcept {
        if(result.phase!=RouletteRound::Phase::Result || result.roundId<=lastRound_ || result.pocket>37)
            return false;
        const auto settled=RouletteOutcome::fromSettlement(result,eligible);
        if(!settled.round)return false;
        outcome_=settled;
        std::move_backward(newest_.begin(),newest_.end()-1,newest_.end());
        newest_[0]=result.pocket;
        lastRound_=result.roundId;
        return true;
    }
};
}
