#pragma once
#include "EntrancePreviewState.h"
#include "CasinoExteriorBounds.h"
#include <array>
#include <algorithm>
#include <limits>
#include <string_view>

namespace Poker3D::EntrancePreview {
inline constexpr float exteriorMinX=-9.f, exteriorMaxX=9.f;
inline constexpr float exteriorMinZ=6.8f, exteriorMaxZ=26.f;
inline constexpr float exteriorCell=.20f;
inline constexpr std::array<std::string_view,96> exteriorWalkMask{{
#include "CasinoExteriorWalkMask.inl"
}};
// Stair landing heights measured along the primary axis of the shipped GLB.
// Blend around risers rather than extrapolating slopes across whole landings.
struct PlazaRiser {float z,y;};
inline constexpr std::array<PlazaRiser,8> exteriorRisers{{
    {6.8f,1.7701f},{7.82f,2.0141f},{10.66f,2.4716f},{12.90f,2.1056f},
    {13.70f,2.0141f},{14.82f,1.3736f},{15.30f,1.0076f},{16.10f,.955f}
}};
#include "CasinoExteriorGroundAtlas.inl"
static_assert(atlasMinX==CasinoExteriorBounds::minX && atlasMinZ==CasinoExteriorBounds::minZ);
static_assert(atlasMinX+atlasWidth*atlasStep==CasinoExteriorBounds::maxX &&
              atlasMinZ+atlasHeight*atlasStep==CasinoExteriorBounds::maxZ);
inline float authoredGround(glm::vec3 p) {
    const auto u=(p.x-atlasMinX)/atlasStep, v=(p.z-atlasMinZ)/atlasStep;
    if(u<0.f || u>=float(atlasWidth) || v<0.f || v>=float(atlasHeight))
        return std::numeric_limits<float>::quiet_NaN(); // No terrain in the GLB here.
    const auto col=static_cast<unsigned>(u), row=static_cast<unsigned>(v);
    const auto* last=atlasRuns+atlasRows[row+1];
    const auto* run=std::lower_bound(atlasRuns+atlasRows[row],last,col,
        [](const ExteriorRun& range,unsigned x){return range.end<=x;});
    if(run==last || col<run->begin || run->solid) return std::numeric_limits<float>::quiet_NaN();
    return static_cast<float>(run->heightCm)*.01f;
}
inline float exteriorGround(glm::vec3 p) {
    if(!std::isfinite(p.x) || !std::isfinite(p.z)) return std::numeric_limits<float>::quiet_NaN();
    // The former plaza rectangle is only a higher-resolution stair/portal
    // patch. Beyond it, continue on the actual authored city ground.
    if(p.x<exteriorMinX || p.x>=exteriorMaxX || p.z<exteriorMinZ || p.z>=exteriorMaxZ)
        return authoredGround(p);
    const auto row=static_cast<unsigned>((p.z-exteriorMinZ)/exteriorCell);
    const auto col=static_cast<unsigned>((p.x-exteriorMinX)/exteriorCell);
    if(row>=exteriorWalkMask.size() || col>=exteriorWalkMask[row].size() ||
       exteriorWalkMask[row][col]!='.') return std::numeric_limits<float>::quiet_NaN();
    for(size_t i=1;i<exteriorRisers.size();++i) {
        const auto a=exteriorRisers[i-1],b=exteriorRisers[i];
        const auto radius=.23f;
        if(p.z>=b.z+radius) continue;
        const float t=std::clamp((p.z-(b.z-radius))/(2.f*radius),0.f,1.f);
        return glm::mix(a.y,b.y,t*t*(3.f-2.f*t));
    }
    return exteriorRisers.back().y;
}
// Break sustained motion into short steps, sliding independently on X and Z.
// Accepts per-tick horizontal motion; no vertical teleport or velocity input.
inline glm::vec3 exteriorMove(glm::vec3 feet,glm::vec3 delta) {
    if(!std::isfinite(delta.x) || !std::isfinite(delta.z)) return feet;
    const float span=std::max(std::abs(delta.x),std::abs(delta.z));
    if(span>2.f) return feet;
    const unsigned count=std::max(1u,static_cast<unsigned>(std::ceil(span/.04f)));
    delta/=float(count);
    const auto move=[&](glm::vec3 offset) {
        auto p=feet+offset;
        if(const auto floor=exteriorGround(p);std::isfinite(floor) &&
           floor-feet.y<=.38f && feet.y-floor<=.42f) {
            p.y=floor; feet=p;
        }
    };
    for(unsigned i=0;i<count;++i) {move({delta.x,0,0}); move({0,0,delta.z});}
    return feet;
}
inline constexpr Layout authoredExterior{
    {9.f,0,9.6f}, {0,.955f,22.f}, {{0,3.35f,6.53f},{.65f,.85f,.16f}},
    "White House Grand Palace | Front Plaza",
    "assets/models/casino-exterior/white-house-25k-caldera.glb",
    {0,.955f,16.4f}, {0,0,-1}, exteriorGround
};
}
