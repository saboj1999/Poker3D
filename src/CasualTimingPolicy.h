#pragma once
#include <cstdint>
namespace Poker3D::CasualTiming {
// Host budgets cover normal measured render timing, not acknowledgement of
// every guest frame. No payout or game-action authority is delayed here.
inline constexpr std::int64_t cardBettingMs=15000;
inline constexpr std::int64_t blackjackRevealLeadMs=3000;
inline constexpr std::int64_t blackjackTurnMs=45000,blackjackAwayMs=30000;
inline constexpr std::int64_t readableResultMs=5000;
inline constexpr std::int64_t blackjackResultMs=blackjackRevealLeadMs+readableResultMs;
inline constexpr std::int64_t baccaratRevealLeadMs=4000;
inline constexpr std::int64_t baccaratResultMs=baccaratRevealLeadMs+readableResultMs;
inline constexpr unsigned pokerVoteReadableSeconds=3;
inline constexpr unsigned pokerResultReadableSeconds=5;
inline constexpr unsigned pokerRevealLeadSeconds(bool showdown,unsigned priorBoard) {
    if(!showdown)return 0;
    if(priorBoard>=5)return 3; // opponents turn over; stage still fences award
    if(priorBoard==4)return 5;
    if(priorBoard>=3)return 6;
    return 8; // full staged preflop runout: flop, turn, river, opponents
}
inline constexpr unsigned pokerResultSeconds(bool showdown,unsigned priorBoard) {
    return pokerRevealLeadSeconds(showdown,priorBoard)+pokerResultReadableSeconds;
}
inline constexpr unsigned pokerVoteSeconds(bool showdown,unsigned priorBoard) {
    return pokerRevealLeadSeconds(showdown,priorBoard)+pokerVoteReadableSeconds;
}
inline constexpr float pokerSoloResultSeconds=5.f,pokerSoloActionSeconds=1.25f;
}
