#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <glm/glm.hpp>

namespace Poker3D::Death {
enum class Cause { Other,Pistol,Grenade };
inline constexpr const char* label(Cause cause) noexcept {
    if(cause==Cause::Pistol) return "Cause: Pistol";
    if(cause==Cause::Grenade) return "Cause: Grenade";
    return "Health depleted";
}
// A death token belongs to this authenticated player's current room life. A
// stale click from an earlier death cannot respawn a new life.
struct Life {
    std::uint64_t token{},previous{};
    Cause cause{Cause::Other};
    bool pending{};
    bool active() const noexcept {return token!=0;}
    bool begin(std::uint64_t death,Cause c) noexcept {
        if(active() || !death || death<=previous) return false;
        token=death;cause=c;pending=false;return true;
    }
    bool matches(std::uint64_t death) const noexcept {return active() && token==death;}
    bool finish(std::uint64_t death) noexcept {
        if(!active() || token!=death) return false;
        previous=token;token=0;pending=false;return true;
    }
};
struct Spawn {glm::vec3 feet{};bool grand{};};
template<class Clear,class Occupied>
std::optional<Spawn> selectBar(bool grand,unsigned slot,Clear clear,Occupied occupied) {
    // Public front aisle, not bartender space. Coordinates include the shell
    // offset of (+4,0,+8). Stagger candidates before checking live occupants.
    constexpr std::array<glm::vec3,8> bar{{{2,0,-23.8f},{3.3f,0,-23.8f},
        {4.7f,0,-23.8f},{6,0,-23.8f},{2,0,-22.6f},{3.3f,0,-22.6f},
        {4.7f,0,-22.6f},{6,0,-22.6f}}};
    constexpr std::array<glm::vec3,8> legacy{{{-1.8f,0,2.15f},{-.6f,0,2.15f},
        {.6f,0,2.15f},{1.8f,0,2.15f},{-1.8f,0,3.05f},{-.6f,0,3.05f},
        {.6f,0,3.05f},{1.8f,0,3.05f}}};
    // If occupied, the next press may retry after people move away; no fallback
    // into a player, a wall, an inaccessible level, or the bar itself.
    const auto& pads=grand?bar:legacy;
    for(unsigned i=0;i<pads.size();++i) {
        const auto p=pads[(i+slot)%pads.size()];
        if(clear(p) && !occupied(p)) return Spawn{p,grand};
    }
    return {};
}
}
