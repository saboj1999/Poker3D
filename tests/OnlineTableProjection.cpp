#include <Caldera/Engine/Caldera.h>
#include "OnlineTableView.h"
#include <cassert>
int main() {
    using namespace Poker3D;
    assert(std::string_view(OnlineVisual::streetName(Street::Idle)).empty());
    assert(std::string_view(OnlineVisual::streetName(Street::Flop))=="Flop");
    Phase2::Snapshot s;
    s.recipient=2; s.street=Street::Flop; s.actor=2;
    s.dealer=0; s.smallBlind=1; s.bigBlind=2;
    s.players[2].stool=0; s.players[2].inHand=true;
    s.players[0].stool=2; s.players[0].inHand=true;
    s.players[1].stool=1; s.players[1].inHand=true;
    s.players[1].folded=true;
    s.ownHole={Card{5,1},Card{6,3}};
    // Assume untrusted callers provide a stale or malformed revealed payload:
    // the UI still refuses to project those cards until the right street.
    s.players[0].revealed={Card{14,2},Card{13,2}};
    s.players[1].revealed={Card{10,0},Card{11,0}};
    const auto active=OnlineVisual::project(s);
    assert(OnlineVisual::acting(s));
    assert(active.players[0].cards==s.ownHole);
    assert(active.players[1].folded && !OnlineVisual::pair(active.players[1].cards));
    assert(active.players[2].dealt && !OnlineVisual::pair(active.players[2].cards));
    assert(active.dealer==2 && active.smallBlind==1 && active.bigBlind==0);
    s.street=Street::Complete;
    assert(!OnlineVisual::acting(s));
    assert(!OnlineVisual::pair(OnlineVisual::project(s).players[2].cards));
    s.showdown=true;
    const auto finished=OnlineVisual::project(s);
    assert(finished.players[2].cards==s.players[0].revealed);
    assert(!OnlineVisual::pair(finished.players[1].cards));
}
