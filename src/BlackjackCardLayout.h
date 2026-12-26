#pragma once
#include "Blackjack.h"

namespace Poker3D::BlackjackCards {
struct Point { float x,z; };
struct Seat { Point first,second,right,inward; };
inline constexpr float feltHeight=.796f, lift=.0006f;
inline constexpr std::array<Seat,4> seats{{
    {{ .72372f, .00681f},{ .76146f,-.05915f},{.496619f,-.867969f},{-.867969f,-.496619f}},
    {{ .25132f, .35398f},{ .32266f, .32778f},{.938695f,-.344748f},{-.344748f,-.938695f}},
    {{-.32266f, .32778f},{-.25132f, .35398f},{.938695f, .344748f},{ .344748f,-.938695f}},
    {{-.76146f,-.05915f},{-.72372f, .00681f},{.496619f, .867969f},{ .867969f,-.496619f}}
}};
// The artist supplies player card anchors only. Derived split rows stay along
// each seat's inward axis; hits fan over a bounded span to fit the authored felt.
struct Pose { float x,y,z,rightX,rightZ; };
constexpr Pose player(unsigned seat,unsigned hand,bool split,unsigned i) {
    const auto& p=seats[seat];
    const auto start=i==0?p.first:p.second;
    const float fan=i>1?.060f*float(i-1)/10.f:0.f;
    const float row=split?(hand?.055f:-.055f):0.f;
    return {start.x+p.right.x*fan+p.inward.x*row, feltHeight+lift+.00090f*float(i),
            start.z+p.right.z*fan+p.inward.z*row,p.right.x,p.right.z};
}
// Fallback dealer anchors are between the guest lanes and the v005 chip tray.
// Orient dealer pips toward the guests. No artist-authored dealer card points.
constexpr Pose dealer(unsigned i) {
    return {-.042f+.078f*float(i>0)+.045f*float(i>1?i-1:0),
            feltHeight+lift+.00090f*float(i),-.157f,1.f,0.f};
}
inline constexpr unsigned faceDown=52, invalid=53;
constexpr unsigned face(Card c) {
    return c.rank>=2 && c.rank<=14 && c.suit<4 ? c.suit*13+c.rank-2 : invalid;
}
}
