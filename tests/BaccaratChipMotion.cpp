#include "../src/BaccaratChipMotion.h"
#include <cassert>
using namespace Poker3D;
int main() {
    using T=Baccarat::ChipMotion;using P=Baccarat::WagerPhase;
    T t;
    T::Poses spots{{{1,0,0,0},{1,0,1,0},{1,0,2,0}}};
    T::Poses wallet{{{0,0,0,0},{0,0,1,0},{0,0,2,0}}};
    CardMotion::Pose house{3,0,0,0};
    const auto o=[&](CardMotion::Stamp at,P p,T::Totals stake,T::Totals ret={}) {
        return t.observe(at,p,stake,ret,spots,wallet,house,20,.003f);
    };
    assert(o({1,1},P::Open,{}));
    assert(o({1,2},P::Open,{40,0,0}));
    assert(t.sample(0).visible && t.sample(0).pose.x==0);
    assert(!t.sample(1).visible);
    t.tick(.15f);
    const auto mid=t.sample(0);
    assert(mid.visible && mid.pose.x>0 && mid.pose.x<1 && mid.pose.y>0);
    assert(!o({1,2},P::Open,{0,0,0}));
    assert(t.sample(0).pose==mid.pose);
    t.tick(.25f);
    assert(t.sample(0).pose.x==1 && t.sample(1).pose.y==.003f);
    assert(o({1,3},P::Open,{40,20,0}));
    assert(t.sample(T::stackCapacity).pose.x>0 && t.sample(T::stackCapacity).pose.x<1);
    t.tick(.25f);t.tick(.1f);
    assert(o({1,4},P::Settled,{40,20,0},{80,0,0}));
    assert(t.sample(0).pose.x==1);
    assert(t.sample(T::stackCapacity).pose.x==1);
    t.tick(.25f);t.tick(.25f);t.tick(.25f);
    assert(t.sample(0).pose.x<1 && t.sample(T::stackCapacity).pose.x>1);
    assert(o({1,5},P::Settled,{40,20,0},{80,0,0}));
    t.tick(.25f);t.tick(.10f);
    assert(!t.sample(0).visible && !t.sample(T::stackCapacity).visible);
    assert(o({2,1},P::Open,{}));
    assert(!o({1,80},P::Open,{40,20,0}));
    assert(o({2,2},P::Open,{0,0,20}));
    t.tick(.25f);t.tick(.10f);
    assert(o({2,3},P::Open,{}));t.tick(.12f);
    assert(t.sample(2*T::stackCapacity).pose.x<1);
    t.clear();
    assert(o({7,1},P::Open,{200,0,0})); // Late attach snaps existing stack at rest.
    assert(t.sample(7).pose.x==1 && !t.sample(8).visible);
    static_assert(T::count(999999,20)==T::stackCapacity);
}
