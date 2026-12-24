#pragma once
#include <algorithm>

namespace Poker3D {
class JumpController {
public:
    enum class Phase { Grounded, Takeoff, Fall, Land };
    static constexpr float apexHeight = .70f;
    static constexpr float halfFlight = .37f;
    static constexpr float landingSeconds = 7.f/30.f;

    void step(float dt, bool held, bool seated) {
        const bool pressed = held && !wasHeld;
        wasHeld = held;
        dt = std::clamp(dt,0.f,.05f);
        if (seated) return;
        if (current == Phase::Grounded) {
            if (!pressed) return;
            current = Phase::Takeoff;
            timer = 0.f;
        }
        timer += dt;
        if (current == Phase::Land) {
            if (timer >= landingSeconds) { current = Phase::Grounded; timer = 0.f; }
            return;
        }
        if (timer >= 2.f*halfFlight) {
            current = Phase::Land;
            timer -= 2.f*halfFlight;
        } else {
            current = timer < halfFlight ? Phase::Takeoff : Phase::Fall;
        }
    }

    Phase phase() const { return current; }
    bool canSit() const { return current == Phase::Grounded; }
    float height() const {
        if (current != Phase::Takeoff && current != Phase::Fall) return 0.f;
        const float t = timer/halfFlight;
        return apexHeight*t*(2.f-t);
    }
    float progress() const {
        switch (current) {
        case Phase::Takeoff: return timer/halfFlight;
        case Phase::Fall: return (timer-halfFlight)/halfFlight;
        case Phase::Land: return timer/landingSeconds;
        default: return 0.f;
        }
    }
private:
    Phase current = Phase::Grounded;
    float timer = 0.f;
    bool wasHeld = false;
};
} // namespace Poker3D
