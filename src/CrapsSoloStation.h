#pragma once
#include "CrapsSoloHost.h"
#include <array>
#include <optional>
#include <string>

namespace Poker3D::CrapsSolo {
// Shared controller for the actual standing table (and future independent
// cabinet presentation). Only the local authority supplies eligibility/RNG.
struct Keys {
    bool enter{},leave{},increase{},decrease{},pass{},dont{},undo{},roll{};
    std::array<bool,8> bits()const{return {enter,leave,increase,decrease,pass,dont,undo,roll};}
};
inline const char* statusText(CrapsRound::Status value) {
    using S=CrapsRound::Status;
    switch(value){
    case S::Applied:return "Confirmed";
    case S::Locked:return "Point ON - wagers locked";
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
    std::array<bool,8> previous_{};
    std::optional<unsigned> stand_;
    unsigned denomination_=1;
    bool enterFence_{};
    std::string notice_;
public:
    explicit Station(WalletOwner& wallet):host_(wallet){}
    bool active()const{return stand_.has_value();}
    bool busy()const{return host_.busy();}
    bool consumeEnter() const{return active()||enterFence_;}
    unsigned amount()const{return CrapsRound::denominations[denomination_];}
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
                host_.leave();stand_.reset();
                enterFence_=keys.enter;
                return;
            }
        } else {
            if(permitted && near && *near<CrapsRound::seats && aimed && edge[0] && host_.claim(true)){
                stand_=near;
                enterFence_=true;
                notice_=host_.reservedGross()?"Resume your earlier roll":"Choose a line, then roll";
            }
            return; // never place/roll on the claim frame
        }
        using namespace CrapsRound;
        if(edge[2] && !edge[3] && denomination_+1<denominations.size())++denomination_;
        if(edge[3] && !edge[2] && denomination_>0)--denomination_;
        const unsigned actions=unsigned(edge[4])+unsigned(edge[5])+unsigned(edge[6])+unsigned(edge[7]);
        if(actions!=1)return; // ambiguous simultaneous money actions ignored
        const auto v=host_.state().version();
        const auto result=edge[4]?host_.place(v,Side::Pass,amount(),true,otherGross):
            edge[5]?host_.place(v,Side::DontPass,amount(),true,otherGross):
            edge[6]?host_.undo(v,true,otherGross):
            host_.roll(v,true,otherGross,std::forward<Draw>(draw));
        notice_=statusText(result);
        if(result==Status::Applied && edge[7]){
            const auto& round=host_.state();
            if(round.point())notice_="Point "+std::to_string(round.point())+" ON - roll again";
            else {
                const auto& payout=round.lastResult().payouts[0];
                notice_=payout.net>0?"Win +"+std::to_string(payout.net):
                    payout.net<0?"Loss "+std::to_string(payout.net):"Even / push";
            }
        }
    }
};
}
