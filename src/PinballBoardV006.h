#pragma once
#include "PinballContract.h"
namespace Poker3D::PinballBoardV006 {
namespace C=PinballMidnight;
// Derived from exact reviewed component-contract.json; no guessed V003 anchors.
struct Rail { C::Segment span; float half,normalMin,normalMax; bool outer; };
inline constexpr std::array<Rail,31> rails{{
    { {{-0.3,0},{-0.3,1.03}}, 0.007f, -0.01f, 0.05f, true }, // left_outer
    { {{-0.3,1.03},{-0.286,1.1}}, 0.007f, -0.01f, 0.05f, true }, // left_outer
    { {{-0.286,1.1},{-0.24,1.16}}, 0.007f, -0.01f, 0.05f, true }, // left_outer
    { {{-0.24,1.16},{-0.17,1.2}}, 0.007f, -0.01f, 0.05f, true }, // left_outer
    { {{0.3,0},{0.3,1.03}}, 0.007f, -0.01f, 0.05f, true }, // right_outer
    { {{0.3,1.03},{0.285,1.1}}, 0.007f, -0.01f, 0.05f, true }, // right_outer
    { {{0.285,1.1},{0.24,1.16}}, 0.007f, -0.01f, 0.05f, true }, // right_outer
    { {{0.24,1.16},{0.17,1.2}}, 0.007f, -0.01f, 0.05f, true }, // right_outer
    { {{-0.17,1.2},{0,1.2}}, 0.007f, -0.01f, 0.05f, true }, // top_outer
    { {{0,1.2},{0.17,1.2}}, 0.007f, -0.01f, 0.05f, true }, // top_outer
    { {{0.235,0.03},{0.235,1.025}}, 0.006f, -0.01f, 0.05f, false }, // shooter_separator
    { {{0.235,1.025},{0.217,1.075}}, 0.006f, -0.01f, 0.05f, false }, // shooter_separator
    { {{0.217,1.075},{0.18,1.115}}, 0.006f, -0.01f, 0.05f, false }, // shooter_separator
    { {{0.18,1.115},{0.145,1.128}}, 0.006f, -0.01f, 0.05f, false }, // shooter_separator
    { {{0.235,0.038},{0.3,0.038}}, 0.006f, -0.01f, 0.034f, false }, // shooter_bottom_stop
    { {{-0.215,1.025},{-0.215,1.115}}, 0.006f, -0.01f, 0.034f, false }, // upper_lane_left
    { {{-0.075,1.025},{-0.075,1.115}}, 0.006f, -0.01f, 0.034f, false }, // upper_lane_divider_L
    { {{0.075,1.025},{0.075,1.115}}, 0.006f, -0.01f, 0.034f, false }, // upper_lane_divider_R
    { {{-0.245,0.45},{-0.245,0.3}}, 0.006f, -0.01f, 0.034f, false }, // inlane_L_outer
    { {{-0.245,0.3},{-0.229,0.25}}, 0.006f, -0.01f, 0.034f, false }, // inlane_L_outer
    { {{-0.229,0.25},{-0.201,0.215}}, 0.006f, -0.01f, 0.034f, false }, // inlane_L_outer
    { {{-0.201,0.215},{-0.184,0.203}}, 0.006f, -0.01f, 0.034f, false }, // inlane_L_outer
    { {{0.185,0.45},{0.185,0.3}}, 0.006f, -0.01f, 0.034f, false }, // inlane_R_outer
    { {{0.185,0.3},{0.18,0.25}}, 0.006f, -0.01f, 0.034f, false }, // inlane_R_outer
    { {{0.18,0.25},{0.18,0.203}}, 0.006f, -0.01f, 0.034f, false }, // inlane_R_outer
    { {{-0.3,0.085},{-0.235,0.07}}, 0.006f, -0.01f, 0.034f, false }, // drain_L_funnel
    { {{-0.235,0.07},{-0.15,0.028}}, 0.006f, -0.01f, 0.034f, false }, // drain_L_funnel
    { {{-0.15,0.028},{-0.048,0.005}}, 0.006f, -0.01f, 0.034f, false }, // drain_L_funnel
    { {{0.235,0.085},{0.185,0.07}}, 0.006f, -0.01f, 0.034f, false }, // drain_R_funnel
    { {{0.185,0.07},{0.125,0.028}}, 0.006f, -0.01f, 0.034f, false }, // drain_R_funnel
    { {{0.125,0.028},{0.048,0.005}}, 0.006f, -0.01f, 0.034f, false }, // drain_R_funnel
}};
inline constexpr std::array<C::Vec,3> bumpers{{{-0.1,0.855},{0.075,0.82},{-0.025,0.665}}};
inline constexpr std::array<C::Vec,5> targets{{{-0.237,0.755},{-0.275,0.665},{0.209,0.84},{0.209,0.738},{0.209,0.637}}};
inline constexpr std::array<C::Vec,3> lanes{{{-0.145,1.075},{0,1.075},{0.145,1.075}}};
inline constexpr std::array<C::Vec,1> spinner{{{0.115,0.565}}};
inline constexpr std::array<C::Vec,4> routes{{{-0.21,0.352},{0.151,0.352},{-0.272,0.253},{0.21,0.253}}};
inline constexpr std::array<std::array<C::Vec,3>,2> slings{{
    {{{-0.176,0.465},{-0.176,0.303},{-0.105,0.303}}},
    {{{0.118,0.465},{0.118,0.303},{0.067,0.303}}},
}};
inline constexpr C::Segment activeSling(unsigned i){return {slings[i][0],slings[i][2]};}
inline constexpr C::Vec spinnerCenter=spinner[0];
inline constexpr double drainS=-.012, drainHalf=.042;
inline constexpr C::Vec shooterStop{.272,.038};
inline bool shooterRest(C::Vec p,double h,double speed) {
    return p.x>.252&&p.x<.283&&p.s>.054&&p.s<.075&&
        h>C::radius-.004&&h<C::radius+.005&&speed<.045;
}
}
