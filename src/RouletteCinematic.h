#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <glm/glm.hpp>

namespace Poker3D::RouletteCinematic {
struct Pose {
    glm::vec3 position;
    float yaw, pitch, fov;
};
class View {
    float modal_=0.f, wheel_=0.f, orbit_=0.f;
    bool open_=false;
    struct Presented {
        unsigned table,seat;
        glm::ivec2 logical,framebuffer;
        Pose pose;
    };
    std::optional<Presented> presented_;
    static float ramp(float x,bool toward,float dt,float duration) noexcept {
        return std::clamp(x+(toward?dt:-dt)/duration,0.f,1.f);
    }
    static Pose blend(const Pose& a,const Pose& b,float t) noexcept {
        t=glm::smoothstep(0.f,1.f,t);
        return {glm::mix(a.position,b.position,t),
                a.yaw+std::remainder(b.yaw-a.yaw,360.f)*t,
                glm::mix(a.pitch,b.pitch,t),glm::mix(a.fov,b.fov,t)};
    }
public:
    void update(float dt,bool open,bool spinning) noexcept {
        dt=std::isfinite(dt)?std::clamp(dt,0.f,.05f):0.f;
        open_=open;
        modal_=ramp(modal_,open,dt,.23f);
        wheel_=ramp(wheel_,open&&spinning,dt,.80f);
        // Only animate the in-view orbit. When closed, the underlying seat
        // camera stays in control; reopen launches from its current angle.
        if(open && spinning) orbit_+=dt*.44f;
        else if(wheel_<=0.f) orbit_=0.f;
    }
    float modalBlend() const noexcept {return modal_;}
    bool canPick(bool spinning) const noexcept {
        return open_ && !spinning && modal_>=1.f && wheel_<=0.f;
    }
    // Exactly the most recently *drawn* stable betting projection owns
    // pointer clicks. Resize, seat/table change, or cinematic transition must
    // publish a fresh frame; do not resolve clicks against an unseen camera.
    void noteDrawn(bool ready,unsigned table,unsigned seat,glm::ivec2 logical,
                   glm::ivec2 framebuffer,const Pose& pose) noexcept {
        if(!ready || logical.x<=0 || logical.y<=0 || framebuffer.x<=0 || framebuffer.y<=0)
            presented_.reset();
        else presented_=Presented{table,seat,logical,framebuffer,pose};
    }
    bool matchesDrawn(unsigned table,unsigned seat,glm::ivec2 logical,
                      glm::ivec2 framebuffer,const Pose& pose) const noexcept {
        if(!presented_) return false;
        const auto& p=*presented_;
        return p.table==table && p.seat==seat && p.logical==logical && p.framebuffer==framebuffer &&
            glm::length(p.pose.position-pose.position)<.0001f &&
            std::abs(std::remainder(p.pose.yaw-pose.yaw,360.f))<.001f &&
            std::abs(p.pose.pitch-pose.pitch)<.001f && std::abs(p.pose.fov-pose.fov)<.001f;
    }
    Pose compose(const Pose& seat,glm::vec3 betEye,glm::vec3 wheelCenter,
                 float aspect=16.f/9.f) const noexcept {
        if(modal_<=0.f)return seat;
        // Tighten only the betting view. Preserve horizontal coverage below 4:3,
        // using the same framebuffer aspect as projection and pointer picking.
        if(!std::isfinite(aspect) || aspect<=0.f) aspect=4.f/3.f;
        const float tangent=std::tan(glm::radians(46.f)*.5f)*
            std::max(1.f,(4.f/3.f)/aspect);
        const Pose bet{betEye,-90.f,-89.8f,glm::degrees(2.f*std::atan(tangent))};
        return composeFitted(seat,bet,wheelCenter);
    }
    Pose composeFitted(const Pose& seat,const Pose& bet,glm::vec3 wheelCenter)const noexcept {
        if(modal_<=0.f)return seat;
        constexpr float radius=.66f;
        const float heading=1.20f+orbit_;
        const glm::vec3 eye=wheelCenter+glm::vec3(std::cos(heading)*radius,1.05f,std::sin(heading)*radius);
        const glm::vec3 aim=wheelCenter+glm::vec3(0.f,.145f,0.f)-eye;
        const Pose watch{eye,glm::degrees(std::atan2(aim.z,aim.x)),
            glm::degrees(std::atan2(aim.y,radius)),54.f};
        return blend(seat,blend(bet,watch,wheel_),modal_);
    }
};
}
