#pragma once
#include "PokerPhase2.h"
#include <cmath>
#include <numeric>
namespace Poker3D::PokerPresentation {
inline bool hideWallet(const Phase2::Snapshot& s,bool seated,bool resultReady) {
    if(!seated || !Phase2::validPeer(s.recipient) || !s.players[s.recipient].inHand)return false;
    return (s.street>=Street::Preflop&&s.street<=Street::River)||
        (s.street==Street::Complete&&!resultReady);
}
// Recipient-authorized visual state only; the authoritative hand, wallet and
// betting protocol may already have completed. No hidden shoe is accessed.
class RunoutStage {
    using Snapshot=Phase2::Snapshot;
    std::optional<Snapshot> raw_,skippedReceipt_;
    std::array<int,4> frozenStacks_{};
    int count_=0;
    bool running_{},showOpponents_{};
    float readable_{};
    static constexpr bool active(Street s){return s>=Street::Preflop&&s<=Street::River;}
    static Street street(int count){return count==0?Street::Preflop:count<=3?Street::Flop:count==4?Street::Turn:Street::River;}
    static int nextBoard(int count){return count<3?3:std::min(5,count+1);}
    Snapshot masked(bool visual)const{
        auto s=*raw_;
        if(!running_)return s;
        s.boardCount=std::min(count_,s.boardCount);
        for(unsigned i=static_cast<unsigned>(s.boardCount);i<s.board.size();++i)s.board[i]={};
        s.street=visual&&showOpponents_?Street::Complete:street(count_);
        s.showdown=visual&&showOpponents_&&raw_->showdown;
        s.actor=-1;s.toCall=s.minRaiseTo=s.raiseToMax=0;s.canRaise=false;s.countdownSeconds=0;
        s.pot=std::accumulate(s.committedByStool.begin(),s.committedByStool.end(),0);
        for(unsigned i=0;i<s.players.size();++i){auto& p=s.players[i];p.payout=0;p.stack=frozenStacks_[i];
            if(!s.showdown || p.folded || !p.inHand)p.revealed={};}
        return s;
    }
public:
    static constexpr float readableSeconds=.85f;
    bool running()const{return running_;}
    std::optional<Snapshot> raw()const{return raw_;}
    std::optional<Snapshot> hud()const{return raw_?std::optional{masked(false)}:std::nullopt;}
    std::optional<Snapshot> visual()const{return raw_?std::optional{masked(true)}:std::nullopt;}
    bool accept(const Snapshot& s,bool knownLive=false){
        if(raw_ && (s.handId<raw_->handId || (s.handId==raw_->handId && s.revision<raw_->revision)))return false;
        const bool same=raw_ && s.handId==raw_->handId;
        if(raw_ && running_ && s.handId>raw_->handId && raw_->recipient==s.recipient)skippedReceipt_=raw_;
        if(same && running_ && s.street==Street::Complete){raw_=s;return true;}
        const bool stage=s.street==Street::Complete && s.showdown && s.boardCount==5 &&
            ((same && active(raw_->street)) || knownLive);
        if(stage) {
            running_=true;showOpponents_=false;readable_=0;
            count_=same&&active(raw_->street)?std::clamp(raw_->boardCount,0,5):0;
            for(unsigned i=0;i<4;++i){
                if(same){
                    const int stool=s.players[i].handStool;
                    const int delta=Phase2::validPeer(stool)?std::max(0,s.committedByStool[stool]-raw_->committedByStool[stool]):0;
                    frozenStacks_[i]=std::max(0,raw_->players[i].stack-delta);
                }else frozenStacks_[i]=std::max(0,s.players[i].stack-s.players[i].payout);
            }
        } else {running_=false;showOpponents_=false;readable_=0;count_=s.boardCount;}
        raw_=s;return true;
    }
    // Call only with actual card-render readiness. Lag does not skip a stage.
    bool tick(float dt,bool visibleCardsSettled){
        if(!running_ || !std::isfinite(dt) || dt<=0 || !visibleCardsSettled)return false;
        readable_+=std::min(dt,.25f);
        if(readable_<readableSeconds)return false;
        readable_=0;
        if(count_<5)count_=nextBoard(count_);
        else if(!showOpponents_)showOpponents_=true;
        else running_=false;
        return true;
    }
    std::optional<Snapshot> takeSkippedReceipt(){auto out=skippedReceipt_;skippedReceipt_.reset();return out;}
    void clear(){*this={};}
};
}
