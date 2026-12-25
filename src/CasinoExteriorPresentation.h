#pragma once
#include "CasinoWayfinding.h"
#include <Caldera/Engine/Caldera.h>
#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>
#include <vector>

namespace Poker3D::EntrancePreview {
// Preview-only lighting and guide. Never imports or reenables GLB lights.
class CasinoExteriorPresentation {
    using Engine=Caldera::Engine::Engine;
    using Object=Caldera::Engine::CalderaObject;
    using Vertex=Caldera::Core::Vertex;
    Engine& engine_;
    glm::vec3 door_,origin_;
    std::optional<Object> sky_,waypoint_;
    unsigned skyMesh_=INVALID_ID,waypointMesh_=INVALID_ID;
    unsigned fill_=INVALID_ID,entry_=INVALID_ID;
    bool shown_=false;
    struct Mesh {
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        template<class Color>
        void quad(glm::vec3 center,glm::vec3 side,glm::vec3 up,glm::vec3 normal,Color color) {
            if(glm::dot(glm::cross(side,up),normal)>0.f) up=-up;
            const auto first=static_cast<uint32_t>(vertices.size());
            for(const auto p:{center-side-up,center+side-up,center+side+up,center-side+up})
                vertices.push_back({p,color(p),normal,{}});
            indices.insert(indices.end(),{first,first+1,first+2,first,first+2,first+3});
        }
    };
    unsigned makeSky() {
        // Renderer clear is fixed sky blue. This inward-facing background stays
        // inside its 250m clip plane and behind the entire bounded plaza.
        Mesh mesh;
        const auto color=[](glm::vec3 p) {
            const auto fade=std::clamp((p.y+20.f)/130.f,0.f,1.f);
            return glm::mix(glm::vec3(.076f,.142f,.29f),glm::vec3(.017f,.033f,.102f),fade);
        };
        constexpr float span=125.f;
        for(unsigned axis=0;axis<3;++axis)
            for(const float sign:{-1.f,1.f}) {
                glm::vec3 center(0),side(0),up(0),normal(0);
                center[axis]=span*sign;
                normal[axis]=-sign; side[(axis+1)%3]=span; up[(axis+2)%3]=span;
                mesh.quad(center,side,up,normal,color);
            }
        return engine_.addMesh(mesh.vertices,mesh.indices);
    }
    unsigned makeWaypoint() {
        Mesh mesh;
        const auto gold=[](glm::vec3){return glm::vec3(2.2f,1.28f,.22f);};
        for(float side:{-1.f,1.f}) {
            const glm::vec3 arm{.22f*side,.17f,0.f};
            const auto thickness=glm::normalize(glm::vec3(-arm.y,arm.x,0.f))*.045f;
            for(float face:{-1.f,1.f})
                mesh.quad(arm+glm::vec3(0,0,.002f*face),arm,thickness,{0,0,face},gold);
        }
        return engine_.addMesh(mesh.vertices,mesh.indices);
    }
    void lighting(bool enabled) {
#ifdef POKER3D_NATIVE_SPOTLIGHT
        const auto fillPos=door_+glm::vec3(-7.f,17.f,15.f);
        const auto entryPos=door_+glm::vec3(0.f,2.55f,3.10f);
        const glm::vec3 fillAim{.18f,-.86f,-.47f},entryAim{0,-.52f,-.85f};
        const glm::vec3 fillColor=enabled?glm::vec3(.36f,.51f,.86f):glm::vec3(0);
        const glm::vec3 entryColor=enabled?glm::vec3(2.68f,1.54f,.58f):glm::vec3(0);
        if(!enabled && fill_==INVALID_ID && entry_==INVALID_ID) return;
        if(fill_==INVALID_ID) fill_=engine_.addSpotLight(false,fillPos,fillAim,fillColor,31.f,32.f,52.f);
        else engine_.updateSpotLight(fill_,fillPos,fillAim,fillColor,31.f,32.f,52.f);
        if(entry_==INVALID_ID) entry_=engine_.addSpotLight(false,entryPos,entryAim,entryColor,12.5f,21.f,39.f);
        else engine_.updateSpotLight(entry_,entryPos,entryAim,entryColor,12.5f,21.f,39.f);
#endif
    }
public:
    explicit CasinoExteriorPresentation(Engine& engine,const Layout& layout,glm::vec3 origin={})
        :engine_(engine),door_(doorMarker(layout)+origin),origin_(origin) {}
    CasinoExteriorPresentation(const CasinoExteriorPresentation&)=delete;
    CasinoExteriorPresentation& operator=(const CasinoExteriorPresentation&)=delete;
    ~CasinoExteriorPresentation() {hide();}
    void show() {
        if(shown_) return;
        if(skyMesh_==INVALID_ID) skyMesh_=makeSky();
        if(waypointMesh_==INVALID_ID) waypointMesh_=makeWaypoint();
        if(skyMesh_==INVALID_ID || waypointMesh_==INVALID_ID)
            throw std::runtime_error("Could not create exterior night background or entrance marker.");
        sky_.emplace(engine_.addObject(skyMesh_));
        waypoint_.emplace(engine_.addObject(waypointMesh_));
        if(!sky_->hasMesh() || !waypoint_->hasMesh())
            throw std::runtime_error("Could not place exterior night background or entrance marker.");
        sky_->setPosition(origin_);
        waypoint_->setPosition(door_);
        lighting(true);
        shown_=true;
    }
    void followHorizon(glm::vec3 camera) {
        if(!sky_) return;
        constexpr float stableRadius=80.f; // Preserve the original plaza/title framing.
        const glm::vec3 local=camera-origin_;
        const glm::vec3 shift{local.x-std::clamp(local.x,-stableRadius,stableRadius),0.f,
                              local.z-std::clamp(local.z,-stableRadius,stableRadius)};
        const auto center=origin_+shift;
        if(sky_->getPosition()!=center) sky_->setPosition(center);
    }
    void hide() {
        if(waypoint_) {waypoint_->destroy();waypoint_.reset();}
        if(sky_) {sky_->destroy();sky_.reset();}
        if(shown_) lighting(false);
        shown_=false;
    }
};
}
