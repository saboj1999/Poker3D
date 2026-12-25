#pragma once
#include "PokerAudioEvent.h"
#include "PokerWire.h"
#include <chrono>

namespace Poker3D {
inline constexpr float footstepGain=.72f; // -2.9 dB, local and remote
inline float remoteFootstepGain(float distance) noexcept {
    if(!std::isfinite(distance) || distance<0.f) return 0.f;
    const float range=std::clamp((10.f-distance)/8.f,0.f,1.f);
    return footstepGain*range*range;
}

class RemoteFootsteps {
    using Clock=std::chrono::steady_clock;
    struct Peer {
        StepSound stride;
        Net::Pose previous{};
        Clock::time_point lastMovement{};
    };
    std::array<Peer,Net::capacity> peers_{};
public:
    struct Cue { std::string_view clip{}; float gain{}; };
    void reset() noexcept { peers_={}; }

    // Observe already admitted poses, after authoritative seating and scene filtering.
    // Call at render cadence; identical network samples never advance the stride.
    Cue observe(unsigned peer,const Net::Pose& pose,float listenerDistance,Clock::time_point now,
                bool locomoting,bool sprinting) noexcept {
        if(peer>=peers_.size()) return {};
        auto& p=peers_[peer];
        if(!pose.active || !locomoting || !std::isfinite(pose.x) ||
           !std::isfinite(pose.y) || !std::isfinite(pose.z)) {
            p={};
            return {};
        }
        if(!p.previous.active || p.previous.scene!=pose.scene) {
            p={};
            p.previous=pose;
            p.lastMovement=now;
            return {};
        }
        const auto distance=std::hypot(pose.x-p.previous.x,pose.z-p.previous.z);
        const float elevation=std::abs(pose.y-p.previous.y);
        if(distance<.001f && elevation<.001f) return {};
        const auto elapsed=now-p.lastMovement;
        using namespace std::chrono_literals;
        if(elapsed>350ms || elevation>.65f || distance>1.20f) {
            p.stride.reset();
            p.previous=pose;
            p.lastMovement=now;
            return {};
        }
        if(distance<.001f) return {};
        p.previous=pose;
        p.lastMovement=now;
        const auto clip=p.stride.observe(distance,true,false,sprinting);
        const float gain=remoteFootstepGain(listenerDistance);
        return gain>.001f ? Cue{clip,gain} : Cue{};
    }
};
}
