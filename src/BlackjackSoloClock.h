#pragma once
#include "Blackjack.h"
#include <cstdint>
#include <optional>

namespace Poker3D {
// Solo runs the same table-time contract as a Steam table. The wager lives
// in escrow while away, and the original money ledger remains spendable.
class BlackjackSoloClock {
    std::optional<std::int64_t> closes_,awaySince_;
    int pending_={};
public:
    static constexpr std::int64_t bettingMs=15000,awayMs=30000;
    struct Update {bool dealt{},settled{},refunded{};};
    int pending() const {return pending_;}
    bool walletBusy(const BlackjackRound& hand)const {return pending_>0 || hand.phase()==BlackjackRound::Phase::Playing;}
    std::optional<int> awaySeconds(std::int64_t now) const {
        if(!awaySince_)return {};
        return static_cast<int>((std::max<std::int64_t>(0,*awaySince_+awayMs-now)+999)/1000);
    }
    bool open() const {return closes_.has_value();}
    int seconds(std::int64_t now) const {return closes_?int(std::max<std::int64_t>(0,*closes_-now+999)/1000):0;}
    void seated(std::int64_t now,const BlackjackRound& hand) {
        awaySince_.reset();
        if(hand.phase()!=BlackjackRound::Phase::Playing && !closes_) closes_=now+bettingMs;
    }
    void left(std::int64_t now){awaySince_=now;}
    bool accept(std::int64_t now,int stake,int& wallet,const BlackjackRound& hand) {
        if(awaySince_||pending_||hand.phase()==BlackjackRound::Phase::Playing||
           (closes_ && now>=*closes_)||!BlackjackRound::canFundInitial(wallet,stake)) return false;
        if(!closes_) closes_=now+bettingMs;
        wallet-=stake;pending_=stake;return true;
    }
    template<class Next> Update tick(std::int64_t now,int& wallet,BlackjackRound& hand,Next next) {
        Update out;
        if(closes_ && now>=*closes_) {
            if(pending_ && wallet>INT_MAX-pending_) return out;
            closes_.reset();
            if(pending_){
                // start() normally debits the stake. Rebase it from escrow
                // into a local copy so there is no second wallet debit.
                const int funded=wallet+pending_;
                int nextWallet=funded;
                if(hand.start(pending_,nextWallet,next())){wallet=nextWallet;out.dealt=true;}
                else {wallet=funded;out.refunded=true;}
                pending_=0;
                out.settled=out.dealt && hand.phase()==BlackjackRound::Phase::Result;
            }
        }
        if(awaySince_ && now-*awaySince_>=awayMs && hand.phase()==BlackjackRound::Phase::Playing) {
            hand.standAndFinish(wallet);
            out.settled=true;
        }
        return out;
    }
};
}
