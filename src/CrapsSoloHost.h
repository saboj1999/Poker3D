#pragma once
#include "CrapsSoloRules.h"
#include <utility>

namespace Poker3D::CrapsSolo {
// Uses the existing HoldemPlay wallet API without including renderer headers.
// Main must instantiate Host<HoldemPlay>, pass actual role/stand gate and
// account for busy() in every other game/cashier action before enabling it.
template<class WalletOwner>
class Host {
    WalletOwner& wallet_;
    Rules round_;
    bool standing_{};
    using Status=CrapsRound::Status;
    template<class Action>
    Status change(std::uint64_t otherGross,bool eligible,Action&& action){
        const int current=wallet_.localStack();
        const int tickets=wallet_.soloPrizes().tickets();
        if(current<0||tickets<0||wallet_.handActive())return Status::Unavailable;
        CrapsRound::Ledger ledger{};
        ledger[0]={1,static_cast<unsigned>(current),otherGross,eligible};
        auto candidate=round_;
        const auto result=action(candidate,ledger);
        if(result!=Status::Applied)return result;
        const auto next=ledger[0].chips;
        if(wallet_.localStack()!=current||wallet_.soloPrizes().tickets()!=tickets||next>CrapsRound::chipLimit)return Status::Unavailable;
        if(next!=static_cast<unsigned>(current)&&!wallet_.applyRouletteBalance(static_cast<int>(next),tickets))return Status::Unavailable;
        round_=std::move(candidate);return Status::Applied;
    }
public:
    explicit Host(WalletOwner& wallet):wallet_(wallet){}
    Host(const Host&)=delete;Host& operator=(const Host&)=delete;
    bool claim(bool eligible){
        if(!eligible||standing_||wallet_.handActive())return false;
        standing_=true;return true;
    }
    void leave(){standing_=false;} // unresolved stake remains; app blocks new game
    bool busy()const{return standing_||round_.reservedGross(0)!=0;}
    std::uint64_t reservedGross()const{return round_.reservedGross(0);}
    const Rules& state()const{return round_;}
    Status place(CrapsRound::Version v,CrapsRound::Side side,unsigned amount,bool eligible,std::uint64_t otherGross){
        if(!standing_||!eligible)return Status::Unavailable;
        return change(otherGross,true,[&](auto& r,auto& l){return r.place(v,0,1,side,amount,l);});
    }
    Status placeBet(CrapsRound::Version v,Bet bet,unsigned amount,bool eligible,std::uint64_t otherGross){
        if(!standing_||!eligible)return Status::Unavailable;
        return change(otherGross,true,[&](auto& r,auto& l){return r.placeBet(v,0,1,bet,amount,l);});
    }
    Status takeDown(CrapsRound::Version v,Bet bet,bool eligible,std::uint64_t otherGross){
        if(!standing_||!eligible)return Status::Unavailable;
        return change(otherGross,true,[&](auto& r,auto& l){return r.takeDown(v,bet,l);});
    }
    Status undo(CrapsRound::Version v,bool eligible,std::uint64_t otherGross){
        if(!standing_||!eligible)return Status::Unavailable;
        return change(otherGross,true,[&](auto& r,auto& l){return r.undo(v,0,1,l);});
    }
    template<class Draw>
    Status roll(CrapsRound::Version v,bool eligible,std::uint64_t otherGross,Draw&& draw){
        if(!standing_||!eligible)return Status::Unavailable;
        if(v!=round_.version())return Status::Stale;
        if(!round_.hasWagers()&&!round_.point())return Status::Empty;
        return change(otherGross,true,[&](auto& r,auto& l){return r.hostRoll(v,draw(),l);});
    }
    // Host/solo session shutdown only, not a player action during locked point.
    Status cancel(std::uint64_t otherGross){
        return change(otherGross,false,[&](auto& r,auto& l){return r.hostCancel(r.version(),l);});
    }
};
}
