#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <span>
#include "CasinoGameplayLayout.h"
#include "CasinoStairRamps.h"
#include "CasinoUpperWallV032.h"
#include "CasinoReservePlan.h"
#include "VipSeating.h"

namespace Poker3D::CasinoInteriorStairs {
#include "CasinoStairGrid.inl"
inline constexpr float eyeHeight=1.464f;
inline constexpr float maxRise=.245f;
inline constexpr float keepAway=.19f;

inline float surfaceAt(float x,float z,const unsigned* rows,const StairRun* runs) {
    if(!std::isfinite(x)||!std::isfinite(z)) return 0.f;
    const float u=(x-minX)/step,v=(z-minZ)/step;
    if(u<0.f||v<0.f||u>=float(width)||v>=float(height)) return 0.f;
    const auto col=static_cast<unsigned>(u),row=static_cast<unsigned>(v);
    for(unsigned i=rows[row];i<rows[row+1];++i) {
        if(col<runs[i].first) break;
        if(col<runs[i].last) return static_cast<float>(runs[i].centimetres)*.01f;
    }
    return 0.f;
}

inline float treadAt(float x,float z,float reference) {
    const float deck=surfaceAt(x,z,deckRows,deckRuns);
    const float raw=surfaceAt(x,z,stairRows,stairRuns);
    const float tread=rampHeight(x,z,raw);
    if(!deck) return tread;
    if(!raw) return deck;
    return std::abs(deck-reference)<std::abs(tread-reference) ? deck : tread;
}

struct Rejection { const char* reason = nullptr; unsigned guard = 0; };
inline bool guardBlocks(glm::vec3 p,float feet,Rejection* rejection) {
    constexpr float radius=.20f; // PlayerColliderDebug::controllerRadius
    for(const auto& g:guards) {
        const float gap=radius+g.half;
        if(feet>std::max(g.ay,g.by)+g.base+g.height ||
           feet+eyeHeight<std::min(g.ay,g.by)+g.base ||
           p.x<std::min(g.ax,g.bx)-gap || p.x>std::max(g.ax,g.bx)+gap ||
           p.z<std::min(g.az,g.bz)-gap || p.z>std::max(g.az,g.bz)+gap) continue;
        const float dx=g.bx-g.ax,dz=g.bz-g.az,d2=dx*dx+dz*dz;
        const float t=d2>1.e-8f ? std::clamp(((p.x-g.ax)*dx+(p.z-g.az)*dz)/d2,0.f,1.f) : 0.f;
        const float railBase=g.ay+t*(g.by-g.ay)+g.base;
        const float x=p.x-g.ax-t*dx,z=p.z-g.az-t*dz;
        if(feet<railBase+g.height && feet+eyeHeight>railBase && x*x+z*z<gap*gap) {
            if(rejection) *rejection={"authored guard segment",g.id};
            return true;
        }
    }
    return false;
}

inline bool wallBlocks(glm::vec3 p,std::span<const UpperWall> walls,const char* label,Rejection* rejection) {

    constexpr float radius=.20f;
    for(const auto& b:walls) {
        if(p.x<std::min(b.ax,b.bx)-radius || p.x>std::max(b.ax,b.bx)+radius ||
           p.z<std::min(b.az,b.bz)-radius || p.z>std::max(b.az,b.bz)+radius) continue;
        const float dx=b.bx-b.ax,dz=b.bz-b.az;
        const float t=std::clamp(((p.x-b.ax)*dx+(p.z-b.az)*dz)/(dx*dx+dz*dz),0.f,1.f);
        const float x=p.x-b.ax-t*dx,z=p.z-b.az-t*dz;
        if(x*x+z*z<radius*radius) {
            if(rejection) *rejection={label,b.id};
            return true;
        }
    }
    return false;
}

// The existing planar bake excludes a clearance band before the first riser.
// Bridge that band only along the actual lobby-facing bottom of the grand stair.
inline bool toeApron(const glm::vec3& shell) {
    return std::abs(shell.x)<2.65f && shell.z>=6.80f && shell.z<7.52f;
}

inline bool secondaryToe(glm::vec3 shell) {
    if(shell.x>=-38.f || !surfaceAt(shell.x,shell.z,gradeRows,gradeRuns)) return false;
    // The old flat mask leaves a strip before this west-leading flight.
    // Permit only the physically present floor adjoining its actual first tread.
    bool besideFirstTread=false;
    for(const float dx:{0.f,.08f,.16f,.24f,.32f,.40f,.48f}) {
        const float h=surfaceAt(shell.x-dx,shell.z,stairRows,stairRuns);
        if(h>.16f && h<.18f) {besideFirstTread=true;break;}
    }
    return besideFirstTread && !guardBlocks(shell,0.f,nullptr) &&
        !wallBlocks(shell,lowerWalls,"authored approach wall",nullptr);
}

inline std::optional<glm::vec3> supportDetailed(glm::vec3 previousEye,glm::vec3 candidate,Rejection* reason) {
    if(reason) *reason={};
    if(!std::isfinite(previousEye.y)||!std::isfinite(candidate.x)||!std::isfinite(candidate.z)) return {};
    const float old=previousEye.y-eyeHeight;
    const auto shell=candidate-CasinoGameplayLayout::shellOrigin;
    const float h=treadAt(shell.x,shell.z,old);
    if(h>0.f && std::abs(h-old)<=maxRise) {
        if(Slots::Cabinet::blocksAtFloor(candidate,h)){if(reason)*reason={"slot cabinet",0};return{};}
        if(guardBlocks(shell,h,reason) || (h>=5.43f && wallBlocks(shell,upperWalls,"authored upper wall",reason))) return {};
        unsigned region=0;
        if(h>=5.43f && CasinoUpperWallV032::blocks(shell,&region)) {
            if(reason) *reason={"v032 upper wall infill",region};
            return {};
        }
        if(h>=5.43f && VipSeating::blocks(shell,h)) {
            if(reason) *reason={"VIP seating collision proxy",0};
            return {};
        }
        if(h>=5.43f) for(const auto& p:ReservePlan::slots) {
            if(p.use!=ReservePlan::Use::PreviewProp) continue;
            const auto d=shell-p.shellOrigin;
            if(std::abs(d.x)<p.halfXZ.x+.20f && std::abs(d.z)<p.halfXZ.y+.20f) {
                if(reason) *reason={"reserve preview footprint",0};
                return {};
            }
        }
        for(const auto off : {glm::vec2{keepAway,0.f},glm::vec2{-keepAway,0.f},
                              glm::vec2{0.f,keepAway},glm::vec2{0.f,-keepAway}}) {
            const auto x=shell.x+off.x,z=shell.z+off.y;
            const float near=treadAt(x,z,h);
            if(near>0.f && std::abs(near-h)<.355f) continue;
            if(h<=.175f && (toeApron({x,0.f,z})||secondaryToe({x,0.f,z}))) continue;
            if(reason) *reason={"unsupported body clearance",0};
            return {};
        }
        return glm::vec3{candidate.x,eyeHeight+h,candidate.z};
    }
    if(std::abs(old)<=maxRise && (CasinoGameplayLayout::permitsFeet(candidate)||toeApron(shell)||secondaryToe(shell))) {
        if(MainBarLounge::blocksSegment(previousEye-CasinoGameplayLayout::shellOrigin,shell)) {
            if(reason) *reason={"main bar lounge scenery",0};
            return {};
        }
        return glm::vec3{candidate.x,eyeHeight,candidate.z};
    }
    if(reason) *reason={h>0.f ? "unsupported rise/drop" : "outside authored support",0};
    return {};
}

inline std::optional<glm::vec3> support(glm::vec3 before,glm::vec3 after) {
    return supportDetailed(before,after,nullptr);
}

inline bool permitsRaisedCamera(glm::vec3 playerEye,glm::vec3 camera) {
    const float feet=playerEye.y-eyeHeight;
    if(feet<.08f || Slots::Cabinet::blocksCamera(camera)) return false;
    const auto p=camera-CasinoGameplayLayout::shellOrigin;
    const float supportHeight=treadAt(p.x,p.z,feet);
    if(supportHeight>=5.43f && camera.y>=5.44f && camera.y<=10.64f && CasinoUpperWallV032::blocks(p)) return false;
    return supportHeight>0.f && std::abs(supportHeight-feet)<1.25f &&
           camera.y>supportHeight+.22f;
}

// Network sends avatar root height, not eye height. Infer the actual foot
// support from motion and jump phase; a grounded reported height must match the
// ramp or landing precisely rather than activity jumping between arbitrary elevations.
inline std::optional<float> advertisedGround(glm::vec3 root,unsigned motion,float phase) {
    if(!std::isfinite(root.y)||!std::isfinite(phase)||phase<0.f||phase>1.f) return {};
    const float t=motion==4u ? phase : motion==5u ? 1.f+phase : 0.f;
    const float claimed=root.y-.70f*t*(2.f-t);
    if(claimed<-.065f || claimed>5.505f) return {};
    const auto shell=root-CasinoGameplayLayout::shellOrigin;
    const float tread=treadAt(shell.x,shell.z,claimed);
    if(tread<=0.f && std::abs(claimed)<.065f && (CasinoGameplayLayout::permitsFeet(root)||toeApron(shell)||secondaryToe(shell))) return 0.f;
    // Preserve ground beneath an overlapping upper deck, but never round a
    // genuine low ramp height to zero when a client is already ascending.
    if(tread>maxRise && std::abs(claimed)<.065f && (CasinoGameplayLayout::permitsFeet(root)||toeApron(shell)||secondaryToe(shell))) return 0.f;
    if(motion==3u || tread<=0.f || std::abs(tread-claimed)>.065f) return {};
    auto eye=root;eye.y=tread+eyeHeight;
    const auto safe=support(eye,eye);
    if(!safe || std::abs(safe->y-eye.y)>.01f) return {};
    return tread;
}

inline bool followsRaisedRoute(glm::vec3 before,float from,glm::vec3 after,float to) {
    const auto d=glm::vec2(after.x-before.x,after.z-before.z);
    const float span=glm::length(d);
    // Normal pose cadence is 20 Hz. Allow a brief packet gap, but no hop
    // across unsupported geometry, through railings, or between stories.
    if(!std::isfinite(span)||span>4.f) return false;
    const auto follow=[](glm::vec3 eye,glm::vec3 end) -> std::optional<glm::vec3> {
        const auto distance=glm::length(glm::vec2(end.x-eye.x,end.z-eye.z));
        const unsigned count=std::max(1u,static_cast<unsigned>(std::ceil(distance/.045f)));
        const auto start=eye;
        for(unsigned i=1;i<=count;++i) {
            const auto next=glm::mix(start,end,static_cast<float>(i)/static_cast<float>(count));
            const auto safe=support(eye,next);
            if(!safe) return {};
            eye=*safe;
        }
        return eye;
    };
    const auto matches=[&](std::optional<glm::vec3> p) {
        return p && std::abs(p->y-(to+eyeHeight))<.015f;
    };
    before.y=from+eyeHeight;
    if(matches(follow(before,after))) return true;
    // The local controller advances X and then Z independently. A short
    // chord of that valid move can cut the corner of a collider. Allow only
    // a small measured detour and test every point with the same support.
    if(std::abs(d.x)+std::abs(d.y)>.45f) return false;
    if(const auto corner=follow(before,{after.x,before.y,before.z}))
        return matches(follow(*corner,after));
    return false;
}

}
