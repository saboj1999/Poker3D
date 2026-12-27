#pragma once
#include <algorithm>
#include <string>
#include <utility>

namespace Poker3D {
// Presentation time only. Tokens describe events, never formatted countdowns.
class TableHudFade {
    std::string token_;
    double revealed_=0;
    bool seen_=false;
public:
    static constexpr double holdSeconds=4.0, fadeSeconds=1.0;
    void observe(std::string token,double now) {
        if(!seen_ || token!=token_) { token_=std::move(token);revealed_=now;seen_=true; }
    }
    float coverage(double now,bool required=false,double lifetime=holdSeconds+fadeSeconds) const {
        if(required || !seen_) return 1.f;
        return static_cast<float>(std::clamp(1.0-(now-revealed_-(lifetime-fadeSeconds))/fadeSeconds,0.0,1.0));
    }
};
}
