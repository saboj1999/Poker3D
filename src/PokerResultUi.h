#pragma once
#include "PokerPhase2.h"
#include <numeric>
#include <vector>
#include <optional>
#include <string>
namespace Poker3D::PokerResultUi {
inline bool known(Card c){return c.rank>=2&&c.rank<=14&&c.suit<4;}
inline std::string rankName(std::uint32_t score) {
    constexpr std::array names{"High card","Pair","Two pair","Three of a kind","Straight","Flush","Full house","Four of a kind","Straight flush"};
    const auto category=score>>20;
    return category<names.size()&&score ? names[category] : "";
}
inline std::string streetName(Street s) {
    switch(s){case Street::Preflop:return "Pre-flop";case Street::Flop:return "Flop";case Street::Turn:return "Turn";case Street::River:return "River";case Street::Complete:return "Hand complete";default:return "Waiting";}
}
struct PublicSeat {
    int seat=-1;bool occupied{},inHand{},folded{};
    std::optional<int> committed;
    int payout{};
    std::array<Card,2> revealed{};
};
struct Context {
    Street street=Street::Idle;
    int local=-1,actor=-1,dealer=-1,pot{};
    unsigned boardCount{},countdown{};
    std::optional<int> toCall;
    std::array<Card,5> board{};
    std::array<Card,2> own{};
    std::array<PublicSeat,4> players{};
    bool showdown{};
    bool stateKnown=true;
};
struct Award {
    unsigned pot{};int player{},amount{};
    std::optional<int> net;
    bool returned{},contested{};
    Holdem::RankedCards best{};
    std::array<Card,2> hole{};
    bool uncontested{};
};
// The seated layout and snapshot availability are independent. Unknown
// context keeps the correct two-panel layout without inventing game values.
inline std::optional<Context> inventoryContext(bool seated,std::optional<Context> context) {
    if(!seated)return {};
    if(context)return context;
    Context missing;missing.stateKnown=false;return missing;
}
inline constexpr bool explorationHotbar(bool seated){return !seated;}
inline constexpr std::array<float,4> awardLineSizes{17.f,17.f,18.f,14.f};
inline std::array<std::string,4> awardLines(const Award& a) {
    return {
        (a.pot?"Pot "+std::to_string(a.pot)+" / ":"")+"Player "+std::to_string(a.player+1),
        std::string(a.returned?"Returned ":a.contested||a.uncontested?"Wins ":"Paid ")+std::to_string(a.amount),
        a.contested&&a.best.score?rankName(a.best.score):a.returned?"Uncalled return":a.uncontested?"Won uncontested":"Gross award",
        a.net?"Hand net "+std::string(*a.net>=0?"+":"")+std::to_string(*a.net):""
    };
}
inline Context project(const Phase2::Snapshot& s) {
    Context c;c.street=s.street;c.local=s.recipient;c.actor=s.actor;c.pot=s.pot;c.boardCount=std::clamp(s.boardCount,0,5);c.countdown=s.countdownSeconds;c.showdown=s.showdown;c.dealer=s.dealer>=0&&s.dealer<4?s.players[s.dealer].handStool:-1;
    for(unsigned i=0;i<c.boardCount;++i)c.board[i]=s.board[i];
    if(c.local>=0&&c.local<4&&s.players[c.local].inHand&&s.players[c.local].connected)c.own=s.ownHole;
    if(c.local>=0&&c.local==c.actor&&s.street>=Street::Preflop&&s.street<=Street::River)c.toCall=s.toCall;
    for(unsigned i=0;i<4;++i) {
        const auto& p=s.players[i];auto& t=c.players[i];t.occupied=p.connected&&p.stool>=0&&p.stool<4;t.seat=p.handStool;t.inHand=p.inHand;t.folded=p.folded;t.payout=p.payout;
        if(p.inHand&&t.seat>=0&&t.seat<4)t.committed=s.committedByStool[t.seat];
        if(c.street==Street::Complete&&c.showdown&&p.inHand&&!p.folded)t.revealed=p.revealed;
    }
    if(c.street==Street::Complete)c.pot=std::accumulate(s.committedByStool.begin(),s.committedByStool.end(),0);
    return c;
}
inline Context project(const Holdem& game) {
    Context c;c.local=0;c.street=game.street;c.actor=game.actor;c.boardCount=game.boardCount;c.showdown=game.showdown;c.dealer=game.dealer;c.own=game.players[0].hole;c.board=game.board;c.pot=game.pot();
    if(game.actor==0&&game.inHand())c.toCall=game.toCall();
    for(unsigned i=0;i<4;++i){
        const auto& p=game.players[i];auto& t=c.players[i];t.seat=i;t.occupied=true;t.inHand=known(p.hole[0])&&known(p.hole[1]);t.folded=p.folded;t.committed=p.committed;t.payout=game.payouts[i];
        if(c.showdown&&game.street==Street::Complete&&t.inHand&&!p.folded)t.revealed=p.hole;
        if(c.street==Street::Complete)c.pot+=p.committed;
    }return c;
}
inline Holdem::RankedCards visibleRank(const Context& c,const std::array<Card,2>& hole) {
    if(c.boardCount<3||c.boardCount>5)return {};
    std::array<Card,7> cards{hole[0],hole[1],c.board[0],c.board[1],c.board[2],c.board[3],c.board[4]};
    return Holdem::rankVisible(cards,c.boardCount+2);
}
// Return one row per actual pot layer and recipient when the complete public
// inputs account for the host payout. No hidden data or guessed stool mapping.
// An uncalled single-contributor layer is a return, not a winning hand.
inline std::vector<Award> awards(const Context& c) {
    if(c.street!=Street::Complete)return {};
    std::vector<Award> rows;
    const auto fallback=[&]{
        std::vector<Award> r;
        for(unsigned i=0;i<4;++i)if(c.players[i].payout>0) {
            const auto& p=c.players[i];
            r.push_back({0,int(i),p.payout,p.committed?std::optional{p.payout-*p.committed}:std::nullopt,false,false,{},{}});
        }
        return r;
    };
    if(!c.showdown) {
        // A fold/abandon finish may be an actual win or simply a return.
        // The authoritative gross award is safe; do not fabricate a rank.
        auto rows=fallback();
        const int live=std::count_if(c.players.begin(),c.players.end(),[](const auto& p){return p.inHand&&!p.folded;});
        if(live==1)for(auto& a:rows)if(c.players[a.player].inHand&&!c.players[a.player].folded)a.uncontested=true;
        return rows;
    }
    if(c.boardCount!=5)return fallback();
    std::array<int,4> caps{},paid{};std::array<Holdem::RankedCards,4> best{};
    int accounted=0;
    for(unsigned i=0;i<4;++i){
        const auto& p=c.players[i];
        if(p.inHand&&!p.committed)return fallback();
        caps[i]=p.committed.value_or(0);accounted+=caps[i];
        if(p.inHand&&!p.folded){best[i]=visibleRank(c,p.revealed);if(!best[i].score)return fallback();}
    }
    if(accounted!=c.pot)return fallback();
    std::sort(caps.begin(),caps.end());
    unsigned layer=0;int previous=0;
    // Use the evaluator's physical-stool odd-chip order only if known.
    for(int cap:caps){
        if(cap<=previous)continue;
        std::vector<int> eligible,contributors;std::uint32_t score=0;
        for(unsigned i=0;i<4;++i)if(c.players[i].committed.value_or(0)>=cap){
            contributors.push_back(i);
            if(!c.players[i].inHand||c.players[i].folded)continue;
            if(best[i].score>score){eligible.clear();score=best[i].score;}
            if(best[i].score==score)eligible.push_back(i);
        }
        const int amount=(cap-previous)*static_cast<int>(contributors.size());
        ++layer;const bool returned=contributors.size()==1||eligible.empty();
        if(returned)eligible=contributors;
        if(eligible.empty())return fallback();
        const int share=amount/static_cast<int>(eligible.size());
        int odd=amount%static_cast<int>(eligible.size());
        if(odd){
            if(c.dealer<0||c.dealer>=4)return fallback();
            std::sort(eligible.begin(),eligible.end(),[&](int a,int b){
                const auto distance=[&](int i){return (c.players[i].seat-c.dealer+3)%4;};
                return distance(a)<distance(b);
            });
        }
        for(int i:eligible) {
            const auto& p=c.players[i];
            const int value=share+(odd>0?1:0);
            if(odd>0)--odd;
            paid[i]+=value;
            rows.push_back({layer,i,value,p.committed?std::optional{p.payout-*p.committed}:std::nullopt,returned,!returned,returned?Holdem::RankedCards{}:best[i],returned?std::array<Card,2>{}:p.revealed});
        }
        previous=cap;
    }
    for(unsigned i=0;i<4;++i)if(paid[i]!=c.players[i].payout)return fallback();
    return rows;
}
}
