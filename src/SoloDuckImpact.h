#pragma once
#include "InteractionBounds.h"
#include <array>
#include <bitset>

namespace Poker3D {
class SoloDuckImpact {
    glm::vec3 previous_;
    std::bitset<4> hit_{};
public:
    struct AvatarTarget { glm::vec3 feet{}; bool active=false; bool seated=false; };
    explicit SoloDuckImpact(glm::vec3 launch) : previous_(launch) {}

    template<class OnStrike>
    void step(glm::vec3 center, float cubeHalf, const std::array<AvatarTarget,4>& targets, OnStrike&& onStrike, unsigned thrower=0) {
        const auto from=previous_;
        previous_=center;
        const auto delta=center-from;
        const float lengthSquared=glm::dot(delta,delta);
        // Ignore idle/settling props and teleports or stale samples.
        if(!(lengthSquared>=.002f*.002f && lengthSquared<=.85f*.85f)) return;
        for(unsigned slot=0;slot<targets.size();++slot) {
            const auto& target=targets[slot];
            if(slot==thrower || !target.active || hit_.test(slot)) continue;
            const auto torso=target.feet+glm::vec3(0.f,target.seated?1.04f:1.16f,0.f);
            const auto half=glm::vec3(.22f,target.seated?.25f:.37f,.22f)+glm::vec3(cubeHalf);
            if(!rayBox(from,delta,torso,half,1.f)) continue;
            hit_.set(slot);
            if constexpr(requires { onStrike(slot,target.seated,delta); })
                onStrike(slot,target.seated,delta);
            else onStrike(slot,target.seated);
        }
    }
};
}
