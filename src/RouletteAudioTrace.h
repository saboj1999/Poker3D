#pragma once
#include "ItemAudioSpatial.h"
#include <array>
#include <cstdint>
#include <numbers>

namespace Poker3D::RouletteAudio {
enum class Stage { Idle, Roll, Result };
enum class Cue : unsigned { Release, Contact, Pocket, Count };
constexpr unsigned cueCount=static_cast<unsigned>(Cue::Count);
struct State {
    bool audible{};
    float speed{},left{},right{};
    std::array<std::uint16_t,cueCount> events{};
};

class Trace {
    std::uint64_t round_{};
    Stage phase_{};
    bool inside_=false,haveBall_=false;
    ItemAudio::Point previous_{};
    float speed_{},priorRadius_{},contactWait_{};
    unsigned contactCount_{};
    std::uint16_t priorSegment_{};
    State out_{};
    static constexpr float tau=2.f*std::numbers::pi_v<float>;
    void cue(Cue c) {++out_.events[static_cast<unsigned>(c)];}
public:
    const State& state() const {return out_;}
    const State& update(bool inside,std::uint64_t round,Stage phase,ItemAudio::Point ball,
                        float rotorYaw,ItemAudio::Point source,ItemAudio::Point ear,float listenerYaw,float dt) {
        const bool valid=std::isfinite(ball.x) && std::isfinite(ball.y) && std::isfinite(ball.z) &&
                         std::isfinite(rotorYaw) && std::abs(ball.x)<1.f && std::abs(ball.z)<1.f;
        const bool newRound=round_!=round;
        const bool livePrevious=inside_ && !newRound && phase_==Stage::Roll && haveBall_;
        const auto spatial=inside && valid?ItemAudio::gains(ear,source,listenerYaw,.67f):ItemAudio::StereoGains{};
        out_.audible=spatial.left>0.f || spatial.right>0.f;
        out_.left=spatial.left;out_.right=spatial.right;
        dt=std::isfinite(dt)?std::clamp(dt,0.f,.10f):0.f;
        if(newRound || phase!=Stage::Roll || !inside || !valid) {
            speed_=0.f;contactWait_=0.f;contactCount_=0;haveBall_=false;
        }
        if(phase==Stage::Roll && valid && inside) {
            const float radius=std::hypot(ball.x,ball.z);
            const float relative=std::remainder(std::atan2(ball.x,ball.z)-rotorYaw,tau);
            const auto segment=static_cast<std::uint16_t>((relative+tau*.5f)*38.f/tau);
            if(!livePrevious) {
                speed_=(radius>.34f?2.35f:radius>.25f?1.f:.35f);
                contactWait_=.13f;
                if(out_.audible && inside_ && round && phase_!=Stage::Roll) cue(Cue::Release);
            } else {
                if(dt>.0005f) {
                    const float delta=std::hypot(ball.x-previous_.x,ball.z-previous_.z);
                    const auto velocity=std::clamp(delta/dt,0.f,3.0f);
                    speed_+=(velocity-speed_)*std::min(1.f,dt*9.f);
                }
                contactWait_=std::max(0.f,contactWait_-dt);
                // Audible indications of the visible ball dropping off the rim and
                // travelling over the fret area. Presentation only, never physics.
                const bool band=(priorRadius_>=.32f && radius<.32f) ||
                                (priorRadius_>=.255f && radius<.255f);
                const bool crossing=radius<.29f && speed_>.065f && segment!=priorSegment_;
                if(out_.audible && contactCount_<7 && contactWait_==0.f && (band || crossing)) {
                    cue(Cue::Contact);++contactCount_;contactWait_=.115f+(.17f/(speed_+.35f));
                }
            }
            previous_=ball;priorRadius_=radius;priorSegment_=segment;haveBall_=true;
        } else if(phase==Stage::Result && livePrevious && out_.audible) cue(Cue::Pocket);
        out_.speed=phase==Stage::Roll && inside && valid?speed_:0.f;
        phase_=phase;round_=round;inside_=inside;
        return out_;
    }
};
}
