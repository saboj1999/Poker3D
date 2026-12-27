#pragma once
#include "RoomProps.h"
#include "InteractionBounds.h"
#include <span>
#include <string_view>

namespace Poker3D::JukeboxStations {
struct GuestArea {
    glm::vec2 min{},max{};
    constexpr bool enabled() const {return max.x>min.x && max.y>min.y;}
    constexpr bool contains(glm::vec3 p) const {
        return !enabled() || (p.x>=min.x && p.x<=max.x && p.z>=min.y && p.z<=max.y);
    }
};
struct Station {
    std::string_view name;
    RoomProp prop;
    GuestArea area{};
    float yaw{};
    unsigned wireSource{};
};
constexpr Station at(std::string_view name,glm::vec3 floorOrigin,GuestArea bounds={},float yawRadians=0.f,unsigned wireSource=0) {
    auto prop=roomProps[1];prop.floorOrigin=floorOrigin;
    return {name,prop,bounds,yawRadians,wireSource};
}
// A walking eye is 1.464 m above its support surface. Compare that
// world-space support band with the cabinet's support, including stairs.
inline bool sharesRoom(const Station& s,glm::vec3 ear) {
    return std::isfinite(ear.x) && std::isfinite(ear.y) && std::isfinite(ear.z) &&
        std::abs((ear.y-1.464f)-s.prop.floorOrigin.y)<1.40f && s.area.contains(ear);
}
}
