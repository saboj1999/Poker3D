#include "SeatTriggers.h"
#include <iostream>

int main() {
    using Poker3D::SeatTrigger;
    using Poker3D::selectSeat;
    constexpr std::array<SeatTrigger,4> seats{{
        {{-1.46f,0,.53f}}, {{-.43f,0,.91f}}, {{.43f,0,.91f}}, {{1.46f,0,.53f}}
    }};
    unsigned failures = 0;
    const auto check = [&](bool ok,const char* what) { if (!ok) { ++failures; std::cerr << what << '\n'; } };
    check(selectSeat(seats,{-.43f,0,1.1f},{.43f,.8f,2.f},{0,0,-1}) == 2, "aim wins over current overlap");
    check(selectSeat(seats,{-.43f,0,1.1f},{.43f,.8f,2.f},{0,0,1}) == 1, "overlap works when looking away");
    check(selectSeat(seats,{.43f,0,1.85f},{.43f,.8f,3.f},{0,0,-1}) == 2, "aim works just outside trigger");
    check(!selectSeat(seats,{.43f,0,2.4f},{.43f,.8f,3.f},{0,0,-1}), "aim does not seat remotely");
    check(!selectSeat(seats,{.43f,0,-.15f},{.43f,.75f,-2.f},{0,0,1}), "tabletop blocks aiming through");
    check(!Poker3D::rayBox({2,0,0},{0,0,-1},{0,0,-2},{1,1,1},10), "parallel outside slab misses");
    check(Poker3D::rayBox({0,0,0},{0,0,-1},{0,0,-3},{1,1,1},10) == 2.f, "parallel inside slab gets distance");
    if (failures) return 1;
    std::cout << "Seven seat trigger and aim checks passed.\n";
    const Poker3D::InteractionBounds target{{0,0,-3},{.30f,.30f,.20f}};
    check(target.hit({.29f,.29f,0},{0,0,-1},4).has_value(), "aim catches padded corner");
    check(!target.hit({.31f,0,0},{0,0,-1},4), "just outside debug edge misses");
    check(!target.hit({0,0,0},{0,0,1},4), "behind camera misses");
    check(!target.hit({0,0,0},{0,0,-1},2.75f), "range excludes visually aligned target");
    check(!target.hit({0,0,-3},{0,0,0},4), "zero direction misses even when inside");
    check(target.hit({0,0,-3},{0,0,-1},4)==0.f, "origin inside bounds hits");
    check(target.aimedWithin({0,0,0},{0,0,-1},{0,0,-2},2.25f,4.5f),
          "third-person ray accepts when actor is in reach");
    check(!target.aimedWithin({0,0,0},{0,0,-1},{0,0,0},2.25f,4.5f),
          "third-person ray does not bypass actor reach");
}
