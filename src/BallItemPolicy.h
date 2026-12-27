#pragma once
#include "PrizeCatalog.h"
#include "InteractionBounds.h"
#include "CasinoDoorTravel.h"
#include "CasinoInteriorStairs.h"
#include "PokerWire.h"
#include <span>

namespace Poker3D::BallPickup {
inline constexpr bool ball(PrizeKind kind) {
    return kind==PrizeKind::BallSmall || kind==PrizeKind::BallMedium || kind==PrizeKind::BallLarge;
}
inline constexpr float reach(PrizeKind kind,bool inFlight) {
    if(kind==PrizeKind::BallSmall) return 2.05f;
    if(kind==PrizeKind::BallMedium && inFlight) return 2.15f;
    return 1.90f;
}
inline constexpr glm::vec3 extent(PrizeKind kind,bool inFlight) {
    if(kind==PrizeKind::BallSmall) return glm::vec3(.27f);
    if(kind==PrizeKind::BallMedium && inFlight) return glm::vec3(.30f);
    return looseItemHalf;
}
inline constexpr bool catchCue(PrizeKind kind,bool inFlight) {
    return kind==PrizeKind::BallMedium && inFlight;
}
inline bool clear(glm::vec3 eye,glm::vec3 target,Net::PoseScene scene,std::span<const InteractionBounds> boxes={}) {
    const auto shift=target-eye;
    const float distance=glm::length(shift);
    if(!std::isfinite(distance)) return false;
    if(distance<.10f) return true;
    const auto dir=shift/distance;
    if(scene!=Net::PoseScene::Exterior) {
        for(const auto& b:boxes) {
            const auto hit=b.hit(eye,dir,distance-.05f);
            if(hit) return false;
        }
        if(scene==Net::PoseScene::Legacy) return true;
    }
    using namespace EntrancePreview;
    for(float t=.035f;t<distance-.060f;t+=.045f) {
        const auto p=eye+dir*t;
        if(scene==Net::PoseScene::Exterior) {
            const float floor=CasinoDoorTravel::outsideGround(p);
            if(!std::isfinite(floor) || p.y<floor+.01f) return false;
        } else {
            const auto local=p-CasinoGameplayLayout::shellOrigin;
            if(p.y<4.3f && !walkable(Scene::Interior,local)) return false;
            if(p.y>=5.39f && CasinoInteriorStairs::wallBlocks(local,CasinoInteriorStairs::upperWalls,
                "pickup sight",nullptr)) return false;
        }
    }
    return true;
}

// Observe fixed-step native body updates on render frames. Don't interpret a
// repeated position (same physics tick) as a bounce. Keep impact loudness
// independent of frame rate, and rearm only after a substantial new fall.
struct Motion {
    float lastY{}, sampleAge{}, stillAge{}, downPeak{}, cooldown{}, strength{};
    bool started{}, inFlight=true;
    void observe(float y,float dt) {
        dt=std::clamp(dt,0.f,.10f);
        cooldown=std::max(0.f,cooldown-dt);
        if(!started) {started=true;lastY=y;return;}
        sampleAge+=dt;stillAge+=dt;
        const float delta=y-lastY;
        if(std::abs(delta)>.001f && sampleAge>=.004f) {
            const float speed=delta/sampleAge;
            lastY=y;sampleAge=0.f;
            if(std::abs(speed)>.35f) stillAge=0.f;
            if(speed<-.65f) downPeak=std::max(downPeak,-speed);
            else if(downPeak>0.f) {
                impact(downPeak);
                downPeak=0.f;
            }
        } else if(sampleAge>=.075f) {
            if(downPeak>0.f) {impact(downPeak);downPeak=0.f;}
            sampleAge=0.f;lastY=y;
        }
        inFlight=stillAge<.19f;
    }
    void impact(float speed) {
        if(speed<1.15f || cooldown>0.f) return;
        strength=std::max(strength,std::clamp((speed-1.f)/6.f,.12f,1.f));
        cooldown=.24f;
    }
};
}
