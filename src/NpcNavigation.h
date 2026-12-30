#pragma once
#include "NpcPractice.h"
#include "WalkController.h"
#ifdef POKER3D_NPC_NAV
#include <Caldera/Physics/Navigation.h>
#include <memory>
#endif

namespace Poker3D::NpcNavigation {
inline constexpr glm::vec3 eyeOffset{0,PlayerColliderDebug::standingGuide,0};
// This uses the live controller's configuration/chair registrations instead
// of assuming that a baked route remains valid after a prop/layout change.
inline bool segment(const WalkController& walk,glm::vec3 a,glm::vec3 b) {
    auto probe=walk;probe.eye=a+eyeOffset;
    const float distance=glm::length(glm::vec2(b.x-a.x,b.z-a.z));
    if(!std::isfinite(distance)||distance>200.f)return false;
    const unsigned count=std::max(1u,unsigned(std::ceil(distance/.04f)));
    if(!probe.supportedStep(probe.eye)||std::abs(probe.eye.y-a.y-eyeOffset.y)>.035f)return false;
    for(unsigned i=1;i<=count;++i){
        auto target=a+(b-a)*(float(i)/float(count));
        if(!probe.supportedStep(target+eyeOffset)||std::abs(probe.eye.y-target.y-eyeOffset.y)>.12f)return false;
    }
    return std::abs(probe.eye.y-b.y-eyeOffset.y)<.035f;
}
inline bool clear(const WalkController& walk,glm::vec3 feet){return segment(walk,feet,feet);}
#ifdef POKER3D_NPC_NAV
using Mesh=Caldera::Physics::Navigation::NavMesh;
inline constexpr std::uint64_t expectedFingerprint=POKER3D_NAV_FINGERPRINT;
inline std::shared_ptr<const Mesh> load(const std::filesystem::path& path) {
    auto loaded=Mesh::load(path,expectedFingerprint);
    return loaded?std::make_shared<const Mesh>(std::move(*loaded)):nullptr;
}
inline NpcPractice::Navigate provider(const WalkController& walk,std::shared_ptr<const Mesh> mesh){
    return [&walk,mesh=std::move(mesh)](glm::vec3 from,glm::vec3 to)->std::optional<NpcPractice::Path>{
        // Preserve the existing validated direct local approach; avoids a
        // graph snap or an expensive solve for a short near-table movement.
        if(segment(walk,from,to))return NpcPractice::Path{to};
        if(!mesh)return {};
        auto path=mesh->findPath(from,to,.4f);
        if(!path||path->empty())return {};
        auto previous=from;
        // Revalidate the start, every cached edge and exact seat approach.
        // Blocked route is rejected and the patron remains in place.
        for(auto next:*path){
            if(!segment(walk,previous,next))return {};
            previous=next;
        }
        if(!segment(walk,previous,to))return {};
        if(glm::distance(path->back(),to)>.001f)path->push_back(to);
        else path->back()=to;
        return path;
    };
}
#endif
}
