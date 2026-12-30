#pragma once
#include "CasinoTableIntentGate.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <random>

namespace Poker3D::Slots {
// Session-only fictional chips. Cabinet-specific draft rules; legacy sample remains for regression tests;
// no progressive jackpots, bonus triggers, real currency or persistent gambling.
using Serial=CasinoTable::Serial;
using Time=std::int64_t;
using Token=CasinoTable::SeatToken;
inline constexpr unsigned peers=CasinoTable::roomCapacity, noPeer=peers;
inline constexpr unsigned houseMachines=21,reserveMachines=12,machineCount=houseMachines+reserveMachines;
inline constexpr int cap=1000000;
inline constexpr Time spinMs=1800,resultMs=2200;
enum class Symbol : std::uint8_t { Cherry=0,Lemon,Plum,Bell,Diamond,Bar,Count };
using Reels=std::array<Symbol,3>;
struct Rules {
    std::array<int,6> triple{{4,6,8,10,12,20}}; // GROSS returns, includes original stake
    int adjacentPair=1; // one adjacent pair returns stake, not two bets; no overlap/double count
    constexpr bool valid() const {
        if(adjacentPair<0 || adjacentPair>20) return false;
        for(int v:triple)if(v<0 || v>20)return false;
        return true;
    }
    constexpr int maxReturn()const {return std::max(adjacentPair,*std::max_element(triple.begin(),triple.end()));}
};
inline constexpr Rules sampleRules{};
constexpr bool valid(Reels r) {for(auto s:r)if(s>=Symbol::Count)return false;return true;}
constexpr std::optional<int> grossReturn(const Rules& rules,Reels r,int stake) {
    if(!rules.valid() || !valid(r) || stake<=0 || stake>5000)return {};
    int multiplier=0;
    if(r[0]==r[1] && r[1]==r[2]) multiplier=rules.triple[static_cast<unsigned>(r[0])];
    else if(r[0]==r[1] || r[1]==r[2]) multiplier=rules.adjacentPair;
    const auto gross=std::int64_t(stake)*multiplier;
    return gross<=cap?std::optional<int>(static_cast<int>(gross)):std::nullopt;
}
#include "SlotProfiles.inl"
constexpr bool allowedStake(unsigned machine,int stake) {
    if(machine>=machineCount)return false;
    constexpr std::array<int,6> house{{1,5,10,25,50,100}};
    constexpr std::array<int,4> reserve{{100,500,1000,5000}};
    if(machine<houseMachines)return std::find(house.begin(),house.end(),stake)!=house.end();
    return std::find(reserve.begin(),reserve.end(),stake)!=reserve.end();
}
inline Reels draw(std::mt19937& hostRandom) {
    std::uniform_int_distribution<unsigned> d(0,static_cast<unsigned>(Symbol::Count)-1);
    return {static_cast<Symbol>(d(hostRandom)),static_cast<Symbol>(d(hostRandom)),static_cast<Symbol>(d(hostRandom))};
}
enum class Action:std::uint8_t { Claim=1,Spin,Leave };
enum class Phase:std::uint8_t { Idle=0,Spinning,Result };
enum class Result:std::uint8_t { Applied,Invalid,Denied,Replay,Stale,Busy,Unaffordable,Limit,WalletUnavailable };
struct Intent {
    std::uint16_t machine{};Serial round{},sequence{};Token token{};Action action{};std::uint16_t stake{};
    friend bool operator==(const Intent&,const Intent&)=default;
};
constexpr bool valid(const Intent& i) {
    if(i.machine>=machineCount||!i.round||!i.sequence||!i.token.peerGeneration)return false;
    switch(i.action){case Action::Claim:return !i.token.seatGeneration&&!i.stake;
        case Action::Spin:return bool(i.token)&&allowedStake(i.machine,i.stake);
        case Action::Leave:return bool(i.token)&&!i.stake;default:return false;}
}
struct State {
    std::uint16_t machine{};Serial round{},revision{};std::uint8_t recipient{},occupant=noPeer;Token ownToken{};Phase phase{};std::uint16_t ms{};
    bool hasResult{};Reels reels{};std::uint16_t stake{};std::uint32_t gross{};
    friend bool operator==(const State&,const State&)=default;
};
constexpr bool valid(const State& s) {
    if(s.machine>=machineCount||!s.round||!s.revision||s.recipient>=peers||s.occupant>noPeer||!s.ownToken.peerGeneration||s.phase>Phase::Result||s.ms>resultMs)return false;
    if(bool(s.ownToken.seatGeneration)!=(s.occupant==s.recipient))return false;
    if(s.phase==Phase::Idle)return !s.ms&&!s.hasResult&&!s.stake&&!s.gross&&s.reels==Reels{};
    if(s.phase==Phase::Spinning)return s.ms<=spinMs&&!s.hasResult&&!s.stake&&!s.gross&&s.reels==Reels{};
    return s.hasResult&&allowedStake(s.machine,s.stake)&&valid(s.reels)&&s.gross<=cap;
}
class Host {
    struct Peer {Serial lastSeq{};std::optional<unsigned> machine{};Token token{};};
    struct Machine {Serial round{1},revision{1};unsigned occupant=noPeer;Phase phase=Phase::Idle;Time until=0;Reels reels{};int stake{},gross{};};
    CasinoTable::PeerSessions sessions_;
    std::array<Peer,peers> clients_{};
    std::array<Machine,machineCount> machines_{};
    Serial nextSeat_{};Time lastTime_{};std::optional<Rules> rules_;
    static constexpr bool advanced(Serial n){return n<std::numeric_limits<Serial>::max();}
    static constexpr Time after(Time now,Time delay){return now>(std::numeric_limits<Time>::max)()-delay?(std::numeric_limits<Time>::max)():now+delay;}
    bool release(unsigned peer) {
        auto& p=clients_[peer];if(!p.machine)return true;
        auto& m=machines_[*p.machine];if(m.occupant!=peer||!advanced(m.revision))return false;
        m.occupant=noPeer;++m.revision;p.machine.reset();p.token={};return true;
    }
public:
    Host()=default;
    explicit Host(Rules r):rules_(r){}
    Serial connect(unsigned peer){const auto g=sessions_.begin(peer);if(g)clients_[peer]={};return g;}
    Serial generation(unsigned peer)const{return sessions_.generation(peer);}
    std::optional<unsigned> seat(unsigned peer)const{return peer<peers?clients_[peer].machine:std::nullopt;}
    bool stand(unsigned peer){return peer<peers&&release(peer);}
    bool depart(unsigned peer,Serial g){if(!sessions_.active(peer,g))return false;if(!release(peer))return false;clients_[peer]={};return sessions_.depart(peer,g);}
    void update(Time now){
        if(now<lastTime_)return;lastTime_=now;
        for(auto& m:machines_)if(m.phase!=Phase::Idle&&now>=m.until&&advanced(m.revision)){
            if(m.phase==Phase::Spinning){m.phase=Phase::Result;m.until=after(now,resultMs);}
            else {m.phase=Phase::Idle;m.until=0;m.reels={};m.stake=0;m.gross=0;}
            ++m.revision;
        }
    }
    // All callbacks are host-owned. Permit(actor,machine) must use accepted physical
    // pose and mutually exclusive game reservation, not client position or seat claim.
    // Read(actor,generation) returns authoritative available chips. Commit(actor,g,
    // expected,next) is atomic compare-and-set of debit+gross return in room ledger.
    // No pending payout: both sides of the transaction settle once before animation.
    template<class Permit,class Read,class Commit,class Draw>
    Result consume(unsigned peer,const Intent& i,Time now,Permit&& permit,Read&& read,Commit&& commit,Draw&& drawOutcome){
        if(!valid(i)||!sessions_.active(peer,i.token.peerGeneration)||now<lastTime_||now<0||(rules_&&!rules_->valid()))return Result::Invalid;
        update(now);auto& p=clients_[peer];auto& m=machines_[i.machine];
        if(i.sequence<=p.lastSeq)return Result::Replay;p.lastSeq=i.sequence;
        if(i.round!=m.round)return Result::Stale;
        if(i.action==Action::Claim){
            if(p.machine||m.occupant!=noPeer||m.phase!=Phase::Idle||!advanced(nextSeat_)||!advanced(m.revision))return Result::Busy;
            if(!permit(peer,i.machine))return Result::Denied;
            p.machine=i.machine;p.token={i.token.peerGeneration,++nextSeat_};m.occupant=peer;++m.revision;return Result::Applied;
        }
        if(!p.machine||*p.machine!=i.machine||p.token!=i.token||m.occupant!=peer)return Result::Denied;
        if(i.action==Action::Leave)return release(peer)?Result::Applied:Result::Busy;
        if(m.phase!=Phase::Idle||!advanced(m.round)||!advanced(m.revision))return Result::Busy;
        if(!permit(peer,i.machine))return Result::Denied;
        const auto balance=read(peer,i.token.peerGeneration);
        if(!balance||*balance<0||*balance>cap)return Result::WalletUnavailable;
        if(*balance<i.stake)return Result::Unaffordable;
        // Reject worst-case cap overflow before host draws. Do not make the
        // outcome itself decide whether to accept a legitimate spin.
        if(std::int64_t(*balance)-i.stake+std::int64_t(i.stake)*(rules_?rules_->maxReturn():maxReturn(i.machine))>cap)return Result::Limit;
        const auto reels=drawOutcome();const auto gross=rules_?grossReturn(*rules_,reels,i.stake):grossReturn(i.machine,reels,i.stake);
        if(!gross)return Result::Invalid;
        const auto next=std::int64_t(*balance)-i.stake+*gross;
        if(next<0||next>cap||!commit(peer,i.token.peerGeneration,*balance,static_cast<int>(next)))return Result::WalletUnavailable;
        m.reels=reels;m.stake=i.stake;m.gross=*gross;m.phase=Phase::Spinning;m.until=after(now,spinMs);++m.round;++m.revision;return Result::Applied;
    }
    std::optional<State> snapshot(unsigned recipient,unsigned id,Time now)const{
        if(recipient>=peers||id>=machineCount||!sessions_.generation(recipient)||now<0)return {};
        const auto& m=machines_[id];const auto& p=clients_[recipient];
        State s; s.machine=static_cast<std::uint16_t>(id);s.round=m.round;s.revision=m.revision;s.recipient=static_cast<std::uint8_t>(recipient);s.occupant=static_cast<std::uint8_t>(m.occupant);s.ownToken={sessions_.generation(recipient),p.machine==id?p.token.seatGeneration:0};s.phase=m.phase;
        if(m.phase!=Phase::Idle)s.ms=static_cast<std::uint16_t>(std::min<Time>(m.phase==Phase::Spinning?spinMs:resultMs,now>=m.until?0:m.until-now));
        if(m.phase==Phase::Result){s.hasResult=true;s.reels=m.reels;s.stake=static_cast<std::uint16_t>(m.stake);s.gross=static_cast<std::uint32_t>(m.gross);}
        return valid(s)?std::optional{s}:std::nullopt;
    }
};
// Client view has no outcome generator or wallet mutation. One increasing intent
// sequence per connection, stale/foreign snapshot rejection; clear on new binding.
class Replica {
    std::array<std::optional<State>,machineCount> states_{};Serial generation_{},sequence_{};
public:
    bool accept(unsigned recipient,const State& s){
        if(!valid(s)||recipient!=s.recipient||recipient>=peers)return false;
        if(generation_&&s.ownToken.peerGeneration!=generation_)return false;
        if(!generation_)generation_=s.ownToken.peerGeneration;
        auto& old=states_[s.machine];if(old&&(s.revision<old->revision||(s.revision==old->revision&&s!=*old)))return false;old=s;return true;
    }
    const std::optional<State>& view(unsigned m)const{return states_.at(m);}
    std::optional<Intent> intent(unsigned machine,Action a,unsigned stake=0){
        if(machine>=machineCount||!states_[machine]||sequence_==std::numeric_limits<Serial>::max()||stake>5000)return {};
        auto s=*states_[machine];Intent i{static_cast<std::uint16_t>(machine),s.round,++sequence_,s.ownToken,a,static_cast<std::uint16_t>(stake)};
        if(a==Action::Claim)i.token.seatGeneration=0;
        return valid(i)?std::optional{i}:std::nullopt;
    }
};
}
