#pragma once
#include "BaccaratRules.h"
#include "CasinoTableIntentGate.h"

namespace Poker3D::Baccarat {
using CasinoTable::Serial;
using CasinoTable::SeatToken;

struct WalletOwner {
    unsigned slot{};
    Serial peerGeneration{};
    friend constexpr bool operator==(WalletOwner,WalletOwner)=default;
};
// Applied: signed delta posted once. Retry: no change, retry after transient refusal.
// Retired: this generation's room wallet no longer exists. Never fall back to slot alone.
enum class WalletResult { Applied,Retry,Retired };

// One host-owned instance per physical table, on the same serialized thread as the
// shared wallet, IntentGate and PeerSessions. Actions are only invoked inside an
// accepted seat/round/sequence gate callback, never from client-supplied actor IDs.
class HostRound {
    struct Escrow {
        Serial peerGeneration{};
        Stakes stakes{};
        std::int64_t returned{};
        bool paid{};
        int total() const {return stakes[0]+stakes[1]+stakes[2];}
    };
    Rules rules_;
    std::array<Escrow,CasinoTable::roomCapacity> accounts_{};
    Serial round_=1;
    Stage phase_=Stage::Waiting;
    std::int64_t deadline_{};
    Deal result_{};
    static std::int64_t after(std::int64_t now,int span) {
        constexpr auto end=std::numeric_limits<std::int64_t>::max();
        return now>end-std::max(1,span)?end:now+std::max(1,span);
    }
    static bool valid(unsigned slot,SeatToken seat) {
        return slot<CasinoTable::roomCapacity && bool(seat);
    }
public:
    explicit HostRound(Rules rules={}):rules_(rules){}
    Serial round() const {return round_;}
    Stage stage() const {return phase_;}
    const Deal& result() const {return result_;}
    bool openEmpty(std::int64_t now) {
        if(now<0 || phase_!=Stage::Waiting) return false;
        phase_=Stage::Betting;deadline_=after(now,rules_.bettingMs);
        return true;
    }
    std::int64_t deadline() const {return deadline_;}
    Stakes stakes(WalletOwner owner) const {
        if(owner.slot>=accounts_.size() || !owner.peerGeneration ||
            accounts_[owner.slot].peerGeneration!=owner.peerGeneration) return {};
        return accounts_[owner.slot].stakes;
    }
    std::array<std::int64_t,3> returns(WalletOwner owner) const {
        std::array<std::int64_t,3> out{};
        if(phase_!=Stage::Result) return out;
        const auto own=stakes(owner);
        for(unsigned i=0;i<out.size();++i) {
            Stakes only{};
            only[i]=own[i];
            out[i]=credit(only,result_.winner,rules_);
        }
        return out;
    }
    std::array<std::int64_t,3> confirmedReturns(WalletOwner owner) const {
        return owner.slot<accounts_.size() && accounts_[owner.slot].paid ? returns(owner) : std::array<std::int64_t,3>{};
    }
    // Host-only generation-bound unsettled escrow, also valid after standing.
    bool walletBusy(WalletOwner owner) const {
        if(owner.slot>=accounts_.size()||!owner.peerGeneration)return false;
        const auto& a=accounts_[owner.slot];
        return a.peerGeneration==owner.peerGeneration && a.total()>0 && !a.paid;
    }
    Stakes totals() const {
        Stakes out{};
        for(const auto& a:accounts_)
            for(unsigned i=0;i<out.size();++i) out[i]+=a.stakes[i];
        return out;
    }

    // The epoch, not the physical seat, owns the escrow. Standing is an IntentGate
    // release only; it neither refunds nor prevents receipt of a later award.
    template<class Wallet>
    bool bet(unsigned slot,SeatToken seat,Choice which,int amount,std::int64_t now,Wallet&& wallet) {
        if(phase_==Stage::Betting && now>=deadline_) {
            const auto sum=totals();
            if(std::none_of(sum.begin(),sum.end(),[](auto x){return x>0;})) {phase_=Stage::Waiting;deadline_=0;}
        }
        if(!valid(slot,seat) || idx(which)>=Stakes{}.size() || phase_==Stage::Result ||
            (phase_==Stage::Betting && now>=deadline_) ||
            amount<=0 || rules_.chipStep<1 || amount%rules_.chipStep) return false;
        auto& a=accounts_[slot];
        // Do not overwrite a departed generation's unresolved escrow if the slot
        // is reallocated mid-round. The replacement can join the following round.
        if(a.peerGeneration && a.peerGeneration!=seat.peerGeneration) return false;
        const auto sum=std::int64_t(a.total())+amount;
        if(sum>rules_.roundLimit ||
            sum>std::numeric_limits<int>::max()/CasinoTable::roomCapacity) return false;
        if(wallet(WalletOwner{slot,seat.peerGeneration},-std::int64_t(amount))!=WalletResult::Applied)
            return false;
        a.peerGeneration=seat.peerGeneration;
        a.stakes[idx(which)]+=amount;
        if(phase_==Stage::Waiting){phase_=Stage::Betting;deadline_=after(now,rules_.bettingMs);}
        return true;
    }
    template<class Wallet>
    bool clear(unsigned slot,SeatToken seat,std::int64_t now,Wallet&& wallet) {
        if(!valid(slot,seat) || phase_!=Stage::Betting || now>=deadline_) return false;
        auto& a=accounts_[slot];
        if(a.peerGeneration!=seat.peerGeneration || !a.total() ||
            wallet(WalletOwner{slot,seat.peerGeneration},a.total())!=WalletResult::Applied) return false;
        a={};
        // Clearing the last wager does not restart the original window;
        // advance() will go quietly back to Waiting if no one wagers again.
        return true;
    }
    template<class Wallet,class Next>
    void advance(std::int64_t now,Wallet&& wallet,Next&& next) {
        if(phase_==Stage::Betting && now>=deadline_) {
            const auto sum=totals();
            if(std::none_of(sum.begin(),sum.end(),[](auto amount){return amount>0;})) {
                phase_=Stage::Waiting;deadline_=0;return;
            }
            result_=next(); phase_=Stage::Result; deadline_=after(now,rules_.resultMs);
            for(auto& a:accounts_) a.returned=credit(a.stakes,result_.winner,rules_);
        }
        if(phase_!=Stage::Result) return;
        bool pending=false;
        for(unsigned slot=0;slot<accounts_.size();++slot) {
            auto& a=accounts_[slot];
            if(!a.peerGeneration || a.paid) continue;
            a.paid=!a.returned || wallet(WalletOwner{slot,a.peerGeneration},a.returned)!=WalletResult::Retry;
            pending|=!a.paid;
        }
        // Never discard unsettled credits and fail closed if serial space is exhausted.
        if(!pending && now>=deadline_ && round_!=std::numeric_limits<Serial>::max()) {
            ++round_; phase_=Stage::Waiting; accounts_={}; deadline_=0;
        }
    }
};
}
