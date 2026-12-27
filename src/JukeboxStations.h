#pragma once
#include "JukeboxStationAuthoring.h"
#include "JukeboxRoom.h"

namespace Poker3D::JukeboxStations {
inline constexpr std::array<Station,1> starterStation{{{"Poker room",roomProps[1]}}};
static_assert(!casinoStations.empty() && casinoStations.size()<=JukeboxRoom::sources);
constexpr std::span<const Station> layout(bool casino) {
    return casino?std::span<const Station>(casinoStations):std::span<const Station>(starterStation);
}
constexpr std::optional<unsigned> slotForSource(std::span<const Station> stations,unsigned wireSource) {
    for(unsigned slot=0;slot<stations.size();++slot)
        if(stations[slot].wireSource==wireSource) return slot;
    return {};
}
static_assert([] {
    for(unsigned slot=0;slot<casinoStations.size();++slot) {
        const unsigned source=casinoStations[slot].wireSource;
        if(source>=JukeboxRoom::sources || slotForSource(casinoStations,source)!=slot) return false;
    }
    return true;
}());
inline std::optional<unsigned> acceptState(JukeboxRoom::Guest& guest,std::span<const Station> stations,
                                            std::string_view bytes) {
    std::optional<unsigned> slot;
    const auto accepted=guest.acceptActiveSource(bytes,[&](unsigned source){
        slot=slotForSource(stations,source);
        return slot.has_value();
    });
    return accepted?slot:std::nullopt;
}
inline InteractionBounds bounds(const Station& s) {
    const float c=std::abs(std::cos(s.yaw)),a=std::abs(std::sin(s.yaw));
    const auto h=s.prop.halfSize;
    return {s.prop.center(),{c*h.x+a*h.z,h.y,a*h.x+c*h.z}};
}
inline bool blocksWalk(const Station& s,glm::vec3 eye,float radius) {
    const auto b=bounds(s);
    const float foot=eye.y-1.464f;
    if(foot>s.prop.floorOrigin.y+b.half.y*2.f+.05f || eye.y<s.prop.floorOrigin.y) return false;
    const auto p=eye-b.center;
    return std::abs(p.x)<b.half.x+radius && std::abs(p.z)<b.half.z+radius;
}
inline bool blocksCamera(const Station& s,glm::vec3 eye,float radius) {
    const auto b=bounds(s);
    const auto p=eye-b.center;
    return std::abs(p.x)<b.half.x+radius && std::abs(p.y)<b.half.y+radius &&
        std::abs(p.z)<b.half.z+radius;
}
inline bool near(const Station& s,glm::vec3 actor) {
    if(!sharesRoom(s,actor)) return false;
    const auto d=actor-s.prop.center();return glm::dot(d,d)<=2.25f*2.25f;
}
inline bool reachable(std::span<const Station> stations,glm::vec3 actor) {
    for(const auto& s:stations) if(near(s,actor)) return true;
    return false;
}
inline std::optional<unsigned> aim(std::span<const Station> stations,glm::vec3 eye,glm::vec3 fwd,glm::vec3 actor) {
    std::optional<unsigned> best;
    float closest=4.5f;
    for(unsigned i=0;i<stations.size();++i) {
        if(!near(stations[i],actor)) continue;
        if(const auto t=bounds(stations[i]).hit(eye,fwd,closest);t && (!best || *t<closest)){
            best=i;closest=*t;
        }
    }
    return best;
}
}
