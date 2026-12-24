#pragma once

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace Poker3D {
class ZoomEyes {
public:
    void step(float dt,float intensity) noexcept {
        if(!std::isfinite(dt)) return;
        const float target=std::isfinite(intensity)?std::clamp(intensity,0.f,1.f):0.f;
        const float alpha=1.f-std::exp(-17.f*std::clamp(dt,0.f,.05f));
        amount_+=alpha*(target-amount_);
        if(std::abs(target-amount_)<.002f) amount_=target;
    }
    void reset() noexcept { amount_=0.f; }
    float amount() const noexcept { return amount_; }
    glm::mat4 atSocket(const glm::mat4& head,glm::vec3 socket) const {
        const auto mounted=glm::translate(head,socket);
        return glm::scale(mounted,glm::vec3(1.f)+amount_*glm::vec3(.14f,.42f,.09f));
    }
private:
    float amount_{};
};
}
