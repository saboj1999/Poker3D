#pragma once
#include "CasinoTableIntentGate.h"
#include "PokerWire.h"
#include <optional>
#include <type_traits>

namespace Poker3D::CasinoTableWire {
using namespace Poker3D::CasinoTable; // These are the host's same key/epoch/sequence types.
static_assert(roomCapacity==Net::capacity);
inline constexpr auto intentMsg=static_cast<Net::Msg>(25), stateMsg=static_cast<Net::Msg>(26);
inline constexpr std::size_t transportLimit=512;
enum class Action : std::uint8_t { Claim=1, Leave, Bet, Clear, Hit, StandHand, Double, Split };
enum class BetChoice : std::uint8_t { Player=0, Banker=1, Tie=2 }; // Map explicitly from native Baccarat::Choice.
enum class Phase : std::uint8_t { Waiting=0, Betting, Playing, Resolved };
using CardCode=std::uint8_t; // 0 absent; 1..52 = 1+suit*13+(rank-2), with Ace=14.
inline constexpr std::uint8_t noTurn=Net::capacity, maxChairs=8, noActiveHand=2, blackjackLegalBits=15;
struct Intent {
    Stamp stamp{};
    Action action{};
    Serial turn{};
    std::uint8_t choiceOrChair{};
    std::uint16_t chips{};
    friend bool operator==(const Intent& a,const Intent& b) {
        return a.stamp.key==b.stamp.key && a.stamp.round==b.stamp.round &&
               a.stamp.seat==b.stamp.seat && a.stamp.sequence==b.stamp.sequence &&
               a.action==b.action && a.turn==b.turn && a.choiceOrChair==b.choiceOrChair && a.chips==b.chips;
    }
};
struct Cards {
    std::uint8_t size{};
    std::array<CardCode,12> value{};
    friend bool operator==(const Cards&,const Cards&)=default;
};
inline constexpr std::uint8_t npcOccupant=noTurn+1;
inline constexpr Key npcBaccaratKey{Game::Baccarat,1};
inline constexpr unsigned npcBaccaratChair=2;
inline constexpr Key npcBlackjackKey{Game::Blackjack,1};
inline constexpr unsigned npcBlackjackChair=2;
struct State {
    Key key{};
    Serial round{},revision{};
    std::uint8_t recipient{};
    Phase phase{};
    SeatToken ownSeat{}; // peerGeneration distributed privately; seatGeneration=0 while standing
    std::uint8_t turnSlot=noTurn;
    Serial turn{}; // private to recipient if turnSlot==recipient
    std::uint8_t legalMask{}; // Hit=1, StandHand=2, Double=4, Split=8, private
    std::uint8_t activeHand=noActiveHand; // only for the current decision-maker
    std::uint16_t ms{};
    std::array<std::uint32_t,3> ownStakes{},ownReturns{}; // Baccarat: wire BetChoice order; blackjack: split hand order.
    std::array<Cards,2> baccarat{}; // Player, Banker
    CardCode dealerUp{};
    Cards revealedDealerTail{}; // Prior to Resolved this MUST be empty; do not copy the private hand here.
    std::array<std::array<Cards,2>,Net::capacity> blackjack{}; // public player cards
    std::array<std::uint8_t,maxChairs> occupant=[] {
        std::array<std::uint8_t,maxChairs> a{};
        a.fill(noTurn);
        return a;
    }(); // physical chair index -> authenticated slot, noTurn means vacant
    friend bool operator==(const State&,const State&)=default;
};
inline constexpr std::optional<std::uint8_t> chairFor(const State& x,unsigned slot) {
    if(slot>=Net::capacity) return {};
    for(std::uint8_t i=0;i<maxChairs;++i) if(x.occupant[i]==slot) return i;
    return {};
}
inline constexpr bool hasBaccaratPatron(const State& s) {
    return s.key==npcBaccaratKey&&s.occupant[npcBaccaratChair]==npcOccupant;
}
inline constexpr bool hasBlackjackPatron(const State& s) {
    return s.key==npcBlackjackKey&&s.occupant[npcBlackjackChair]==npcOccupant;
}
inline constexpr bool hasCardPatron(const State& s){return hasBaccaratPatron(s)||hasBlackjackPatron(s);}
inline constexpr bool isMove(Action a) { return a>=Action::Hit && a<=Action::Split; }
inline constexpr bool valid(const Intent& x) {
    const auto& s=x.stamp;
    if(!s.key.valid() || !s.round || !s.seat.peerGeneration || !s.sequence) return false;
    if(x.action==Action::Claim)
        return !s.seat.seatGeneration && !x.turn && !x.chips && x.choiceOrChair<maxChairs;
    if(!s.seat) return false;
    if(isMove(x.action))
        return s.key.game==Game::Blackjack && x.turn && !x.chips && !x.choiceOrChair;
    if(x.turn) return false;
    switch(x.action) {
    case Action::Leave: return !x.chips && !x.choiceOrChair;
    case Action::Clear: return s.key.game==Game::Baccarat && !x.chips && !x.choiceOrChair;
    case Action::Bet: return x.chips && (s.key.game==Game::Baccarat ? x.choiceOrChair<=2 : x.choiceOrChair==0);
    default:return false;
    }
}
inline constexpr bool valid(const Cards& x,unsigned cap=12) {
    if(x.size>cap || x.size>x.value.size()) return false;
    for(std::size_t i=0;i<x.value.size();++i)
        if(i<x.size ? (x.value[i]==0 || x.value[i]>52) : x.value[i]!=0) return false;
    return true;
}
inline constexpr bool valid(const State& x) {
    if(!x.key.valid() || !x.round || !x.revision || x.recipient>=Net::capacity ||
       x.phase>Phase::Resolved || !x.ownSeat.peerGeneration ||
       x.turnSlot>npcOccupant || x.legalMask>blackjackLegalBits || x.dealerUp>52 ||
       !valid(x.revealedDealerTail,11) || !valid(x.baccarat[0],3) || !valid(x.baccarat[1],3))
        return false;
    if(x.turnSlot!=noTurn && (x.phase!=Phase::Playing || x.key.game!=Game::Blackjack)) return false;
    std::array<bool,Net::capacity> found{};
    for(unsigned chair=0;chair<x.occupant.size();++chair) {
        const auto slot=x.occupant[chair];
        if(slot==npcOccupant) {
            if(!((x.key==npcBaccaratKey&&chair==npcBaccaratChair)||(x.key==npcBlackjackKey&&chair==npcBlackjackChair)))return false;
            continue;
        }
        if(slot==noTurn) continue;
        if(slot>=found.size() || found[slot]) return false;
        found[slot]=true;
    }
    if(bool(x.ownSeat.seatGeneration)!=found[x.recipient] ||
       (x.turnSlot==npcOccupant ? !hasBlackjackPatron(x) : (x.turnSlot!=noTurn && !found[x.turnSlot]))) return false;
    const bool ownTurn=x.turnSlot==x.recipient;
    if(ownTurn ? (!x.turn || !x.ownSeat || !x.legalMask || x.activeHand>=noActiveHand) : bool(x.turn || x.legalMask || x.activeHand!=noActiveHand)) return false;
    if(x.revealedDealerTail.size && (x.phase!=Phase::Resolved || !x.dealerUp)) return false;
    if(x.dealerUp && x.phase<Phase::Playing) return false;
    for(auto hand:x.blackjack) for(const auto& cards:hand)
        if(!valid(cards) || (cards.size && (x.key.game!=Game::Blackjack || x.phase<Phase::Playing))) return false;
    if(x.key.game==Game::Baccarat) {
        if(x.dealerUp || x.revealedDealerTail.size) return false;
        if((x.baccarat[0].size || x.baccarat[1].size) && x.phase!=Phase::Resolved) return false;
    } else if(x.baccarat[0].size || x.baccarat[1].size || x.ownStakes[2] || x.ownReturns[2]) return false;
    return true;
}
namespace Detail {
template<class U> inline void put(std::string& s,U x) {
    static_assert(std::is_unsigned_v<U>);
    for(unsigned i=0;i<sizeof(U);++i) s.push_back(static_cast<char>((x>>(i*8))&255u));
}
template<class U> inline bool take(std::string_view& s,U& x) {
    static_assert(std::is_unsigned_v<U>);
    if(s.size()<sizeof(U)) return false;
    std::uint64_t v=0;
    for(unsigned i=0;i<sizeof(U);++i) v|=std::uint64_t(static_cast<std::uint8_t>(s[i]))<<(8*i);
    x=static_cast<U>(v);s.remove_prefix(sizeof(U));return true;
}
inline void key(std::string& s,Key x) {put(s,static_cast<std::uint8_t>(x.game));put(s,x.table);}
inline bool key(std::string_view& s,Key& x) {
    std::uint8_t game{};
    if(!take(s,game) || !take(s,x.table)) return false;
    x.game=static_cast<Game>(game);return x.valid();
}
inline void cards(std::string& s,const Cards& c) {
    put(s,c.size);
    for(unsigned i=0;i<c.size;++i) put(s,c.value[i]);
}
inline bool cards(std::string_view& s,Cards& c,unsigned cap=12) {
    if(!take(s,c.size) || c.size>cap || c.size>c.value.size() || s.size()<c.size) return false;
    for(unsigned i=0;i<c.size;++i) if(!take(s,c.value[i]) || !c.value[i] || c.value[i]>52) return false;
    return true;
}
}
inline constexpr std::size_t intentBytes=5+3+4*8+1+8+1+2;
inline constexpr std::size_t stateMaxBytes=5+3+4*8+1+1+1+8+1+1+2+6*4+2*(1+3)+1+(1+11)+Net::capacity*2*(1+12)+maxChairs;
static_assert(intentBytes<=transportLimit && stateMaxBytes<=transportLimit);
inline std::string encodeIntent(const Intent& x) {
    if(!valid(x)) return {};
    using namespace Detail;
    auto s=Net::begin(intentMsg);
    key(s,x.stamp.key);put(s,x.stamp.round);put(s,x.stamp.seat.peerGeneration);put(s,x.stamp.seat.seatGeneration);
    put(s,x.stamp.sequence);put(s,static_cast<std::uint8_t>(x.action));put(s,x.turn);put(s,x.choiceOrChair);put(s,x.chips);
    return s;
}
inline std::optional<Intent> decodeIntent(std::string_view s) {
    if(s.size()!=intentBytes || !Net::type(s,intentMsg)) return {};
    using namespace Detail;
    Intent x; std::uint8_t a{};
    if(!key(s,x.stamp.key) || !take(s,x.stamp.round) || !take(s,x.stamp.seat.peerGeneration) ||
       !take(s,x.stamp.seat.seatGeneration) || !take(s,x.stamp.sequence) || !take(s,a) ||
       !take(s,x.turn) || !take(s,x.choiceOrChair) || !take(s,x.chips) || !s.empty()) return {};
    x.action=static_cast<Action>(a);
    return valid(x)?std::optional{x}:std::nullopt;
}
inline std::string encodeState(const State& x) {
    if(!valid(x)) return {};
    using namespace Detail;
    auto s=Net::begin(stateMsg);
    key(s,x.key);put(s,x.round);put(s,x.revision);put(s,x.ownSeat.peerGeneration);put(s,x.ownSeat.seatGeneration);
    put(s,x.recipient);put(s,static_cast<std::uint8_t>(x.phase));put(s,x.turnSlot);put(s,x.turn);put(s,x.legalMask);put(s,x.activeHand);put(s,x.ms);
    for(auto w:x.ownStakes) put(s,w);
    for(auto w:x.ownReturns) put(s,w);
    for(const auto& c:x.baccarat) cards(s,c);
    put(s,x.dealerUp);cards(s,x.revealedDealerTail);
    for(const auto& pocket:x.blackjack) for(const auto& c:pocket) cards(s,c);
    for(auto slot:x.occupant) put(s,slot);
    return s;
}
inline std::optional<State> decodeState(std::string_view s) {
    if(s.size()>stateMaxBytes || !Net::type(s,stateMsg)) return {};
    using namespace Detail;
    State x; std::uint8_t phase{};
    if(!key(s,x.key) || !take(s,x.round) || !take(s,x.revision) || !take(s,x.ownSeat.peerGeneration) ||
       !take(s,x.ownSeat.seatGeneration) || !take(s,x.recipient) || !take(s,phase) ||
       !take(s,x.turnSlot) || !take(s,x.turn) || !take(s,x.legalMask) || !take(s,x.activeHand) || !take(s,x.ms)) return {};
    x.phase=static_cast<Phase>(phase);
    for(auto& w:x.ownStakes) if(!take(s,w)) return {};
    for(auto& w:x.ownReturns) if(!take(s,w)) return {};
    for(auto& c:x.baccarat) if(!cards(s,c,3)) return {};
    if(!take(s,x.dealerUp) || !cards(s,x.revealedDealerTail,11)) return {};
    for(auto& pocket:x.blackjack) for(auto& c:pocket) if(!cards(s,c)) return {};
    for(auto& slot:x.occupant) if(!take(s,slot)) return {};
    return s.empty() && valid(x)?std::optional{x}:std::nullopt;
}
inline bool ours(std::string_view s) {
    auto copy=s;
    return Net::type(copy,intentMsg) || Net::type(s,stateMsg);
}
// Actual SteamRoom calls these only after validating the transport connection.
// Consume recognized but malformed, wrong-direction, and wrong-recipient traffic.
template<class Accept> bool routeGuest(std::string_view s,unsigned authenticatedSlot,Accept&& accept) {
    if(!ours(s)) return false;
    if(authenticatedSlot>0 && authenticatedSlot<Net::capacity)
        if(const auto x=decodeIntent(s)) accept(authenticatedSlot,*x);
    return true;
}
template<class Accept> bool routeHost(std::string_view s,unsigned localSlot,Accept&& accept) {
    if(!ours(s)) return false;
    if(localSlot>0 && localSlot<Net::capacity)
        if(const auto x=decodeState(s);x && x->recipient==localSlot) accept(*x);
    return true;
}
}
