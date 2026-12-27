#pragma once
#include <glm/glm.hpp>
#include <cmath>

namespace Poker3D {
// The walking render lens is supplied by the renderer, not by Camera::fov.
// Table modes may override it deliberately; Relax uses ordinary gameplay zoom.
struct CardTableLook {
    float yaw{},pitch{};
    template<class Camera> void capture(const Camera& c) { yaw=c.yaw; pitch=c.pitch; }
    template<class Camera> void restore(Camera& c) const {
        c.yaw=yaw; c.pitch=pitch; c.updateVectors();
    }
    // Build a temporary render camera, never changing the player's recorded
    // position, underlying view or lens. “Up” points away from their chair.
    template<class Camera> static void overhead(Camera& c,glm::vec3 target,glm::vec3 seat,float height) {
        auto away=target-seat;away.y=0.f;
        away=glm::length(away)>.001f?glm::normalize(away):glm::vec3(0.f,0.f,-1.f);
        c.position=target+glm::vec3(0.f,height,0.f);
        c.forward={0.f,-1.f,0.f};c.up=away;c.right=glm::normalize(glm::cross(c.forward,c.up));
        c.yaw=glm::degrees(std::atan2(away.z,away.x));c.pitch=-90.f;
    }
    static bool canApproach(glm::vec3 eye,glm::vec3 facing,glm::vec3 feet,glm::vec3 seat) {
        const glm::vec2 d{feet.x-seat.x,feet.z-seat.z};
        const float horizontal=glm::dot(d,d);
        if(std::abs(feet.y-seat.y)>.42f || horizontal>1.25f*1.25f) return false;
        if(horizontal<=.80f*.80f) return true;
        const auto target=seat+glm::vec3(0,.8f,0)-eye;
        const auto l=glm::length(target);
        return l>.01f && glm::dot(target/l,facing)>=.35f;
    }
    enum class Peek { None, Player, Dealer };
    struct PeekGate {
        bool blockPlayer{},blockDealer{};
        Peek sample(bool allowed,bool player,bool dealer) {
            if(!allowed){blockPlayer=player;blockDealer=dealer;return Peek::None;}
            if(!player) blockPlayer=false;
            if(!dealer) blockDealer=false;
            if(player&&!blockPlayer) return Peek::Player;
            if(dealer&&!blockDealer) return Peek::Dealer;
            return Peek::None;
        }
    };
    static constexpr float lens(bool play,float relaxed,float playFov) {
        return play?playFov:relaxed;
    }
};
}
