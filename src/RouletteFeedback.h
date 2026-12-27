#pragma once
#include "ActiveGamesHud.h"
#include "RouletteRound.h"

namespace Poker3D::RouletteFeedback {
// Only authoritative recipient summaries participate. Returning true means
// a newly accepted net win; callers may play exactly one nonspatial UI cue.
inline bool observe(ActiveGamesHud& hud,unsigned table,std::uint64_t round,
                    RouletteRound::Phase phase,unsigned stake,RouletteRound::Award award,double now) {
    if(table>=2) return false;
    const auto slot=table==0 ? ActiveGamesHud::Roulette1 : ActiveGamesHud::Roulette2;
    const auto name="Roulette "+std::to_string(table+1)+": ";
    using P=RouletteRound::Phase;
    if(stake && phase==P::Result) {
        if(round==0 || round<=hud.entries[slot].resultId) return false;
        const bool won=award.chips>stake;
        const auto reward=award.tickets ? " / +"+std::to_string(award.tickets)+
            (award.tickets==1?" ticket":" tickets") : std::string{};
        const auto returned=won ? award.chips-stake : award.chips;
        const auto chipText=std::to_string(returned)+(returned==1?" chip":" chips");
        hud.finish(slot,round,name+(won ? "+"+chipText+" won"
            : returned ? chipText+" returned" : "No chip payout")+reward,now);
        return won;
    }
    if(stake && (phase==P::Betting || phase==P::Spinning)) {
        hud.live(slot,round,name+(phase==P::Betting?"Bet accepted ":"Spinning ")+
            "("+std::to_string(stake)+" chips)");
    } else hud.live(slot,0,{});
    return false;
}
}
