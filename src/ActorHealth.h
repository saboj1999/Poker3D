#pragma once
#include "PlayerVitals.h"
#include <cstdint>

namespace Poker3D::ActorHealth {
// Authority-generated absolute health snapshots, never an action/targeting
// request. Local player retains existing life-token validation; practice
// patrons have independent stable ID, life generation and per-life revision.
enum class Domain : std::uint8_t { LocalPlayer, PracticePatron, RoomPatron, RoomHuman };
struct Address {Domain domain;std::uint64_t id{},generation{};};
struct Event {Address actor;std::uint64_t revision{};float health{};};
enum class Result { Rejected, Updated, Died };
inline bool valid(const Event& e) noexcept {
    if(!e.revision||!std::isfinite(e.health)||e.health<0.f||e.health>PlayerVitals::maximum)return false;
    if(e.actor.domain==Domain::LocalPlayer)return e.actor.id==1 && e.actor.generation!=0;
    if(e.actor.domain==Domain::PracticePatron || e.actor.domain==Domain::RoomPatron || e.actor.domain==Domain::RoomHuman)return e.actor.id!=0 && e.actor.generation!=0;
    return false;
}
template<class Local,class Patron>
Result dispatch(const Event& e,Local&& local,Patron&& patron) {
    if(!valid(e))return Result::Rejected;
    if(e.actor.domain==Domain::LocalPlayer)return local(e);
    return patron(e);
}
}
