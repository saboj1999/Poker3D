#pragma once
#include "RoomPokerTables.h"
namespace Poker3D {
// Shared host update order for walking, other seated games and a slot closeup.
// Resolve queued departures before a new automatic deal.
template<class CompleteLeaves>
inline bool advanceHostPokerFrame(Phase2::RoomPokerTables& tables,
        Phase2::RoomPokerTables::Clock::time_point now,CompleteLeaves&& complete,
        std::optional<std::uint32_t> seed={},
        const std::array<bool,Phase2::capacity>& pendingRoulette={}) {
    tables.armFullRoomCooldowns(now);
    complete([&](unsigned table){return tables.active(table);});
    return tables.updateAutoStart(now,seed,pendingRoulette);
}
}
