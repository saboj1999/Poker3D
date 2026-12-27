#pragma once
#include "ActiveGamesHud.h"
#include "RouletteRound.h"
#include "PersistentGameDetails.h"

namespace Poker3D::RouletteFeedback {
struct Details {RouletteRound::ClockMs remainingMs{};unsigned pocket=RouletteRound::noPocket;PersistentGameDetails::Wagers own{};};
// Only authoritative recipient summaries participate. Returning true means
// a newly accepted net win; callers may play exactly one nonspatial UI cue.
inline bool observe(ActiveGamesHud& hud,unsigned table,std::uint64_t round,
                    RouletteRound::Phase phase,unsigned stake,RouletteRound::Award award,double now,const Details* details=nullptr) {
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
        auto line=name+(won ? "+"+chipText+" won"
            : returned ? chipText+" returned" : "No chip payout")+reward;
        if(details){
            if(const auto result=PersistentGameDetails::pocket(details->pocket);!result.empty())line+=" | "+result;
            const auto net=std::int64_t(award.chips)-stake;
            line+=" | Net "+std::string(net>0?"+":"")+std::to_string(net);
            if(auto bets=PersistentGameDetails::bets(details->own);!bets.empty())line+="\n"+bets;
        }
        hud.finish(slot,round,std::move(line),now);
        return won;
    }
    if(stake && (phase==P::Betting || phase==P::Spinning)) {
        auto line=name+(phase==P::Betting?"Bet accepted ":"Spinning ")+
            "("+std::to_string(stake)+" chips)";
        if(details){
            if(phase==P::Betting)line+=" | Closes in "+std::to_string((details->remainingMs+999)/1000)+"s";
            if(auto bets=PersistentGameDetails::bets(details->own);!bets.empty())line+="\n"+bets;
        }
        hud.live(slot,round,std::move(line));
    } else hud.live(slot,0,{});
    return false;
}
}
