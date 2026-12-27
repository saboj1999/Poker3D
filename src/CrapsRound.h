#pragma once
#include "LocalWallet.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace Poker3D::CrapsRound {
// Fictional-chip game only. The host owns this state and the authoritative
// wallet snapshot; never accept a client-provided balance, random roll, role,
// identity/generation, or version. No UI, RNG, transport, or ticket rules here.
inline constexpr unsigned seats=4, maxActions=128;
inline constexpr std::uint32_t chipLimit=sharedChipLimit;
inline constexpr std::array<std::uint32_t,9> denominations{1,5,10,25,50,100,500,1000,5000};
enum class Side : std::uint8_t { Pass, DontPass };
enum class Result : std::uint8_t { Pending, Win, Lose, Push };
enum class Status : std::uint8_t { Applied, Invalid, Stale, Locked, Unavailable, Insufficient, BalanceLimit, Empty, GenerationMismatch };
struct Dice {
    std::uint8_t first{},second{};
    constexpr bool valid() const {return first>=1&&first<=6&&second>=1&&second<=6;}
    constexpr unsigned total() const {return unsigned(first)+second;}
};
struct Decision {
    unsigned point{}; // zero = come-out
    Result pass{Result::Pending},dont{Result::Pending};
    constexpr bool resolved() const {return pass!=Result::Pending && dont!=Result::Pending;}
};
constexpr bool validPoint(unsigned p) {return p==0||p==4||p==5||p==6||p==8||p==9||p==10;}
constexpr std::optional<Decision> decide(unsigned point,Dice dice) {
    if(!validPoint(point)||!dice.valid())return {};
    const auto n=dice.total();
    if(!point){
        if(n==7||n==11)return Decision{0,Result::Win,Result::Lose};
        if(n==2||n==3)return Decision{0,Result::Lose,Result::Win};
        if(n==12)return Decision{0,Result::Lose,Result::Push}; // bar 12
        return Decision{n};
    }
    if(n==point)return Decision{0,Result::Win,Result::Lose};
    if(n==7)return Decision{0,Result::Lose,Result::Win};
    return Decision{point};
}
constexpr bool validSide(Side s){return s==Side::Pass||s==Side::DontPass;}
constexpr bool validAmount(std::uint32_t n){return std::find(denominations.begin(),denominations.end(),n)!=denominations.end();}
constexpr std::uint64_t gross(Result result,std::uint32_t stake){
    return result==Result::Win?2ull*stake:result==Result::Push?stake:0;
}
// Adapter must atomically commit this authoritative host-owned ledger with
// this Round; do NOT use a UI copy. Retain the original generation and wallet
// even after walking away until pending escrow has been settled/refunded.
// The existing transient room may explicitly retire it when its authenticated
// disconnect callback resets the old wallet; never credit a reused slot.
// All other balance mutations must honor reservedGross()+otherGross.
struct LedgerEntry {
    std::uint64_t generation{};
    std::uint32_t chips{};
    // Gross exposure from other unresolved games. Supplied by host adapter.
    std::uint64_t otherGross{};
    bool acceptsBet{}; // currently authorized seated/nearby role, not client input
    constexpr bool operator==(const LedgerEntry&)const=default;
};
using Ledger=std::array<LedgerEntry,seats>;
struct Version {
    std::uint64_t round{1},revision{1};
    constexpr bool operator==(const Version&)const=default;
};
struct Payout {
    std::uint64_t generation{};
    std::uint32_t pass{},dont{};
    std::uint64_t returned{};
    std::int64_t net{};
    constexpr bool operator==(const Payout&)const=default;
};
struct LastResult {
    std::uint64_t round{};
    Dice dice{};
    Result pass{Result::Pending},dont{Result::Pending};
    std::array<Payout,seats> payouts{};
    bool cancelled{};
};
struct Stake {
    std::uint64_t generation{};
    std::uint32_t pass{},dont{};
    constexpr std::uint64_t total()const{return std::uint64_t(pass)+dont;}
};
class Round {
    struct Action { Side side{}; std::uint32_t amount{}; };
    struct Player {
        Stake stake{};
        std::array<Action,maxActions> actions{};
        unsigned used{};
    };
    std::array<Player,seats> players_{};
    Version version_{};
    unsigned point_{};
    Dice dice_{};
    LastResult last_{};
    bool canBump(bool next=false)const{
        return version_.revision!=(std::numeric_limits<std::uint64_t>::max)()&&
            (!next||version_.round!=(std::numeric_limits<std::uint64_t>::max)());
    }
    void bump(bool next=false){++version_.revision;if(next)++version_.round;}
    bool any()const{for(const auto& p:players_)if(p.stake.total())return true;return false;}
    // Check actual shared domain, avoid overflow even when external gross
    // exposure is malformed. Never partially debit or credit.
    static bool fits(std::uint64_t chips,std::uint64_t other,std::uint64_t mine){
        return chips<=chipLimit&&other<=chipLimit-chips&&mine<=chipLimit-chips-other;
    }
    static std::uint32_t& side(Stake& stake,Side s){return s==Side::Pass?stake.pass:stake.dont;}
    Status finalize(Version expected,Ledger& ledger,Decision d,Dice dice,bool cancel){
        if(expected!=version_)return Status::Stale;
        if(!any())return Status::Empty;
        if(!canBump(true))return Status::Unavailable;
        auto candidate=ledger;LastResult result{version_.round,dice,d.pass,d.dont,{},cancel};
        for(unsigned i=0;i<seats;++i){
            const auto& stake=players_[i].stake;if(!stake.total())continue;
            auto& wallet=candidate[i];
            if(!wallet.generation||wallet.generation!=stake.generation)return Status::GenerationMismatch;
            const auto credit=gross(d.pass,stake.pass)+gross(d.dont,stake.dont);
            if(!fits(std::uint64_t(wallet.chips)+credit,wallet.otherGross,0))return Status::BalanceLimit;
            wallet.chips=static_cast<std::uint32_t>(wallet.chips+credit);
            result.payouts[i]={stake.generation,stake.pass,stake.dont,credit,
                              static_cast<std::int64_t>(credit)-static_cast<std::int64_t>(stake.total())};
        }
        ledger=candidate;last_=result;players_={};point_=0;dice_=dice;bump(true);return Status::Applied;
    }
public:
    Version version()const{return version_;}
    unsigned point()const{return point_;}
    Dice lastDice()const{return dice_;}
    const LastResult& lastResult()const{return last_;}
    std::optional<Stake> stake(unsigned seat)const{
        if(seat>=seats)return {};
        return players_[seat].stake;
    }
    std::uint64_t reservedGross(unsigned seat)const{
        return seat<seats?2ull*players_[seat].stake.total():0;
    }
    bool hasWagers()const{return any();}
    Status place(Version expected,unsigned seat,std::uint64_t generation,Side s,std::uint32_t amount,Ledger& ledger){
        if(expected!=version_)return Status::Stale;
        if(seat>=seats||!generation||!validSide(s)||!validAmount(amount))return Status::Invalid;
        if(point_)return Status::Locked;
        if(!canBump())return Status::Unavailable;
        auto& p=players_[seat]; auto& w=ledger[seat];
        if(w.generation!=generation||(p.stake.generation&&p.stake.generation!=generation))return Status::GenerationMismatch;
        if(!w.acceptsBet||p.used>=maxActions)return Status::Unavailable;
        if(w.chips<amount)return Status::Insufficient;
        if(!fits(w.chips-amount,w.otherGross,reservedGross(seat)+2ull*amount))return Status::BalanceLimit;
        w.chips-=amount;p.stake.generation=generation;side(p.stake,s)+=amount;
        p.actions[p.used++]={s,amount};bump();return Status::Applied;
    }
    Status undo(Version expected,unsigned seat,std::uint64_t generation,Ledger& ledger){
        if(expected!=version_)return Status::Stale;
        if(seat>=seats||!generation)return Status::Invalid;
        if(point_)return Status::Locked;
        if(!canBump())return Status::Unavailable;
        auto& p=players_[seat];auto& w=ledger[seat];
        if(!p.used)return Status::Empty;
        if(w.generation!=generation||p.stake.generation!=generation)return Status::GenerationMismatch;
        if(!w.acceptsBet)return Status::Unavailable;
        const auto action=p.actions[p.used-1];
        if(!fits(std::uint64_t(w.chips)+action.amount,w.otherGross,reservedGross(seat)-2ull*action.amount))return Status::BalanceLimit;
        w.chips+=action.amount;side(p.stake,action.side)-=action.amount;
        p.actions[--p.used]={};if(!p.used)p={};
        bump();return Status::Applied;
    }
    // Called only by actual host/solo owner after accepting a legal roll
    // request and drawing two independent dice. Expected version rejects
    // repeated/stale requests; no client dice or random generation here.
    Status hostRoll(Version expected,Dice dice,Ledger& ledger){
        if(expected!=version_)return Status::Stale;
        const auto d=decide(point_,dice);
        if(!d)return Status::Invalid;
        if(!any())return Status::Empty;
        if(!canBump(d->resolved()))return Status::Unavailable;
        if(d->resolved())return finalize(expected,ledger,*d,dice,false);
        for(unsigned i=0;i<seats;++i)if(players_[i].stake.total()){
            if(ledger[i].generation!=players_[i].stake.generation)return Status::GenerationMismatch;
            if(!fits(ledger[i].chips,ledger[i].otherGross,reservedGross(i)))return Status::BalanceLimit;
        }
        point_=d->point;dice_=dice;bump();return Status::Applied;
    }
    // The existing transient room ledger explicitly resets a departed session
    // before transport slot reuse. Only that authenticated lifecycle event
    // may retire its escrow without a credit; other participants stay intact.
    // Walking away is NOT retirement and retains the wager until settlement.
    Status hostRetireResetSession(Version expected,unsigned seat,std::uint64_t generation){
        if(expected!=version_)return Status::Stale;
        if(seat>=seats||!generation)return Status::Invalid;
        const auto& stake=players_[seat].stake;
        if(stake.generation&&stake.generation!=generation)return Status::GenerationMismatch;
        const bool held=stake.total()!=0;
        const bool others=[&]{for(unsigned p=0;p<seats;++p)if(p!=seat&&players_[p].stake.total())return true;return false;}();
        if(!canBump(held&&!others))return Status::Unavailable;
        players_[seat]={};
        if(last_.payouts[seat].generation==generation)last_.payouts[seat]={};
        if(held&&!others){point_=0;dice_={};}
        bump(held&&!others);return Status::Applied;
    }
    // Host-authorized shutdown/cancel only, not a way for a player to undo
    // a locked point bet. Return all escrow atomically to original owners.
    Status hostCancel(Version expected,Ledger& ledger){
        return finalize(expected,ledger,{0,Result::Push,Result::Push},{},true);
    }
};
}
