#pragma once
#include "Blackjack.h"

namespace Poker3D::BlackjackCards {
struct Point { float x,z; };
struct Seat { Point first,second,right,inward; };
inline constexpr float feltHeight=.796f, lift=.0006f;
// Exact embedded Rev11 blackjack-felt-emerald numbered ring centers, mapped
// through its top-face affine UV (2.34m x 1.105m). Symmetric within 1.2mm.
inline constexpr std::array<Point,4> wagerCenters{{{.9032f,.0656f},{.3498f,.5140f},{-.3498f,.5140f},{-.9032f,.0656f}}};
inline constexpr std::array<Seat,4> seats{{
    {{ .72372f, .00681f},{ .76146f,-.05915f},{.496619f,-.867969f},{-.867969f,-.496619f}},
    {{ .25132f, .35398f},{ .32266f, .32778f},{.938695f,-.344748f},{-.344748f,-.938695f}},
    {{-.32266f, .32778f},{-.25132f, .35398f},{.938695f, .344748f},{ .344748f,-.938695f}},
    {{-.76146f,-.05915f},{-.72372f, .00681f},{.496619f, .867969f},{ .867969f,-.496619f}}
}};
constexpr Point wagerPoint(unsigned seat,unsigned hand){const auto c=wagerCenters[seat];const auto r=seats[seat].right;return {c.x+(hand?.045f:0.f)*r.x,c.z+(hand?.045f:0.f)*r.z};}
// Render each hand in a fixed 4x3 grid, anchored on the authored seat's
// two dealt-card points. Hits never shift earlier cards or cover a pip.
// Split hands occupy side-by-side lanes, with separate footprints.
struct Pose { float x,y,z,rightX,rightZ; };
inline constexpr float meshCardWidth=.063f,meshCardLength=.088f,drawScale=.80f;
inline constexpr unsigned columns=4,rows=3;
inline constexpr float width=meshCardWidth*drawScale,length=meshCardLength*drawScale;
inline constexpr float columnPitch=width+.006f,rowPitch=length+.008f;
inline constexpr float splitPitch=columns*columnPitch+.008f;
inline constexpr float dealerZ=-.090f; // Clear of the authored dealer chip tray.
inline constexpr float peekHeight=.39f;
static_assert(columns*rows>=std::tuple_size_v<decltype(BlackjackRound::Hand::cards)>);
constexpr Pose handPoint(unsigned seat,unsigned hand,bool split,float right,float inward) {
    const auto& p=seats[seat];
    const float x=right+(split?(hand?.5f:-.5f)*splitPitch:0.f);
    return {(p.first.x+p.second.x)*.5f+p.right.x*x+p.inward.x*inward,feltHeight+lift,
            (p.first.z+p.second.z)*.5f+p.right.z*x+p.inward.z*inward,p.right.x,p.right.z};
}
// Initial two cards occupy the center of the authored seat/dealer lane.
// Hits fill the two outside cells before proceeding inward; the set of
// occupied cells at 12 cards is identical to the prior clearance proof.
constexpr unsigned column(unsigned i){constexpr std::array<unsigned,4> order{1,2,0,3};return order[i%columns];}
constexpr Pose player(unsigned seat,unsigned hand,bool split,unsigned i) {
    return handPoint(seat,hand,split,(float(column(i))-1.5f)*columnPitch,float(i/columns)*rowPitch);
}
constexpr Pose playerPeek(unsigned seat,unsigned hand,bool split) {
    return handPoint(seat,hand,split,0.f,rowPitch);
}
constexpr Pose dealerPeek() {return {0.f,feltHeight+lift,dealerZ,1.f,0.f};}
constexpr Pose dealer(unsigned i) {
    return {(float(column(i))-1.5f)*columnPitch,feltHeight+lift,
            dealerZ+(float(i/columns)-1.f)*rowPitch,1.f,0.f};
}
inline constexpr unsigned faceDown=52, invalid=53;
constexpr unsigned face(Card c) {
    return c.rank>=2 && c.rank<=14 && c.suit<4 ? c.suit*13+c.rank-2 : invalid;
}
}
