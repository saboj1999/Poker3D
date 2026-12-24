#pragma once
#include <chrono>
#include <cstdint>
#include "GameAudio.h"

namespace Poker3D {

// A street change can give the same seat a fresh turn in heads-up poker.
// Do not key this on snapshot revisions: unrelated updates must not chime.
class LocalTurnEdge {
    bool active_{};
    int street_{};
public:
    bool observe(bool acting, int street) noexcept {
        const bool entered=acting && (!active_ || street!=street_);
        active_=acting;
        street_=street;
        return entered;
    }
    void reset() noexcept { active_=false; }
};

// Notification timing uses wall time rather than the clamped simulation step.
class LocalTurnNotice {
    LocalTurnEdge edge_;
public:
    using Clock = std::chrono::steady_clock;
    static constexpr auto duration = std::chrono::milliseconds(2000);

    bool observe(bool acting, int street, Clock::time_point now=Clock::now()) noexcept {
        const bool entered=edge_.observe(acting,street);
        if(entered) until_=now+duration;
        if(!acting) until_=Clock::time_point::min();
        return entered;
    }
    bool visible(Clock::time_point now=Clock::now()) const noexcept { return now<until_; }
    void reset() noexcept { edge_.reset(); until_=Clock::time_point::min(); }
private:
    Clock::time_point until_=Clock::time_point::min();
};

inline void playLocalTurnCue() noexcept { playEffect("turn"); }
} // namespace Poker3D
