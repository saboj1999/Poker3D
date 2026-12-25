#pragma once
#include "SeatTriggers.h"
#include <span>

namespace Poker3D {
// Fixed room index is the network table ID, independent of the world placement.
// The first (solo-compatible) table keeps its existing origin. Secondary/test
// tables can reuse the same authored layout with a different origin at load time.
struct PokerTableLayout {
    unsigned id;
    glm::vec3 origin;
    static constexpr std::array<SeatTrigger,4> localSeats{{
        {{-1.46f,0,.53f}}, {{-.43f,0,.91f}}, {{.43f,0,.91f}}, {{1.46f,0,.53f}}
    }};
    constexpr glm::vec3 world(glm::vec3 local) const {return origin+local;}
    constexpr SeatTrigger seat(unsigned index) const {return {world(localSeats[index].anchor)};}
    constexpr bool acceptsClaim(unsigned index,glm::vec3 feet) const {
        if(index>=localSeats.size()) return false;
        const auto d=feet-seat(index).anchor;
        // Network positions include slack for 20 Hz updates, but use each table's own seat.
        return d.y>-.35f && d.y<.35f && d.x*d.x+d.z*d.z<1.45f*1.45f;
    }
};
inline constexpr std::array<PokerTableLayout,2> pokerTableLayouts{{
    {0,{0.f,0.f,0.f}}, {1,{0.f,0.f,-2.15f}}
}};
struct PokerSeatSelection {unsigned table,stool;};
inline std::optional<PokerSeatSelection> selectTableSeat(
        std::span<const PokerTableLayout> tables,glm::vec3 feet,glm::vec3 eye,glm::vec3 forward) {
    float bestRay=4.5f;
    for(const auto& layout:tables) {
        if(const auto blocked=rayBox(eye,forward,layout.world({0,.75f,0}),{.67f,.06f,.56f},bestRay))
            bestRay=*blocked;
    }
    std::optional<PokerSeatSelection> aimed,nearby;
    float bestNear=std::numeric_limits<float>::infinity();
    for(const auto& layout:tables) for(unsigned i=0;i<layout.localSeats.size();++i) {
        const auto seat=layout.seat(i);
        const auto d=feet-seat.anchor;
        const float d2=d.x*d.x+d.z*d.z;
        if(seat.containsPlayer(feet) && d2<bestNear) {
            bestNear=d2; nearby=PokerSeatSelection{layout.id,i};
        }
        if(d2>1.2f*1.2f) continue;
        if(const auto hit=rayBox(eye,forward,seat.center(),seat.extents,bestRay);hit && *hit<bestRay) {
            bestRay=*hit; aimed=PokerSeatSelection{layout.id,i};
        }
    }
    return aimed ? aimed : nearby;
}
}
