#pragma once
#include "BaccaratRules.h"
#include "CasinoTableIntentGate.h"
#include <optional>

namespace Poker3D::Baccarat {
using CasinoTable::Serial;
using CasinoTable::SeatToken;

struct WalletOwner {
    unsigned slot{};
    Serial peerGeneration{};
    friend constexpr bool operator==(WalletOwner,WalletOwner)=default;
};
// A server-owned patron has its own lifetime, never a peer slot or seat token.
struct NpcOwner {
    unsigned id{};
    Serial generation{};
    explicit constexpr operator bool() const {return id && generation;}
    friend constexpr bool operator==(NpcOwner,NpcOwner)=default;
};
enum class WalletResult { Applied,Retry,Retired };

// One authority, one deal and one settlement path for humans and a patron.
// NPC escrow is not addressable by any human wire slot.
class HostRound {
    struct Escrow {
        Serial generation{};
        Stakes stakes{};
        std::int64_t returned{};
        bool paid{};
        int total() const {return stakes[0]+stakes[1]+stakes[2];}
    };
    Rules rules_;
    std::array<Escrow,CasinoTable::roomCapacity> accounts_{};
    NpcOwner npcOwner_{};
    Escrow npc_{};
    Serial round_=1;
    Stage phase_=Stage::Waiting;
    std::int64_t deadline_{};
    Deal result_{};
    static std::int64_t after(std::int64_t now,int span) {
        constexpr auto end=std::numeric_limits<std::int64_t>::max();
        return now>end-std::max(1,span)?end:now+std::max(1,span);
    }
    const Escrow* account(WalletOwner o)const {
        return o.slot<accounts_.size()&&o.peerGeneration&&accounts_[o.slot].generation==o.peerGeneration?&accounts_[o.slot]:nullptr;
    }
    const Escrow* account(NpcOwner o)const {return o&&o==npcOwner_&&npc_.generation==o.generation?&npc_:nullptr;}
    template<class Owner> Stakes ownStakes(Owner o)const {auto a=account(o);return a?a->stakes:Stakes{};}
    template<class Owner> std::array<std::int64_t,3> ownReturns(Owner o,bool confirmed)const {
        std::array<std::int64_t,3> out{};
        const auto a=account(o);
        if(phase_!=Stage::Result||!a||(confirmed&&!a->paid))return out;
        for(unsigned i=0;i<out.size();++i) {
            Stakes only{};only[i]=a->stakes[i];out[i]=credit(only,result_.winner,rules_);
        }
        return out;
    }
    template<class Owner> bool busy(Owner o)const {const auto a=account(o);return a&&a->total()>0&&!a->paid;}
    template<class Apply>
    bool place(Escrow& a,Serial generation,Choice which,int amount,std::int64_t now,Apply&& wallet) {
        if(phase_==Stage::Betting&&now>=deadline_) {
            const auto sum=totals();
            if(std::none_of(sum.begin(),sum.end(),[](auto x){return x>0;})){phase_=Stage::Waiting;deadline_=0;}
        }
        if(!generation||idx(which)>=Stakes{}.size()||phase_==Stage::Result||
           (phase_==Stage::Betting&&now>=deadline_)||amount<=0||rules_.chipStep<1||amount%rules_.chipStep||
           (a.generation&&a.generation!=generation))return false;
        const auto sum=std::int64_t(a.total())+amount;
        // At most four humans plus one distinct patron; preserve safe aggregate arithmetic.
        if(sum>rules_.roundLimit||sum>std::numeric_limits<int>::max()/(CasinoTable::roomCapacity+1))return false;
        if(wallet(-std::int64_t(amount))!=WalletResult::Applied)return false;
        a.generation=generation;a.stakes[idx(which)]+=amount;
        if(phase_==Stage::Waiting){phase_=Stage::Betting;deadline_=after(now,rules_.bettingMs);}
        return true;
    }
    template<class Apply> bool refund(Escrow& a,Serial generation,std::int64_t now,Apply&& wallet) {
        if(!generation||phase_!=Stage::Betting||now>=deadline_||a.generation!=generation||!a.total()||
           wallet(a.total())!=WalletResult::Applied)return false;
        a={};return true;
    }
    template<class Apply> static bool settle(Escrow& a,Apply&& wallet) {
        if(!a.generation||a.paid)return true;
        a.paid=!a.returned||wallet(a.returned)!=WalletResult::Retry;return a.paid;
    }
public:
    explicit HostRound(Rules rules={}):rules_(rules){}
    Serial round() const {return round_;}
    Stage stage() const {return phase_;}
    const Deal& result() const {return result_;}
    bool openEmpty(std::int64_t now) {
        if(now<0||phase_!=Stage::Waiting)return false;
        phase_=Stage::Betting;deadline_=after(now,rules_.bettingMs);return true;
    }
    std::int64_t deadline() const {return deadline_;}
    Stakes stakes(WalletOwner o)const{return ownStakes(o);}
    std::array<std::int64_t,3> returns(WalletOwner o)const{return ownReturns(o,false);}
    std::array<std::int64_t,3> confirmedReturns(WalletOwner o)const{return ownReturns(o,true);}
    bool walletBusy(WalletOwner o)const{return busy(o);}
    // Reserve the maximum gross of the single mutually exclusive tableau
    // outcomes, not the sum of all potential wins. Preserve paid receipts.
    std::int64_t maximumGross(Stakes s)const {
        return std::max({credit(s,Choice::Player,rules_),credit(s,Choice::Banker,rules_),credit(s,Choice::Tie,rules_)});
    }
    std::int64_t reservedGross(WalletOwner o)const {
        const auto a=account(o);
        if(!a || a->paid || !a->total())return 0;
        return phase_==Stage::Result?a->returned:maximumGross(a->stakes);
    }
    std::optional<std::int64_t> proposedGross(WalletOwner o,Choice which,int amount)const {
        if(!o.peerGeneration || o.slot>=accounts_.size() || idx(which)>=Stakes{}.size() ||
           amount<=0 || phase_==Stage::Result)return {};
        auto proposed=ownStakes(o);
        if(std::int64_t(proposed[0])+proposed[1]+proposed[2]+amount>rules_.roundLimit)return {};
        proposed[idx(which)]+=amount;
        return maximumGross(proposed);
    }
    Stakes npcStakes(NpcOwner o)const{return ownStakes(o);}
    std::array<std::int64_t,3> npcConfirmedReturns(NpcOwner o)const{return ownReturns(o,true);}
    bool npcBusy(NpcOwner o)const{return busy(o);}
    Stakes totals()const {
        Stakes out{};
        for(const auto& a:accounts_)for(unsigned i=0;i<out.size();++i)out[i]+=a.stakes[i];
        for(unsigned i=0;i<out.size();++i)out[i]+=npc_.stakes[i];
        return out;
    }
    template<class Wallet> bool bet(unsigned slot,SeatToken seat,Choice which,int amount,std::int64_t now,Wallet&& wallet) {
        return slot<accounts_.size()&&bool(seat)&&place(accounts_[slot],seat.peerGeneration,which,amount,now,
            [&](auto delta){return wallet(WalletOwner{slot,seat.peerGeneration},delta);});
    }
    template<class Wallet> bool clear(unsigned slot,SeatToken seat,std::int64_t now,Wallet&& wallet) {
        return slot<accounts_.size()&&bool(seat)&&refund(accounts_[slot],seat.peerGeneration,now,
            [&](auto delta){return wallet(WalletOwner{slot,seat.peerGeneration},delta);});
    }
    template<class Wallet> bool npcBet(NpcOwner owner,Choice which,int amount,std::int64_t now,Wallet&& wallet) {
        if(!owner||(npcOwner_&&npcOwner_!=owner))return false;
        if(!place(npc_,owner.generation,which,amount,now,[&](auto delta){return wallet(owner,delta);}))return false;
        npcOwner_=owner;return true;
    }
    template<class Wallet> bool npcClear(NpcOwner owner,std::int64_t now,Wallet&& wallet) {
        if(!owner||owner!=npcOwner_||!refund(npc_,owner.generation,now,[&](auto delta){return wallet(owner,delta);}))return false;
        npcOwner_={};return true;
    }
    template<class Wallet,class Next,class NpcWallet>
    void advance(std::int64_t now,Wallet&& wallet,Next&& next,NpcWallet&& npcWallet) {
        if(phase_==Stage::Betting&&now>=deadline_) {
            const auto sum=totals();
            if(std::none_of(sum.begin(),sum.end(),[](auto amount){return amount>0;})){
                phase_=Stage::Waiting;deadline_=0;return;
            }
            result_=next();phase_=Stage::Result;deadline_=after(now,rules_.resultMs);
            for(auto& a:accounts_)a.returned=credit(a.stakes,result_.winner,rules_);
            npc_.returned=credit(npc_.stakes,result_.winner,rules_);
        }
        if(phase_!=Stage::Result)return;
        bool pending=false;
        for(unsigned slot=0;slot<accounts_.size();++slot) {
            auto& a=accounts_[slot];
            pending|=!settle(a,[&](auto delta){return wallet(WalletOwner{slot,a.generation},delta);});
        }
        pending|=!settle(npc_,[&](auto delta){return npcWallet(npcOwner_,delta);});
        if(!pending&&now>=deadline_&&round_!=std::numeric_limits<Serial>::max()) {
            ++round_;phase_=Stage::Waiting;accounts_={};npc_={};npcOwner_={};deadline_=0;
        }
    }
    template<class Wallet,class Next>
    void advance(std::int64_t now,Wallet&& wallet,Next&& next) {
        // Legacy human-only path can never silently discard NPC escrow.
        advance(now,std::forward<Wallet>(wallet),std::forward<Next>(next),
            [](NpcOwner,std::int64_t){return WalletResult::Retry;});
    }
};
}
