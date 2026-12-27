#pragma once
#include "SlotGame.h"
// Client presentation only. The host ledger is never mutated here.
namespace Poker3D::Slots {
enum class DisplayAdvance { Unchanged, Revealed, TimedOut };
inline DisplayAdvance advancePendingDisplay(Time now,Time deadline,const std::optional<State>& view,
        std::optional<Serial>& pending,std::optional<Serial>& reveal,std::optional<int>& held) {
    if(reveal && view && view->round!=*reveal && view->phase!=Phase::Spinning) {
        pending.reset();reveal.reset();held.reset();return DisplayAdvance::Revealed;
    }
    if(pending && now>=deadline) {
        // No explicit denial receipt in this v1 wire. A denied or delayed
        // request must never freeze the pre-spin balance. Return to current
        // authoritative wallet; any late result updates through normal state.
        pending.reset();reveal.reset();held.reset();return DisplayAdvance::TimedOut;
    }
    return DisplayAdvance::Unchanged;
}
}
