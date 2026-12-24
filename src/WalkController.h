#pragma once
#include <glm/glm.hpp>
#include "RoomProps.h"
#include <cmath>
#include <algorithm>

namespace Poker3D {
struct WalkController {
    glm::vec3 eye;
    float halfWidth, halfDepth;
    glm::vec3 velocity{0.f};

    bool usable(glm::vec3 p) const {
        constexpr float radius = .20f;
        if (std::abs(p.x) > halfWidth-radius || std::abs(p.z) > halfDepth-radius) return false;
        for (const auto& prop : roomProps) if (prop.blocksWalk(p,radius)) return false;
        // Match the table's capsule silhouette. This is controller-only
        // clearance, not a general rigid body or chair collider.
        const float dx = p.x - std::clamp(p.x, -.67f, .67f);
        return dx*dx + p.z*p.z >= (.58f+radius)*(.58f+radius);
    }

    // A brief positional reaction, independent of input velocity or jump.
    // Move incrementally with the same per-axis walls/booths/table clearance.
    glm::vec2 shove(glm::vec2 displacement) {
        const float length=glm::length(displacement);
        if(!std::isfinite(length) || length<=.0001f) return {};
        displacement*=std::min(1.f,.30f/length);
        constexpr unsigned steps=8;
        const auto step=displacement/static_cast<float>(steps);
        const auto before=eye;
        for(unsigned i=0;i<steps;++i) {
            const auto x=eye+glm::vec3(step.x,0,0);
            if(usable(x)) eye=x;
            const auto z=eye+glm::vec3(0,0,step.y);
            if(usable(z)) eye=z;
        }
        return {eye.x-before.x,eye.z-before.z};
    }

    void step(float dt, float yawDegrees, float forward, float lateral,
              float speed, bool airborne = false) {
        dt = std::clamp(dt,0.f,.05f);
        if (dt <= 0.f) return;
        const float yaw = glm::radians(yawDegrees);
        const glm::vec3 facing{std::cos(yaw),0,std::sin(yaw)};
        const glm::vec3 right{-facing.z,0,facing.x};
        glm::vec3 wish = facing*forward + right*lateral;
        const float input = glm::length(wish);
        const bool steering = input > .001f;
        if (steering) wish /= input;

        // Don't apply ground friction in the air. Steer at a reduced rate,
        // without capping a running jump to walk speed when Shift is released.
        if (!airborne || steering) {
            const float current = glm::length(velocity);
            const float cap = airborne ? std::max(speed,current) : speed;
            const float accel = airborne ? 3.8f : steering ? 23.f : 18.f;
            const auto target = wish*(steering ? cap*std::min(input,1.f) : 0.f);
            const auto diff = target-velocity;
            const float gap = glm::length(diff);
            if (gap > .0001f) velocity += diff*std::min(1.f,accel*dt/gap);
            else velocity = target;
        }

        const auto d = velocity*dt;
        const glm::vec3 xNext = eye + glm::vec3(d.x,0,0);
        if (usable(xNext)) eye = xNext;
        else velocity.x = 0.f;
        const glm::vec3 zNext = eye + glm::vec3(0,0,d.z);
        if (usable(zNext)) eye = zNext;
        else velocity.z = 0.f;
    }
};
}