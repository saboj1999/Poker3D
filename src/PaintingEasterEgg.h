#pragma once
#include "InteractionBounds.h"
#include "RoomProps.h"
#include <glm/glm.hpp>
#include <cmath>
#include <optional>

namespace Poker3D {
struct PaintingSurface {
    glm::vec3 center{1.42f,1.94f,-3.951f}; // paint plane, not the back wall or frame
    float halfExtent=.3025f;
    float range=2.f;
};
inline constexpr float paintingU(float normalU,bool alternate) {return normalU+(alternate?.5f:0.f);}
inline std::optional<float> paintingOccluder(glm::vec3 eye,glm::vec3 ray,float limit) {
    std::optional<float> nearest;
    const auto check=[&](glm::vec3 center,glm::vec3 half) {
        if(const auto t=rayBox(eye,ray,center,half,nearest.value_or(limit))) nearest=t;
    };
    for(const auto& prop:roomProps) check(prop.center(),prop.halfSize);
    check({0,.398f,0},{1.25f,.360f,.60f}); // same static table bounds used by the room
    return nearest;
}
class PaintingEasterEgg {
    PaintingSurface surface_;
    double gazeSeconds_=0;
    bool latched_=false;
    static bool finite(glm::vec3 v) {
        return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
    }
public:
    explicit PaintingEasterEgg(PaintingSurface surface={}) : surface_(surface) {}

    bool revealed() const {return latched_;}
    void reset() {gazeSeconds_=0; latched_=false;}

    // Cast must return the nearest blocking scene hit in metres before maxDistance,
    // or nullopt for a clear segment. It excludes the observing avatar and artwork.
    // Reveal is called once locally; revealed() remains true until the viewer leaves range.
    // No caller should arm this until the original artwork atlas is available.
    template<class Cast,class Reveal>
    bool update(bool solo,bool artworkReady,double dt,glm::vec3 eye,glm::vec3 forward,
                Cast cast,Reveal reveal) {
        if(!solo || !artworkReady || !finite(eye) || !finite(surface_.center) ||
           !std::isfinite(surface_.range) || surface_.range<=0.f) {
            gazeSeconds_=0;
            return false;
        }
        const auto delta=eye-surface_.center;
        if(glm::dot(delta,delta)>surface_.range*surface_.range) {
            gazeSeconds_=0;
            latched_=false;
            return false;
        }
        if(latched_) return false;
        const auto aimLength=glm::length(forward);
        if(!finite(forward) || !std::isfinite(aimLength) || aimLength<.001f ||
           !std::isfinite(dt) || dt<=0 || dt>.25) {
            gazeSeconds_=0;
            return false;
        }
        const auto ray=forward/aimLength;
        // Front side only. Sight must actually intersect the bounded canvas.
        if(delta.z<=0.f || ray.z>=-.001f) { gazeSeconds_=0; return false; }
        const float hitDistance=-delta.z/ray.z;
        const auto point=delta+ray*hitDistance;
        if(std::abs(point.x)>surface_.halfExtent || std::abs(point.y)>surface_.halfExtent) {
            gazeSeconds_=0;
            return false;
        }
        const std::optional<float> blocking=cast(eye,ray,hitDistance);
        if(blocking && (!std::isfinite(*blocking) || *blocking<0.f || *blocking<hitDistance)) {
            gazeSeconds_=0;
            return false;
        }
        gazeSeconds_+=dt;
        if(gazeSeconds_<3.0) return false;
        latched_=true;
        reveal();
        return true;
    }
};
} // namespace Poker3D
