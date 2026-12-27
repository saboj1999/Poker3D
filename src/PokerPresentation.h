#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace Poker3D::PokerPresentation {
// Clockwise, left of the dealer first; undealt stools do not consume a beat.
constexpr std::array<unsigned,4> dealPositions(int dealer,std::array<bool,4> dealt) {
    std::array<unsigned,4> positions{};
    unsigned next=0;
    const unsigned d=dealer>=0 && dealer<4?static_cast<unsigned>(dealer):3u;
    for(unsigned n=1;n<=4;++n) {
        const auto seat=(d+n)%4;
        if(dealt[seat]) positions[seat]=next++;
    }
    return positions;
}
inline std::string betLabel(bool facingBet,int amount) {
    return (facingBet?"Raise to ":"Bet ")+std::to_string(amount);
}
inline std::string callLabel(int amount,int stack) {
    if(amount<=0) return "Check";
    return std::string(amount==stack?"Call all-in ":"Call ")+std::to_string(amount);
}
// The view sees an accepted active hand before it can animate its result.
// Late snapshots (including reconnect to a completed hand) snap to the wallet.
class PayoutEdge {
    std::uint64_t hand_{};
    bool active_{},paid_{};
public:
    bool observe(std::uint64_t hand,bool inHand,bool complete) {
        if(!hand || hand<hand_) return false;
        if(hand!=hand_) {hand_=hand;active_=paid_=false;}
        if(inHand && !paid_) active_=true;
        if(!complete || !active_ || paid_) return false;
        return paid_=true;
    }
};
}
