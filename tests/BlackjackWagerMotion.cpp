#include "../src/BlackjackWagerMotion.h"
#include <cassert>

using namespace Poker3D;
int main() {
    // The original player card moves to the split row. A dealer back is
    // explicitly forbidden from being carried as an exposed face.
    CardMotion::Track<4> cards;
    using CardMotion::Surface;
    std::array<CardMotion::Target,4> pose{{{Surface::Face,21,{1,0,0,0},0},
        {},{Surface::Back,0,{2,0,0,0},0},{}}};
    assert(cards.observe({1,1},pose,{},{}));
    assert(!cards.carryFace(2,3,22));
    assert(!cards.carryFace(0,1,24));
    assert(cards.carryFace(0,1,21));
    pose[0]={Surface::Face,45,{1,0,0,0},0};
    pose[1]={Surface::Face,21,{1.3f,0,0,0},0};
    assert(cards.observe({1,2},pose,{},{}));
    cards.tick(.12f);
    auto second=cards.sample(1).card;
    assert(second.surface==Surface::Face && second.face==21 && second.pose.x>1.f && second.pose.x<1.3f);
    assert(cards.sample(0).card.surface==Surface::Back);
    assert(cards.sample(2).card.face==0);

    BlackjackWagers::Motion wager;
    using BlackjackWagers::count;
    for(unsigned n=2;n<=100;n+=2) assert(count(n*2)>count(n));
    assert(wager.observe({1,1},1,{},{},false));
    assert(wager.observe({1,2},1,{10,0,0},{},false));
    assert(wager.sample(0).visible);
    const auto entry=wager.sample(0).pose;
    wager.tick(.2f);
    assert(wager.sample(0).pose.z<entry.z);
    wager.tick(.25f);
    const auto stacked=wager.sample(0).pose;
    assert(wager.observe({1,3},1,{20,0,0},{},false));
    assert(wager.sample(count(10)).visible); // Double adds a flight.
    assert(wager.observe({1,4},1,{20,10,0},{},false));
    assert(wager.sample(Baccarat::ChipMotion::stackCapacity).visible); // Split lane.
    assert(!wager.observe({1,3},1,{20,0,0},{},false));
    assert(wager.observe({1,5},1,{20,10,0},{40,0,0},true));
    for(int i=0;i<5;++i) wager.tick(.25f);
    const auto winning=wager.sample(0).pose;
    assert(wager.sample(0).visible && winning.z>stacked.z);
    assert(wager.observe({1,6},1,{20,10,0},{40,0,0},true));
    assert(wager.sample(0).pose==winning);
    for(int i=0;i<4;++i) wager.tick(.25f);
    assert(!wager.sample(0).visible && !wager.sample(Baccarat::ChipMotion::stackCapacity).visible);
    wager.clear();
    assert(wager.observe({4,1},1,{10,0,0},{25,0,0},true));
    assert(!wager.sample(0).visible); // First already-settled packet doesn't replay.
}
