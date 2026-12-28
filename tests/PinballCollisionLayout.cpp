#include "PinballCollisionLayout.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace C=Poker3D::PinballMidnight;
namespace L=Poker3D::PinballCollisionLayout;
using C::Vec;
Vec scaled(Vec v){return {v.x,v.s*L::planeScale};}
Vec nearest(Vec p,C::Segment q){
    const Vec a=scaled(q.a),b=scaled(q.b),v=b-a;
    return a+v*std::clamp(C::dot(scaled(p)-a,v)/C::dot(v,v),0.,1.);
}
double clearance(Vec x,C::Segment segment,double halfWidth){
    return C::norm(scaled(x)-nearest(x,segment))-halfWidth-C::radius;
}
double edge(Vec x,L::Paddle p){
    return std::min(clearance(x,p.shaft,L::paddleShaftRadius),clearance(x,p.nose,L::paddleTipRadius));
}
void demand(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main() try {
    // Capsule envelopes conservatively contain the OBB + spherical end caps.
    // A contiguous central 16 mm ball-center band must clear BOTH paddles.
    double center=1.;
    for(int zi=-50;zi<=260;++zi)for(int xi=-8;xi<=8;++xi){
        const Vec p{xi*.001,zi*.001};
        for(unsigned i=0;i<2;++i)
            center=std::min(center,edge(p,L::paddle(i,C::restAngles[i])));
    }
    demand(center>.0004,"27 mm ball must pass down the central band without touching a down paddle");
    for(unsigned i=0;i<2;++i){
        const auto down=L::paddle(i,C::restAngles[i]);
        const auto up=L::paddle(i,C::upAngles[i]);
        const auto pivot=C::pivots[i];
        const double dir=i? -1.:1.;
        // Surface point 83 mm from pivot is on the actual widened shaft,
        // where the old 80 mm shaft had already become a thin tip.
        const Vec p=pivot+(up.shaft.b-pivot)*(.083/L::paddleShaft);
        const Vec backNormal{-dir*std::sin(C::upAngles[0]),std::cos(C::upAngles[0])/L::planeScale};
        const Vec witness=p+backNormal*.026;
        demand(edge(witness,up)<-.001,"raised paddle should reach the new aiming witness");
        demand(edge(witness,down)>.025,"rest paddle should not falsely reach that witness");
        demand(L::sweptUpstroke(i,C::restAngles[i],C::upAngles[i],witness,witness).has_value(),
               "timed upward sweep reaches matching ball neighborhood");
        demand(!L::sweptUpstroke(i,C::upAngles[i],C::upAngles[i],witness,witness),
               "held paddle cannot kick twice");
        demand(!L::sweptUpstroke(i,C::upAngles[i],C::restAngles[i],witness,witness),
               "falling paddle cannot kick");
        const Vec tooFar=witness+backNormal*.015;
        demand(!L::sweptUpstroke(i,C::restAngles[i],C::upAngles[i],tooFar,tooFar),
               "nearby but unreachable ball cannot receive a kick");
        auto guide=L::lowerGuides[i];
        const Vec v=guide.b-guide.a, end=v*(L::guideEnd/C::norm(scaled(v)));
        guide.a=guide.a-end;guide.b=guide.b+end;
        demand(clearance(pivot,guide,L::guideHalf)>L::paddleShaftRadius+C::radius+.002,
               "uphill guide must not pinch the sphere against the rounded pivot");
    }
    demand(L::lowerGuides[1].a.x==C::rails[5].a.x&&L::lowerGuides[1].b.x<.15,
           "right guide must remain on playfield side of shooter lane");
    demand(L::launchSpeed(-1.)==L::launchSpeed(0.)&&L::launchSpeed(2.)==L::launchSpeed(1.)
        && L::launchSpeed(0.)<L::launchSpeed(.5)&&L::launchSpeed(.5)<L::launchSpeed(1.)
        && L::launchSpeed(1.)<2.30f,"moderate bounded launch curve");
    std::cout<<"Pinball layout PASS: mirror raised-shaft witnesses, down-paddle rejection, shooter and guide clearance, "
             <<"16 mm central down-paddle lane (minimum surplus "<<center*1000<<" mm)\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n'; return 1;}
