#pragma once
#include "BaccaratChipMotion.h"
#include "BlackjackCardLayout.h"

namespace Poker3D {
namespace BlackjackWagers {
using Totals=Baccarat::ChipMotion::Totals;
inline constexpr unsigned count(unsigned stake) {
    // This is a capped representative stack. Doubling any legal stake always
    // adds a visible token; the wallet and HUD continue to hold the exact amount.
    unsigned n=0;
    for(;stake>1;stake>>=1) ++n;
    return std::min(n,Baccarat::ChipMotion::stackCapacity);
}
class Motion {
    using Poses=Baccarat::ChipMotion::Poses;
    Baccarat::ChipMotion motion_;
    CardMotion::Stamp last_{};
    std::uint64_t revision_{};
    Totals settled_{};
    Poses spots_{},wallet_{};
    float countdown_=-1.f;
    static constexpr CardMotion::Pose house{.48f,BlackjackCards::feltHeight+.026f,-.27f,.4f};
    static constexpr float chipT=.0034f;
public:
    void clear(){*this={};}
    bool observe(CardMotion::Stamp stamp,unsigned seat,Totals stakes,const Totals& returns,bool result){
        if(seat>=BlackjackCards::seats.size() || !stamp.round || !stamp.revision ||
           (last_.round && (stamp.round<last_.round ||
           (stamp.round==last_.round && stamp.revision<=last_.revision)))) return false;
        const bool first=!last_.round;
        if(last_.round!=stamp.round) {
            if(countdown_>0.f)
                motion_.observe({last_.round,++revision_},Baccarat::WagerPhase::Settled,{},settled_,
                    spots_,wallet_,house,1,chipT);
            countdown_=-1.f;
        }
        // Once a result has been queued/posted, another result snapshot must not
        // reintroduce the spent stake at this table.
        if(stamp.round==last_.round && result && countdown_>=0.f) {last_=stamp;return true;}
        last_=stamp;
        const auto& a=BlackjackCards::seats.at(seat);
        for(unsigned j=0;j<2;++j) {
            // Wagers keep their authored anchors; card layout is independent.
            const float sideways=j?.105f:-.024f;
            spots_[j]={a.first.x-.113f*a.inward.x+sideways*a.right.x,
                BlackjackCards::feltHeight+BlackjackCards::lift+.001f,
                a.first.z-.113f*a.inward.z+sideways*a.right.z,0.f};
            wallet_[j]=spots_[j];
            wallet_[j].x-=.16f*a.inward.x;wallet_[j].z-=.16f*a.inward.z;
            wallet_[j].y+=.03f;wallet_[j].yaw=.6f;
            stakes[j]=count(stakes[j]);
        }
        if(first && result)
            motion_.observe({stamp.round,++revision_},Baccarat::WagerPhase::Settled,{},{},
                spots_,wallet_,house,1,chipT);
        else
            motion_.observe({stamp.round,++revision_},Baccarat::WagerPhase::Open,stakes,{},
                spots_,wallet_,house,1,chipT);
        if(result){settled_=returns;countdown_=first?0.f:.38f;}
        return true;
    }
    void tick(float dt){
        if(!std::isfinite(dt) || dt<=0.f) return;
        dt=std::min(dt,.25f);
        motion_.tick(dt);
        if(countdown_>0.f){
            countdown_=std::max(0.f,countdown_-dt);
            if(countdown_==0.f)
                motion_.observe({last_.round,++revision_},Baccarat::WagerPhase::Settled,{},settled_,
                    spots_,wallet_,house,1,chipT);
        }
    }
    Baccarat::ChipMotion::Sample sample(unsigned slot) const {return motion_.sample(slot);}
};
}
}
