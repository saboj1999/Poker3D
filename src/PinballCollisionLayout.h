#pragma once
#include "PinballContract.h"

namespace Poker3D::PinballCollisionLayout {
namespace C=PinballMidnight;
inline constexpr float slope=.13f/1.20f;
inline const double planeScale=std::hypot(1.,double(slope));
// Keep full visible paddles and authored angles. The last 7 mm of each
// decorative nose has no collision at rest: this buys ~17 mm
// of ball-center clearance while the broad strike surface reaches farther.
// Raising a paddle smoothly restores its full visible tip reach.
inline constexpr double paddleShaft=.086,paddleShaftRadius=.014;
inline constexpr double paddleReach=.098,paddleTipRadius=.0045;
inline constexpr float guideHalf=.010f,guideEnd=.010f,guideRestitution=.38f;
inline constexpr std::array<C::Segment,2> lowerGuides{{
    {{-.30,.245},{-.140,.135}},{{.235,.245},{.140,.135}}
}};
struct Paddle { C::Segment shaft,nose; };
inline Paddle paddle(unsigned side,double angle) {
    const auto pivot=C::pivots[side];
    const C::Vec tangent{std::cos(angle),std::sin(angle)/planeScale};
    const auto shoulder=pivot+tangent*paddleShaft;
    const double k=std::clamp((angle-C::restAngles[side])/(C::upAngles[side]-C::restAngles[side]),0.,1.);
    const double reach=paddleReach+(C::flipperLength-paddleReach)*(k*k*(3.-2.*k));
    return {{pivot,shoulder},{shoulder,pivot+tangent*reach}};
}
}
