#pragma once

namespace Poker3D {
// The walking render lens is supplied by the renderer, not by Camera::fov.
// Table modes may override it deliberately; Relax uses ordinary gameplay zoom.
struct CardTableLook {
    float yaw{},pitch{};
    template<class Camera> void capture(const Camera& c) { yaw=c.yaw; pitch=c.pitch; }
    template<class Camera> void restore(Camera& c) const {
        c.yaw=yaw; c.pitch=pitch; c.updateVectors();
    }
    static constexpr float lens(bool play,float relaxed,float playFov) {
        return play?playFov:relaxed;
    }
};
}
