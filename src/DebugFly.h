#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <optional>
namespace Poker3D::DebugFly {
inline bool finite(glm::vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
inline glm::vec3 advance(glm::vec3 position,glm::vec3 anchor,glm::vec3 forward,glm::vec3 right,
                         float ahead,float lateral,float vertical,bool fast,float dt) {
    if(!finite(anchor)||!finite(position)||!finite(forward)||!finite(right)||!std::isfinite(dt))return position;
    auto wish=forward*ahead+right*lateral+glm::vec3(0.f,vertical,0.f);
    const float n=glm::length(wish);if(!std::isfinite(n)||n<.001f)return position;
    // Full camera look direction, with independent world-up controls. Cap diagonal and hitch movement.
    wish*=std::min(1.f,1.f/n);
    return glm::clamp(position+wish*(fast?12.f:5.f)*std::clamp(dt,0.f,.05f),
        anchor-glm::vec3(120.f,20.f,120.f),anchor+glm::vec3(120.f,60.f,120.f));
}
struct Access { bool offline{},interior{},standing{},unoccupied{},focused{}; };
inline bool allowed(Access a){return a.offline&&a.interior&&a.standing&&a.unoccupied&&a.focused;}
template<class Camera> struct Session {
    std::optional<Camera> saved;
    glm::vec3 anchor{};
    bool wasKey{},fence{};
    bool active()const{return saved.has_value();}
    bool edge(bool down){const bool e=down&&!wasKey;wasKey=down;return e;}
    bool begin(Camera& camera,glm::vec3 eye,Access access){
        if(active()||fence||!allowed(access)||!finite(eye))return false;
        saved=camera;anchor=eye;camera.position=eye;return true;
    }
    void end(Camera& camera){if(saved){camera=*saved;saved.reset();fence=true;}}
    bool consumeFence(bool neutral){if(!fence)return false;if(neutral)fence=false;return true;}
};
}
