#pragma once
#include "CardMotion.h"

namespace Poker3D::Baccarat {
enum class WagerPhase { Open, Settled };
class ChipMotion {
public:
    static constexpr unsigned stackCapacity=8, choices=3, slots=stackCapacity*choices;
    using Totals=std::array<unsigned,choices>;
    using Poses=std::array<CardMotion::Pose,choices>;
    struct Sample {CardMotion::Pose pose{}; bool visible{};};
private:
    struct Token {
        CardMotion::Pose from{},to{};
        float age{},duration{};
        bool show{},keep{},hold{};
    };
    std::array<Token,slots> tokens_{};
    CardMotion::Stamp stamp_{};
    Totals placed_{};
    WagerPhase phase_=WagerPhase::Open;

    static Sample sample(const Token& m) {
        if(!m.show) return {};
        if(m.age<0.f) return {m.from,m.hold};
        if(m.duration<=0.f || m.age>=m.duration) return {m.to,m.keep};
        return {CardMotion::interpolate(m.from,m.to,m.age/m.duration,.045f),true};
    }
public:
    void clear(){*this={};}
    static constexpr unsigned count(unsigned amount,unsigned step) {
        return step ? std::min(stackCapacity,amount/step+(amount%step!=0)) : 0;
    }
    bool observe(CardMotion::Stamp stamp,WagerPhase phase,const Totals& stakes,const Totals& returns,
                 const Poses& spots,const Poses& wallet,CardMotion::Pose house,
                 unsigned step,float chipHeight) {
        if(!stamp.round || !stamp.revision || (stamp_.round && (stamp.round<stamp_.round ||
           (stamp.round==stamp_.round && stamp.revision<=stamp_.revision)))) return false;
        const bool baseline=!stamp_.round;
        if(stamp_.round && stamp.round!=stamp_.round){
            // Waiting for another bet must not cut off a chip already in return flight.
            // The renderer has a dedicated spend/return slot per stack position.
            placed_={};
        }
        if(phase==WagerPhase::Settled && (baseline || (phase_==phase && stamp.round==stamp_.round))) {
            stamp_=stamp;phase_=phase;
            return true;
        }
        for(unsigned i=0;i<choices;++i) {
            const unsigned wanted=phase==WagerPhase::Open?count(stakes[i],step):0;
            const unsigned prior=placed_[i];
            for(unsigned j=0;j<stackCapacity;++j){
                auto& m=tokens_[i*stackCapacity+j];
                auto top=spots[i];top.y+=chipHeight*float(j);
                auto pocket=wallet[i];pocket.x+=.016f*float(i);pocket.y+=.002f*float(j);
                if(j<wanted && j>=prior){
                    m=baseline?Token{top,top,0,0,true,true}:
                        Token{pocket,top,-.030f*float(j-prior),.30f,true,true};
                } else if(j>=wanted && j<prior) {
                    const auto live=sample(m);
                    const bool refund=phase==WagerPhase::Open || returns[i]>0;
                    auto to=refund?pocket:house;
                    to.x+=.009f*float(i);to.y+=.002f*float(j);
                    const float delay=(phase==WagerPhase::Settled?.68f:0.f)+.028f*float(j);
                    m={live.visible?live.pose:top,to,-delay,.34f,true,false,live.visible};
                }
            }
            placed_[i]=wanted;
        }
        phase_=phase;stamp_=stamp;
        return true;
    }
    void tick(float dt){
        if(!std::isfinite(dt) || dt<=0) return;
        for(auto& m:tokens_) if(m.show && m.duration>0.f){
            m.age+=std::min(dt,.25f);
            if(m.age>=m.duration){m.duration=0;m.show=m.keep;}
        }
    }
    Sample sample(unsigned slot)const {return slot<slots?sample(tokens_[slot]):Sample{};}
};
}