#pragma once
#include "PinballContract.h"
#include <optional>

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

inline constexpr float railRestitution=.44f,ballRestitution=.39f;
inline constexpr float popRestitution=.56f,slingRestitution=.55f;
inline constexpr float popImpulse=.54f,slingImpulse=.20f,flipperImpulse=1.30f;
inline constexpr float launchSpeed(double charge) {
    // 1.40–2.28 m/s with more modulation around mid charge. The native
    // solver alone controls subsequent rolling speed and losses.
    const double k=std::clamp(charge,0.,1.);
    return float(1.40+.88*(.65*k+.35*k*k));
}
inline C::Vec scaled(C::Vec p){return {p.x,p.s*planeScale};}
struct ContactFit { double clearance; C::Vec normal; };
inline ContactFit fit(C::Vec point,C::Segment shape,double radius) {
    const auto p=scaled(point),a=scaled(shape.a),q=scaled(shape.b)-a;
    const double along=std::clamp(C::dot(p-a,q)/C::dot(q,q),0.,1.);
    const auto v=p-(a+q*along);
    return {C::norm(v)-radius-C::radius,C::unit(v)};
}
inline ContactFit fit(C::Vec point,Paddle shape) {
    const auto shaft=fit(point,shape.shaft,paddleShaftRadius);
    const auto nose=fit(point,shape.nose,paddleTipRadius);
    return shaft.clearance<nose.clearance?shaft:nose;
}
inline std::optional<C::Vec> sweptUpstroke(unsigned side,double beforeAngle,double afterAngle,
                                          C::Vec ballBefore,C::Vec ballAfter) {
    if((afterAngle-beforeAngle)*(C::upAngles[side]-C::restAngles[side])<=.0001)return {};
    // Sample the matched physical paddle extent as it actually advances.
    // Require the contact face to move closer at the same ball position:
    // pressing Shift alone, an already-held paddle, near misses and falling
    // paddles cannot kick the ball. At most one fitted kick per upstroke.
    const auto original=paddle(side,beforeAngle);
    for(unsigned k=1;k<=8;++k) {
        const double t=k/8.;
        const auto pos=ballBefore+(ballAfter-ballBefore)*t;
        const auto swung=fit(pos,paddle(side,beforeAngle+(afterAngle-beforeAngle)*t));
        if(swung.clearance<=.001&&fit(pos,original).clearance-swung.clearance>.0015)
            return swung.normal;
    }
    return {};
}
}
