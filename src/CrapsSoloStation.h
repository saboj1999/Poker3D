#pragma once
#include "CrapsSoloHost.h"
#include <array>
#include <optional>
#include <string>

namespace Poker3D::CrapsSolo {
// Shared controller for the actual standing table (and future independent
// cabinet presentation). Only the local authority supplies eligibility/RNG.
struct Keys {
    bool enter{},leave{},increase{},decrease{},pass{},dont{},undo{},roll{},left{},right{},place{},remove{},rules{};
    std::array<bool,13> bits()const{return {enter,leave,increase,decrease,pass,dont,undo,roll,left,right,place,remove,rules};}
};
// R is also the existing avatar replay shortcut. A table-owned R never
// leaks to the walking avatar, even if held through leave or focus loss.
class RuleReplayFence {
    bool held_{};
public:
    bool allow(bool tableOwns,bool focused,bool rawR) {
        if(tableOwns)held_=true;
        else if(focused&&!rawR)held_=false;
        return focused&&!held_&&rawR;
    }
};
inline const char* statusText(CrapsRound::Status value) {
    using S=CrapsRound::Status;
    switch(value){
    case S::Applied:return "Confirmed";
    case S::Locked:return "Bet not available now";
    case S::Empty:return "Place a chip first";
    case S::Insufficient:return "Not enough chips";
    case S::BalanceLimit:return "Chip limit reached";
    case S::Stale:return "Round changed";
    case S::Unavailable:return "Table unavailable";
    default:return "Action denied";
    }
}
template<class WalletOwner>
class Station {
    Host<WalletOwner> host_;
    std::array<bool,13> previous_{};
    unsigned rulePage_{};
    std::optional<unsigned> stand_;
    unsigned denomination_=1;
    Bet selected_=Bet::Pass;
    bool enterFence_{};
    std::string notice_;
public:
    explicit Station(WalletOwner& wallet):host_(wallet){}
    bool active()const{return stand_.has_value();}
    bool busy()const{return host_.busy();}
    bool consumeEnter() const{return active()||enterFence_;}
    unsigned amount()const{return CrapsRound::denominations[denomination_];}
    Bet selected()const{return selected_;}
    unsigned rulePage()const{return rulePage_;}
    const auto& state()const{return host_.state();}
    const auto& notice()const{return notice_;}
    auto stand()const{return stand_;}
    template<class Draw>
    void update(Keys keys,bool permitted,std::optional<unsigned> near,bool aimed,std::uint64_t otherGross,Draw&& draw) {
        auto raw=keys.bits(),edge=raw;
        for(std::size_t i=0;i<edge.size();++i)edge[i]=raw[i]&&!previous_[i];
        previous_=raw;
        if(!keys.enter)enterFence_=false;
        if(stand_) {
            if(!permitted||near!=stand_||edge[0]||edge[1]) {
                host_.leave();stand_.reset();rulePage_=0;
                enterFence_=keys.enter;
                return;
            }
        } else {
            if(permitted && near && *near<CrapsRound::seats && aimed && edge[0] && host_.claim(true)){
                stand_=near;
                enterFence_=true;
                notice_=host_.reservedGross()?"Resume your earlier roll":host_.state().point()?"ENTER: free point roll":"Choose a bet, then roll";
            }
            return; // never place/roll on the claim frame
        }
        // Posted rulebook is view-only; opening, browsing and closing never
        // place or roll. Raw edges are still sampled, so held action keys
        // cannot leak when the rules close.
        if(edge[12]) {rulePage_=rulePage_?0:1;return;}
        if(rulePage_) {
            if(edge[8]!=edge[9])rulePage_=edge[8]?(rulePage_+rulePageCount-2)%rulePageCount+1:rulePage_%rulePageCount+1;
            return;
        }
        using namespace CrapsRound;
        if(edge[2] && !edge[3] && denomination_+1<denominations.size())++denomination_;
        if(edge[3] && !edge[2] && denomination_>0)--denomination_;
        auto options=host_.state().menu();
        auto it=std::find(options.begin(),options.end(),selected_);
        if(it==options.end()){selected_=options.front();it=options.begin();}
        if(edge[8]!=edge[9]){
            auto i=static_cast<unsigned>(it-options.begin());
            i=edge[8]?(i+options.size()-1)%options.size():(i+1)%options.size();selected_=options[i];
        }
        const unsigned actions=unsigned(edge[4])+unsigned(edge[5])+unsigned(edge[6])+unsigned(edge[7])+unsigned(edge[10])+unsigned(edge[11]);
        if(actions!=1)return; // ambiguous simultaneous money actions ignored
        if(edge[4])selected_=Bet::Pass;
        if(edge[5])selected_=Bet::DontPass;
        const auto v=host_.state().version();
        const auto result=(edge[4]||edge[5]||edge[10])?host_.placeBet(v,selected_,amount(),true,otherGross):
            edge[6]?host_.undo(v,true,otherGross):
            edge[11]?host_.takeDown(v,selected_,true,otherGross):
            host_.roll(v,true,otherGross,std::forward<Draw>(draw));
        notice_=statusText(result);
        if(result==Status::Applied && edge[7]){
            const auto& round=host_.state();
            const auto& r=round.report();
            if(r.net>0)notice_="Win +"+std::to_string(r.net);
            else if(r.net<0)notice_="Loss "+std::to_string(r.net);
            else if(r.resolvedStake||r.returned)notice_="Even / push";
            else if(round.point())notice_=round.hasWagers()?"Point "+std::to_string(round.point())+" ON - roll again":"ENTER: free point roll";
            else notice_="No bets settled";
            if(r.autoRemoved)notice_+="; cap: place down";
            options=round.menu();
            if(std::find(options.begin(),options.end(),selected_)==options.end())selected_=options.front();
        }
    }
};
}
