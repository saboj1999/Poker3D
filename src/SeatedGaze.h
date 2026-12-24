#pragma once
#include "PokerWire.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace Poker3D {
struct SeatedGaze {
    float yaw{},pitch{}; // Radians relative to the seat's +Z facing direction.
    static constexpr float maxYaw=1.0471975512f, maxUp=.6108652382f, maxDown=.8726646260f;
    static SeatedGaze fromView(float cameraYawDegrees,float cameraPitchDegrees,float seatYaw) {
        if(!std::isfinite(cameraYawDegrees) || !std::isfinite(cameraPitchDegrees) || !std::isfinite(seatYaw)) return {};
        const auto worldYaw=glm::radians(90.f-std::remainder(cameraYawDegrees,360.f));
        return {std::clamp(std::remainder(worldYaw-seatYaw,2.f*std::numbers::pi_v<float>),-maxYaw,maxYaw),
                std::clamp(glm::radians(cameraPitchDegrees),-maxDown,maxUp)};
    }
    Net::SeatLook encode() const {
        const auto q=[](float angle,float scale) {
            if(!std::isfinite(angle)) return std::int8_t{};
            return static_cast<std::int8_t>(std::lround(127.f*std::clamp(angle/scale,-1.f,1.f)));
        };
        return {q(yaw,maxYaw),q(pitch,pitch<0.f ? maxDown : maxUp)};
    }
    static SeatedGaze decode(Net::SeatLook axes) {
        if(axes.yaw<-127 || axes.pitch<-127) return {};
        return {static_cast<float>(axes.yaw)*maxYaw/127.f,
                static_cast<float>(axes.pitch)*(axes.pitch<0 ? maxDown : maxUp)/127.f};
    }
    glm::mat4 headOnly(glm::mat4 base) const {
        const glm::vec3 pivot(0.f,1.292f,0.f);
        auto m=glm::translate(base,pivot);
        m=glm::rotate(m,yaw,glm::vec3(0,1,0));
        m=glm::rotate(m,-pitch,glm::vec3(1,0,0));
        return glm::translate(m,-pivot);
    }
};
}
