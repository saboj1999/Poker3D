#pragma once
#include <algorithm>

namespace Poker3D {
class ChipContactGate {
    float felt_{},chip_{};
public:
    struct Cues { bool felt{},chip{}; };
    void advance(float dt) noexcept {
        felt_=std::max(0.f,felt_-dt);
        chip_=std::max(0.f,chip_-dt);
    }
    Cues consume(float felt,float chip,bool audible) noexcept {
        const bool f=felt>.34f && felt_<=0.f;
        const bool c=chip>.18f && chip_<=0.f;
        if(f) felt_=.14f;
        if(c) chip_=.105f;
        return {f && audible,c && audible};
    }
};
}
