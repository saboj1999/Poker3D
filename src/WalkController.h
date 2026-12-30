#pragma once
#include <glm/glm.hpp>
#include "GrandStations.h"
#include "ReserveCashier.h"
#include "JukeboxStations.h"
#include "PlayerColliderDebug.h"
#include "ChairCollisions.h"
#include "CrapsPreview.h"
#include "PinballPlacement.h"
#include "CasinoArcadePlacement.h"
#include "BubblePreview.h"
#include "BubbleMultiPlacement.h"
#include <cmath>
#include <algorithm>
#include <optional>

namespace Poker3D {
struct WalkController {
    glm::vec3 eye;
    float halfWidth, halfDepth;
    glm::vec3 velocity{0.f};
    std::optional<glm::vec3> secondTable;
    bool (*roomNavigation)(glm::vec3)=nullptr;
    glm::vec3 (*roomTravel)(glm::vec3 eye, glm::vec3 delta)=nullptr;
    std::optional<glm::vec3> (*roomSupport)(glm::vec3 eye, glm::vec3 candidate)=nullptr;
    std::span<const ChairCollisions::Box> chairs{};
    bool grandStations=false;
    bool serviceFixtures=true;
    bool crapsPreview=false;
    bool pinballPreview=false;
    bool bubblePreview=false;
    bool pinballOnline=false;
    bool arcadePreview=false;
    bool bubbleMultiPreview=false;

    bool usable(glm::vec3 p) const {
        constexpr float radius = PlayerColliderDebug::controllerRadius;
        if(roomNavigation) {
            if(!roomNavigation(p)) return false;
        } else if (std::abs(p.x) > halfWidth-radius || std::abs(p.z) > halfDepth-radius) return false;
        return clearGroundProps(p);
    }

    bool clearGroundProps(glm::vec3 p) const {
        constexpr float radius = .20f;
        if(serviceFixtures) {
        const auto booths=GrandStations::layout(grandStations);
        for(unsigned i=0;i<booths.size();++i)
            if(i%3!=GrandStations::Jukebox && !grandStations &&
               booths[i].blocksWalk(p,radius)) return false;
        if(grandStations && ServiceQueues::blocksAtFloor(p,0.f,radius)) return false;
        if(!clearJukeboxes(p)) return false;
        }
        if(bubbleMultiPreview && p.y<1.50f && (BubbleMultiPlacement::blocksFeet(BubbleMultiMachine::Id::Crown,true,{p.x,0.f,p.z})||
           BubbleMultiPlacement::blocksFeet(BubbleMultiMachine::Id::Personal,true,{p.x,0.f,p.z})))return false;
        if(CasinoArcade::blocksWalk(arcadePreview,p) || ChairCollisions::blocks(chairs,p) || (pinballOnline?PinballPlacement::blocksOnlineWalk(pinballPreview,p):PinballPlacement::blocksWalk(pinballPreview,p)) || (p.y<1.50f && (CrapsPreview::blocksFeet(crapsPreview,{p.x,0.f,p.z})||BubblePreview::blocksFeet(bubblePreview,{p.x,0.f,p.z})))) return false;
        // Match the table's capsule silhouette. This is controller-only
        // clearance, not a general rigid body or chair collider.
        const auto clearOfTable=[&](glm::vec3 local) {
            const float dx=local.x-std::clamp(local.x,-.67f,.67f);
            return dx*dx+local.z*local.z >= (.58f+radius)*(.58f+radius);
        };
        return clearOfTable(p) && (!secondTable || clearOfTable(p-*secondTable));
    }

    bool clearJukeboxes(glm::vec3 p) const {
        if(!serviceFixtures) return true;
        for(const auto& source:JukeboxStations::layout(grandStations))
            if(JukeboxStations::blocksWalk(source,p,.20f)) return false;
        return true;
    }

    std::optional<glm::vec3> chairEgress(glm::vec3 anchor,glm::vec3 approach,bool endSeat=false) const {
        // Return to the valid approach if available. Ordinary chairs'
        // aisle is +Z; the roulette end stool's aisle is +X. Check
        // offsets in the actual seat's local outward direction.
        const auto delta=glm::vec2(approach.x-anchor.x,approach.z-anchor.z);
        if(glm::dot(delta,delta)<=1.5f*1.5f && usable(approach)) return approach;
        for(const float z : {.54f,.64f,.80f,.98f})
            for(const float x : {0.f,-.34f,.34f,-.60f,.60f}) {
                const auto candidate=anchor+(endSeat?glm::vec3(z,0,-x):glm::vec3(x,0,z));
                if(usable(candidate)) return candidate;
            }
        return {};
    }

    bool supportedStep(glm::vec3 candidate) {
        if(roomSupport && !roomTravel) {
            const auto supported=roomSupport(eye,candidate);
            if(!supported || !clearJukeboxes(*supported) ||
               (grandStations && serviceFixtures &&
                ServiceQueues::blocksAtFloor(*supported,supported->y-PlayerColliderDebug::standingGuide)) ||
               (grandStations && serviceFixtures &&
                std::abs(supported->y-eye.y)<.08f &&
                ServiceQueues::blocksAtFloor(eye,*supported,supported->y-PlayerColliderDebug::standingGuide)) ||
               (supported->y<=1.49f && !clearGroundProps(*supported))) return false;
            eye=*supported;
            return true;
        }
        if(!usable(candidate)) return false;
        eye=candidate;
        return true;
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
            if(roomTravel) {
                eye=roomTravel(eye,glm::vec3(step.x,0.f,step.y));
                continue;
            }
            const auto x=eye+glm::vec3(step.x,0,0);
            supportedStep(x);
            const auto z=eye+glm::vec3(0,0,step.y);
            supportedStep(z);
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
        if(roomTravel) {
            const auto next=roomTravel(eye,d);
            if(std::abs(next.x-eye.x)<.00001f) velocity.x=0.f;
            if(std::abs(next.z-eye.z)<.00001f) velocity.z=0.f;
            eye=next;
            return;
        }
        const glm::vec3 xNext = eye + glm::vec3(d.x,0,0);
        if (!supportedStep(xNext)) velocity.x = 0.f;
        const glm::vec3 zNext = eye + glm::vec3(0,0,d.z);
        if (!supportedStep(zNext)) velocity.z = 0.f;
    }
};
}