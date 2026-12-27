#pragma once
#include "InteractionBounds.h"
#include "../assets/models/casino-interior/CasinoWalkMask.inl"

namespace Poker3D::EntrancePreview {
enum class Scene { Exterior, Interior };
struct Layout {
    glm::vec3 half;
    glm::vec3 spawn;
    InteractionBounds doorway;
    const char* title;
    const char* shell; // Optional packaged GLB at origin; paired with these authored bounds.
    glm::vec3 walkCenter{};
    glm::vec3 initialForward{0,0,-1};
    float (*ground)(glm::vec3)=nullptr;
};
inline constexpr Layout exterior{{5.f,0,5.f},{0,0,2.f},{{0,1.06f,-.35f},{.55f,.55f,.10f}},
    "Exterior placeholder",nullptr};
inline constexpr Layout interior{{49.f,0,45.f},{0,0,15.3f},{{0,1.06f,16.60f},{.55f,.55f,.10f}},
    "White House Grand Palace | Empty interior","assets/models/white-house-interior/white-house-interior-caldera.glb"};
constexpr const Layout& layout(Scene scene,const Layout& outdoors=exterior) {return scene==Scene::Exterior ? outdoors : interior;}

class Transition {
    Scene scene_=Scene::Exterior;
    float elapsed_=0.f;
    bool running_=false, swapped_=false, armed_=false;
public:
    static constexpr float halfSeconds=.12f;
    Scene scene() const {return scene_;}
    void restore(Scene scene) noexcept {
        scene_=scene; elapsed_=0.f; running_=swapped_=armed_=false;
    }
    bool busy() const {return running_;}
    float shade() const {
        return running_ ? std::clamp(1.f-std::abs(elapsed_-halfSeconds)/halfSeconds,0.f,1.f) : 0.f;
    }
    // Returns the one replacement boundary, independently of held/repeated key input.
    std::optional<Scene> update(float dt,bool focused,bool pressed,bool eligible) {
        if(!focused) armed_=false;
        if(running_) {
            elapsed_+=std::clamp(dt,0.f,2.f*halfSeconds);
            std::optional<Scene> result;
            if(!swapped_ && elapsed_>=halfSeconds) {
                scene_=scene_==Scene::Exterior ? Scene::Interior : Scene::Exterior;
                swapped_=true;
                result=scene_;
            }
            if(elapsed_>=2.f*halfSeconds) running_=false;
            return result;
        }
        if(!focused) return {};
        if(!pressed) {armed_=true;return {};}
        if(!armed_) return {};
        armed_=false;
        if(eligible) {running_=true; swapped_=false; elapsed_=0.f;}
        return {};
    }
};
inline bool canEnter(Scene scene,glm::vec3 feet,glm::vec3 eye,glm::vec3 forward,const Layout& outdoors=exterior) {
    const auto& door=layout(scene,outdoors).doorway;
    if(scene==Scene::Exterior && outdoors.shell &&
       (eye.z<=door.center.z || forward.z>=0.f)) return false;
    return door.aimedWithin(eye,forward,feet+glm::vec3(0,1.06f,0),1.80f,2.5f);
}
inline bool walkable(Scene scene,glm::vec3 feet,const Layout& outdoors=exterior) {
    if(!std::isfinite(feet.x) || !std::isfinite(feet.z)) return false;
    if(scene==Scene::Interior && interior.shell) {
        using namespace CasinoNav;
        const auto x=(feet.x-x0)/step, z=(feet.z-z0)/step;
        if(x<0.f || z<0.f || x>=float(width) || z>=float(height)) return false;
        const auto col=static_cast<unsigned>(x),row=static_cast<unsigned>(z);
        for(unsigned i=rowStart[row];i<rowStart[row+1];++i) {
            if(col<runs[i].begin) return false;
            if(col<runs[i].end) return true;
        }
        return false;
    }
    const auto& shape=layout(scene,outdoors);
    if(shape.ground) return std::isfinite(shape.ground(feet));
    feet-=shape.walkCenter;
    return std::abs(feet.x)<=shape.half.x-.18f && std::abs(feet.z)<=shape.half.z-.18f;
}
}
