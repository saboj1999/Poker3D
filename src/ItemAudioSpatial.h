#pragma once
#include <algorithm>
#include <cmath>

namespace Poker3D::ItemAudio {
struct Point { float x{},y{},z{}; };
struct StereoGains { float left{},right{}; };
inline bool sameScene(bool active,bool same) noexcept { return active && same; }
inline Point anchor(Point grip,Point fallback) noexcept {
    const float error=std::hypot(grip.x-fallback.x,grip.y-fallback.y,grip.z-fallback.z);
    return std::isfinite(error) && error<=1.6f ? grip : fallback;
}
inline constexpr float duckGain=.70f;
inline StereoGains gains(Point listener,Point source,float viewYaw,float level) noexcept {
    const float x=source.x-listener.x,y=source.y-listener.y,z=source.z-listener.z;
    const float distance=std::hypot(x,y,z);
    if(!std::isfinite(distance) || !std::isfinite(viewYaw) ||
       !std::isfinite(level) || level<=0.f || distance>=10.f) return {};
    const float fade=std::clamp((10.f-distance)/9.f,0.f,1.f);
    const float horizontal=std::hypot(x,z);
    const float pan=horizontal>.05f ?
        std::clamp((-std::sin(viewYaw)*x+std::cos(viewYaw)*z)/horizontal,-1.f,1.f) : 0.f;
    // Keep the far ear audible and do not boost relative to the near gain.
    const float amplitude=std::min(1.f,level)*fade*fade;
    return {amplitude*(1.f-.75f*std::max(0.f,pan)),
            amplitude*(1.f-.75f*std::max(0.f,-pan))};
}
}
