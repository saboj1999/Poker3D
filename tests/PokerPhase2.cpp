#include "PokerPhase2.h"
#include "SeatCardControls.h"
#include <cstdio>
#include <cstdlib>

using namespace Poker3D;
using namespace Poker3D::Phase2;
void check(bool passes,int line) {
    if(!passes) { std::fprintf(stderr,"FAIL line %d\n",line); std::exit(1); }
}
#define CHECK(condition) check((condition),__LINE__)

int main() {
    HostTable t;
    const std::array<bool,4> all{true,true,true,true};
    const std::array<int,4> stools{2,0,3,1};
    CHECK(t.sync(all,stools));
    auto s=t.snapshot(0);
    TossReplay continuous,late;
    CHECK(continuous.observe(s)==TossUpdate{});
    CHECK(!t.sync(all,stools) && t.snapshot(0).revision==s.revision);
    CHECK(!t.start(1,777) && t.start(0,777) && !t.start(0,777));
    s=t.snapshot(0);
    CHECK(s.recipient==0 && s.street==Street::Preflop && s.pot==15);
    CHECK((s.handId==1 && s.committedByStool==std::array<int,4>{0,5,10,0}));
    CHECK((continuous.observe(s)==TossUpdate{true,{0,5,10,0}}));
    CHECK(continuous.observe(s)==TossUpdate{});
    CHECK((late.observe(s)==TossUpdate{true,{}}));
    CHECK(s.dealer==1 && s.smallBlind==3 && s.bigBlind==0 && s.actor==2);
    // Physical departure neither folds nor releases a participant's hand slot.
    CHECK(t.permitsSeatClaim(2,3) && !t.permitsSeatClaim(2,1) && !t.permitsSeatClaim(3,3));
    const auto beforeAway=t.snapshot(2);
    auto away=stools; away[2]=-1;
    CHECK(t.sync(all,away) && t.snapshot(0).players[0].stool==2);
    CHECK(t.snapshot(2).revision>beforeAway.revision && !t.snapshot(2).ownHole[0].rank);
    const auto beforeReturn=t.snapshot(2);
    CHECK(beforeReturn.actor==2 && beforeReturn.players[2].inHand && !beforeReturn.players[2].folded);
    CHECK(!t.submit(2,{beforeReturn.revision,Action::Call,0}));
    CHECK(t.snapshot(2).revision==beforeReturn.revision && !t.permitsSeatClaim(3,3));
    CHECK(t.sync(all,stools) && t.snapshot(2).ownHole==beforeAway.ownHole);
    s=t.snapshot(0);
    Poker3D::SeatCardControls peek;
    CHECK((peek.update(true,true,true)==std::pair{true,true}));
    CHECK((peek.update(false,true,true)==std::pair{false,false}));
    CHECK((peek.update(true,true,true)==std::pair{false,false}));
    CHECK((peek.update(true,false,true)==std::pair{false,false}));
    CHECK((peek.update(true,true,false)==std::pair{true,false}));
    CHECK((peek.update(true,false,true)==std::pair{false,true}));
    for(int p=0;p<4;++p) {
        Snapshot wire;
        CHECK(decodeSnapshot(encodeSnapshot(t.snapshot(p)),wire));
        CHECK(wire.handId==s.handId && wire.committedByStool==s.committedByStool);
        CHECK(wire.revision==s.revision && wire.recipient==p && wire.ownHole[0].rank && wire.ownHole[1].rank);
        for(const auto& q:wire.players) CHECK(q.connected && q.inHand && !q.folded && !q.revealed[0].rank);
        CHECK(!decodeSnapshot(encodeSnapshot(wire)+"x",wire));
    }
    Snapshot spectator;
    CHECK(decodeSnapshot(encodeSnapshot(t.snapshot(-1)),spectator));
    CHECK(!spectator.ownHole[0].rank && spectator.recipient==-1);
    ActionRequest request{s.revision,Action::Call,0}, decoded;
    CHECK(decodeAction(encodeAction(request),decoded));
    CHECK(decoded.revision==s.revision && decoded.action==Action::Call && !decoded.raiseTo);
    auto forged=encodeAction(request); forged[10]=1; CHECK(!decodeAction(forged,decoded));
    CHECK(!t.submit(0,request) && !t.submit(2,{s.revision-1,Action::Call,0}));
    CHECK(t.submit(2,request) && !t.submit(2,request));

    const auto called=t.snapshot(1);
    CHECK(called.sound==TableSound::Call && called.soundRevision==called.revision);
    Snapshot heard;
    CHECK(decodeSnapshot(encodeSnapshot(called),heard));
    CHECK(heard.sound==TableSound::Call && heard.soundRevision==called.soundRevision);
    const auto malformedCue=encodeSnapshot(called);
    auto badCue=malformedCue;badCue[17]=static_cast<char>(99);
    CHECK(!decodeSnapshot(badCue,heard));
    CHECK((continuous.observe(called)==TossUpdate{false,{0,0,0,10}}));
    CHECK((late.observe(called)==TossUpdate{false,{0,0,0,10}}));
    CHECK(continuous.observe(s)==TossUpdate{});
    CHECK(continuous.observe(called)==TossUpdate{});

    // Fold an off-turn participant when disconnecting; same peer slot now
    // belongs to someone else, who must not receive the old participant's hand.
    CHECK(t.peerDisconnected(0));
    s=t.snapshot(1);
    CHECK(s.players[0].inHand && s.players[0].folded && !s.players[0].connected);
    CHECK(t.sync(all,stools));
    s=t.snapshot(0);
    CHECK(s.committedByStool==called.committedByStool);
    CHECK(s.soundRevision==called.soundRevision && s.soundRevision<s.revision && s.sound==TableSound::Call);
    CHECK(continuous.observe(s)==TossUpdate{});
    CHECK(s.players[0].connected && !s.players[0].inHand && !s.ownHole[0].rank);
    CHECK(s.players[0].stack==initialStack);
    CHECK(s.actor==1 && t.submit(1,{s.revision,Action::Fold,0}));
    for(int pass=0;t.active() && pass<20;++pass) {
        s=t.snapshot(2);
        CHECK(t.submit(s.actor,{s.revision,s.toCall ? Action::Call : Action::Check,0}));
    }
    s=t.snapshot(0);
    CHECK(s.street==Street::Complete && s.showdown && s.boardCount==5);
    CHECK(s.players[2].revealed[0].rank && s.players[3].revealed[0].rank);
    CHECK(!s.players[1].revealed[0].rank && !s.players[0].revealed[0].rank);
    CHECK(decodeSnapshot(encodeSnapshot(s),spectator));
    int total=0;
    for(const auto& p:s.players) total+=p.stack;
    CHECK(total==4010);

    CHECK(t.sync(all,stools) && t.start(0,778));
    s=t.snapshot(0);
    CHECK(s.dealer==3 && s.actor==1 && s.smallBlind==0 && s.bigBlind==2);
    CHECK(s.players[0].stack==initialStack-5);
    for(int pass=0;t.active() && pass<4;++pass) {
        s=t.snapshot(0);
        CHECK(t.submit(s.actor,{s.revision,Action::Fold,0}));
    }
    s=t.snapshot(0);
    CHECK(s.street==Street::Complete && !s.showdown && !s.boardCount);
    int payout=0;
    for(const auto& p:s.players) { CHECK(!p.revealed[0].rank); payout+=p.payout; }
    CHECK(payout==15);
    CHECK(decodeSnapshot(encodeSnapshot(s),spectator));

    HostTable heads;
    CHECK(heads.sync({true,true,false,false},{0,1,-1,-1}) && heads.start(0,15));
    s=heads.snapshot(0);
    CHECK(s.actor==0 && s.smallBlind==0 && s.bigBlind==1);
    CHECK(heads.submit(0,{s.revision,Action::Raise,1000}));  // all-in and off turn
    CHECK(heads.peerDisconnected(0));
    s=heads.snapshot(1);
    CHECK(s.street==Street::Complete && !s.showdown && s.players[0].folded && s.players[1].stack==2000);
    HostTable allGone;
    CHECK(allGone.sync(all,stools) && allGone.start(0,11));
    CHECK(allGone.sync({false,false,false,false},{-1,-1,-1,-1}));
    s=allGone.snapshot(-1);
    CHECK(s.street==Street::Complete && !s.showdown);
    for(const auto& p:s.players) CHECK(!p.revealed[0].rank);
    std::puts("phase2 host: four peers, codec bounds, stale action, disconnect/reuse, showdown privacy and two-hand rotation passed");
}
