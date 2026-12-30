
#pragma once
#include "ActiveGamesHud.h"
#include "CasinoTableWire.h"
#include "PokerPhase2.h"
namespace Poker3D::CardGameHud {
namespace CW=CasinoTableWire;
struct Memory {
    std::uint64_t round{};
    std::string cards;
    std::optional<int> dealtStool;
    void update(std::uint64_t id) {if(round!=id){round=id;cards.clear();dealtStool.reset();}}
};
inline std::string label(unsigned rank,unsigned suit) {
    if(rank<2 || rank>14 || suit>=4) return {};
    const char ranks[]="23456789TJQKA",suits[]="CDHS";
    return {ranks[rank-2],suits[suit]};
}
inline std::string wireCards(const CW::Cards& cards) {
    std::string s;
    for(unsigned i=0;i<cards.size && i<cards.value.size();++i) {
        const unsigned c=cards.value[i];
        if(c && c<=52) s+=' '+label((c-1)%13+2,(c-1)/13);
    }
    return s;
}
inline std::string returned(std::int64_t coins) {
    return coins>0?std::to_string(coins)+" chips returned":"No payout";
}
inline std::string net(std::int64_t paid,std::int64_t stake) {
    const auto delta=paid-stake;return std::string("Net ")+(delta>0?"+":"")+std::to_string(delta);
}
inline std::string timing(const char* label,unsigned seconds) {
    return seconds?" | "+std::string(label)+" "+std::to_string(seconds)+"s":"";
}
inline void poker(ActiveGamesHud& hud,ActiveGamesHud::Slot slot,const std::string& title,
                  const Phase2::Snapshot& s,int self,Memory& cache,double now,const std::array<std::string,4>* names=nullptr) {
    cache.update(s.handId);
    if(s.recipient!=self || !Phase2::validPeer(self)) {
        cache={};
        // A mixed-table result may already have been delivered before a
        // standing human's participant index is reclaimed for another guest.
        // Keep that confirmed receipt through its normal display dwell.
        if(names&&self<0&&s.street==Street::Complete&&hud.entries[slot].resultId==s.handId)hud.live(slot,0,{});
        else hud.clear(slot);
        return;
    }
    if(!s.players[self].inHand || !s.players[self].connected) {
        cache.cards.clear();cache.dealtStool.reset();hud.live(slot,0,{});return;
    }
    const auto& player=s.players[self];
    // Only cache the authenticated recipient's dealt stool while a live
    // hand is active. The host reserves it until completion even if standing.
    // At completion, physical stools may differ; never infer a new mapping.
    if(s.street>=Street::Preflop && s.street<=Street::River && Phase2::validPeer(player.handStool))
        cache.dealtStool=player.handStool;
    if(Phase2::validPeer(player.handStool))cache.dealtStool=player.handStool;
    const std::optional<int> committed=cache.dealtStool?
        std::optional<int>{s.committedByStool[*cache.dealtStool]}:std::nullopt;
    const auto card=[](Card c){return label(c.rank,c.suit);};
    if(player.folded) cache.cards.clear();
    else if(s.ownHole[0].rank && s.ownHole[1].rank) cache.cards=card(s.ownHole[0])+" "+card(s.ownHole[1]);
    if(s.street==Street::Complete) {
        std::string result=title+returned(player.payout)+(committed?" | "+net(player.payout,*committed):"");
        if(!cache.cards.empty())result+="\nYou "+cache.cards;
        if(s.boardCount>0){result+="\nBoard";for(int i=0;i<s.boardCount&&i<5;++i)if(auto c=card(s.board[i]);!c.empty())result+=" "+c;}
        hud.finish(slot,s.handId,std::move(result),now);return;
    }
    constexpr std::array streets{"Waiting","Pre-flop","Flop","Turn","River","Complete"};
    if(s.street<Street::Preflop || s.street>Street::River) {hud.live(slot,0,{});return;}
    std::string line=title+streets[static_cast<unsigned>(s.street)]+" | Pot "+std::to_string(s.pot);
    if(player.folded) line+=" | Folded";
    else if(s.actor==self) {
        line+=" | Action: You";if(s.toCall>0)line+=" | Call "+std::to_string(s.toCall);
    } else if(Phase2::validPeer(s.actor))line+=" | Action: "+(names?(*names)[s.actor]:"Player "+std::to_string(s.actor+1));
    if(committed)line+=" | Stake "+std::to_string(*committed);
    const auto who=[&](int p){return p==self?std::string("You"):names?(*names)[p]:"P"+std::to_string(p+1);};
    if(Phase2::validPeer(s.smallBlind)&&Phase2::validPeer(s.bigBlind))
        line+="\nSB "+who(s.smallBlind)+" | BB "+who(s.bigBlind);
    if(Phase2::validPeer(s.dealer))line+=" | D "+who(s.dealer);
    if(!cache.cards.empty()) line+="\nYou "+cache.cards;
    if(s.boardCount>0) {
        line+="\nBoard";
        for(int i=0;i<s.boardCount && i<5;++i) if(auto c=card(s.board[i]);!c.empty()) line+=" "+c;
    }
    hud.live(slot,s.handId,std::move(line));
}
inline void casino(ActiveGamesHud& hud,ActiveGamesHud::Slot slot,const std::string& title,
                   const CW::State& s,unsigned self,Memory& cache,double now) {
    cache.update(s.round);
    if(s.recipient!=self || self>=Net::capacity) {cache={};hud.clear(slot);return;}
    std::uint64_t stakes=0,paid=0;
    for(unsigned i=0;i<s.ownStakes.size();++i) {stakes+=s.ownStakes[i];paid+=s.ownReturns[i];}
    if(!stakes) {cache.cards.clear();hud.live(slot,0,{});return;}
    const bool blackjack=s.key.game==CW::Game::Blackjack;
    const unsigned seconds=(unsigned(s.ms)+999u)/1000u;
    if(blackjack) {
        // While away the existing protocol no longer connects a public
        // chair row to this account. Preserve only the last confirmed own row.
        if(s.ownSeat) if(const auto chair=CW::chairFor(s,self);chair && *chair<s.blackjack.size()) {
            auto first=wireCards(s.blackjack[*chair][0]),second=wireCards(s.blackjack[*chair][1]);
            if(!first.empty()) cache.cards="You"+first+(second.empty()?"":" /"+second);
        }
    }
    std::string line=title;
    if(s.phase==CW::Phase::Resolved) {
        if(!blackjack && s.baccarat[0].size>=2 && s.baccarat[1].size>=2) {
            const auto score=[](const CW::Cards& row) {
                unsigned total=0;
                for(unsigned i=0;i<row.size && i<row.value.size();++i) {
                    const unsigned c=row.value[i];
                    if(!c || c>52) continue;
                    const unsigned r=(c-1)%13+2;
                    total+=r==14?1:r>=10?0:r;
                }
                return total%10;
            };
            const auto player=score(s.baccarat[0]),banker=score(s.baccarat[1]);
            const auto winner=player>banker?0u:banker>player?1u:2u;
            constexpr std::array names{"Player wins","Banker wins","Tie"};
            line+=names[winner];line+=" | ";
            // A terminal draw and a posted wallet credit are different events.
            // Player/Banker stakes push on a tie.
            const bool eligible=s.ownStakes[winner] || (winner==2 && (s.ownStakes[0] || s.ownStakes[1]));
            line+=!paid && eligible?"Payout pending":returned(static_cast<std::int64_t>(paid));
        } else line+=returned(static_cast<std::int64_t>(paid));
    }
    else if(s.phase==CW::Phase::Betting) line+="Bet "+std::to_string(stakes)+" accepted"+timing("Closes in",seconds);
    else if(s.phase==CW::Phase::Playing && blackjack) {
        if(s.turnSlot==self && s.turn) line+="Your turn"+timing("Auto-stand in",seconds);
        else if(s.turnSlot==CW::npcOccupant) line+="NPC turn";
        else if(s.turnSlot==CW::noTurn) line+=s.ms?"Table away turn"+timing("Auto-stand in",seconds):"Dealing cards";
        else line+="Action: Player "+std::to_string(s.turnSlot+1)+timing("Auto-stand in",seconds);
    } else line+="Bet "+std::to_string(stakes)+" accepted";
    if(blackjack && s.phase==CW::Phase::Playing)line+=" | Stake "+std::to_string(stakes);
    if(blackjack) {
        if(!cache.cards.empty()) line+="\n"+std::string(s.ownSeat?"":"Last confirmed: ")+cache.cards;
        if(s.dealerUp && s.dealerUp<=52) {
            const unsigned c=s.dealerUp-1;
            line+="\nDealer "+label(c%13+2,c/13);
            line+=s.phase==CW::Phase::Resolved?wireCards(s.revealedDealerTail):" + ?";
        }
    } else {
        constexpr std::array names{"Player","Banker","Tie"};
        line+='\n';
        bool first=true;
        for(unsigned i=0;i<names.size();++i) if(s.ownStakes[i]) {
            if(!first) line+=" | ";
            line+=std::string(names[i])+" "+std::to_string(s.ownStakes[i]);first=false;
        }
    }
    if(s.phase==CW::Phase::Resolved) {
        // Pending wallet credit lives until actually posted; only then
        // starts the full ten-second terminal result display.
        if(!blackjack && line.find("Payout pending")!=std::string::npos) {
            hud.live(slot,s.round,std::move(line));return;
        }
        line+=" | "+net(static_cast<std::int64_t>(paid),static_cast<std::int64_t>(stakes));
        hud.finish(slot,s.round,std::move(line),now);
    }
    else hud.live(slot,s.round,std::move(line));
}
}

