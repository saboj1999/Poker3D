#pragma once
#include "CasinoExteriorLayout.h"
#include "CasinoGameplayLayout.h"

namespace Poker3D::CasinoDoorTravel {
namespace Entrance=EntrancePreview;
// Keep the separately loaded interior beyond the whole exterior view.
inline constexpr glm::vec3 outsideOrigin{0.f,0.f,4000.f};
inline constexpr glm::vec3 outsideReturn{0.f,0.f,7.36f};
inline constexpr float eyeHeight=1.464f;

inline float outsideGround(glm::vec3 world) {
    return Entrance::exteriorGround(world-outsideOrigin);
}
inline glm::vec3 outsideEye(glm::vec3 feet) {
    auto world=feet+outsideOrigin;
    // Round to the actual represented world point before trusting its ground.
    // A 2,500m cell offset can move the last fraction of a mm into a blocked cell.
    const float ground=outsideGround(world);
    if(std::isfinite(ground)) {
        world.y=outsideOrigin.y+ground+eyeHeight;
        return world;
    }
    const auto start=Entrance::authoredExterior.spawn;
    return outsideOrigin+start+glm::vec3(0.f,eyeHeight,0.f);
}
inline glm::vec3 moveOutsideEye(glm::vec3 eye,glm::vec3 delta) {
    const float floor=outsideGround(eye);
    if(!std::isfinite(floor) || !std::isfinite(eye.y))
        return outsideEye(Entrance::authoredExterior.spawn);
    auto local=eye-outsideOrigin;
    local.y=floor;
    const auto next=Entrance::exteriorMove(local,delta)+outsideOrigin;
    const float support=outsideGround(next);
    if(!std::isfinite(support)) {
        // Reject boundary crossing induced by coordinate quantization.
        eye.y=outsideOrigin.y+floor+eyeHeight;
        return eye;
    }
    return {next.x,outsideOrigin.y+support+eyeHeight,next.z};
}
inline bool clearOutsideCamera(glm::vec3 world) {
    const float ground=outsideGround(world);
    // Block the boom below authored floors and at real obstacle or void cells.
    return std::isfinite(world.y) && std::isfinite(ground) &&
           world.y>outsideOrigin.y+ground+.20f;
}
inline bool eligible(Entrance::Scene scene,glm::vec3 eye,glm::vec3 facing) {
    const auto local=eye-(scene==Entrance::Scene::Exterior?outsideOrigin:CasinoGameplayLayout::shellOrigin);
    if(scene==Entrance::Scene::Interior && (local.z>=Entrance::interior.doorway.center.z || facing.z<=0.f))
        return false;
    return Entrance::canEnter(scene,local-glm::vec3(0,eyeHeight,0),local,facing,Entrance::authoredExterior);
}
}
