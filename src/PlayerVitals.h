#pragma once
#include <algorithm>
#include <cmath>

namespace Poker3D {
struct PlayerVitals {
    static constexpr float maximum=100.f, sprintDrain=1.f, staminaRegen=19.f,
                           regenDelay=.65f, restartThreshold=25.f;
    void respawn() noexcept {health_=maximum;stamina_=maximum;delay_=0.f;exhausted_=false;}
    float health() const noexcept { return health_; }
    void syncHealth(float value) noexcept {
        if(std::isfinite(value)) health_=std::clamp(value,0.f,maximum);
    }
    float stamina() const noexcept { return stamina_; }
    bool exhausted() const noexcept { return exhausted_; }
    void damage(float amount) noexcept {
        if(std::isfinite(amount) && amount>0.f) health_=std::max(0.f,health_-amount);
    }
    void heal(float amount) noexcept {
        if(std::isfinite(amount) && amount>0.f) health_=std::min(maximum,health_+amount);
    }
    // Only grounded, eligible movement consumes stamina. The walk controller
    // retains responsibility for accelerating/decelerating between speeds.
    bool step(float seconds,bool sprintRequested,bool hasIntent,bool movementEligible,
              bool grounded) noexcept {
        if(!std::isfinite(seconds) || seconds<=0.f) return false;
        const float dt=std::min(seconds,.1f);
        const bool trying=sprintRequested && hasIntent && movementEligible;
        const bool sprinting=trying && !exhausted_ && stamina_>0.f;
        if(sprinting && grounded) {
            delay_=regenDelay;
            stamina_=std::max(0.f,stamina_-sprintDrain*dt);
            if(stamina_==0.f) exhausted_=true;
        } else if(grounded) {
            const float regenTime=std::max(0.f,dt-delay_);
            delay_=std::max(0.f,delay_-dt);
            stamina_=std::min(maximum,stamina_+staminaRegen*regenTime);
            // Releasing sprint prevents automatic bursts while Shift is held.
            if(!sprintRequested && stamina_>=restartThreshold) exhausted_=false;
        }
        return sprinting;
    }
private:
    float health_=maximum, stamina_=maximum, delay_=0.f;
    bool exhausted_=false;
};
}
