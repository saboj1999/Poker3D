#include "../src/SlotPendingDisplay.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::Slots;
int main(){
    std::optional<Serial> pending=1,reveal=1;std::optional<int> held=1000;
    State idle;idle.round=1;idle.phase=Phase::Idle;
    assert(advancePendingDisplay(100,3000,idle,pending,reveal,held)==DisplayAdvance::Unchanged&&held==1000);
    assert(advancePendingDisplay(3000,3000,idle,pending,reveal,held)==DisplayAdvance::TimedOut&&!pending&&!reveal&&!held);
    // A denied wager never changes the actual wallet, and future unrelated
    // wallet snapshots are not masked by an old cached balance.
    int authoritative=1000;assert(held.value_or(authoritative)==1000);authoritative=900;assert(held.value_or(authoritative)==900);
    State result;result.round=2;result.phase=Phase::Result;assert(advancePendingDisplay(3100,3000,result,pending,reveal,held)==DisplayAdvance::Unchanged);assert(held.value_or(authoritative)==900);
    pending=2;reveal=2;held=900;State spinning;spinning.round=3;spinning.phase=Phase::Spinning;
    assert(advancePendingDisplay(4100,7000,spinning,pending,reveal,held)==DisplayAdvance::Unchanged&&held==900);
    result.round=3;authoritative=975;assert(advancePendingDisplay(5800,7000,result,pending,reveal,held)==DisplayAdvance::Revealed&&!held&&held.value_or(authoritative)==975);
    pending=3;reveal=3;held=975;spinning.round=4;
    assert(advancePendingDisplay(11000,11000,spinning,pending,reveal,held)==DisplayAdvance::TimedOut&&!held);
    std::cout<<"Denied/late/spin-stale timeout clears held display; confirmed reveal uses authoritative wallet; no client debit PASS\n";
}
