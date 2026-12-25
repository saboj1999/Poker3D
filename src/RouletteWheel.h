#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
#include <string_view>
#include <utility>
#include <glm/glm.hpp>

namespace Poker3D::RouletteWheel {
struct Profile { double r, height; };
struct Pocket { std::string_view label; glm::vec3 localCenter; };
#include "RouletteWheelV022.inl"

inline constexpr float ballRadius=.0103f;
inline constexpr double tau=2*std::numbers::pi_v<double>;
inline constexpr double stepSeconds=1.0/480.0;
inline constexpr double outerCenter=.417-ballRadius;
inline constexpr double innerCenter=.179+ballRadius;
inline constexpr double fretBand=.251;
inline constexpr double wedge=.5*tau/pockets.size();
inline constexpr glm::vec3 displayBall{.402f,.176f,0.f};

inline double wrap(double a) noexcept { return std::remainder(a,tau); }
inline double pocketAngle(unsigned i) noexcept {
    const auto p=pockets[i].localCenter;
    return std::atan2(double(p.x),double(p.z));
}
inline unsigned nearestPocket(double rotorLocalAngle) noexcept {
    double shortest=std::numeric_limits<double>::max();unsigned result=0;
    for(unsigned i=0;i<pockets.size();++i) {
        const double gap=std::abs(wrap(rotorLocalAngle-pocketAngle(i)));
        if(gap<shortest) {shortest=gap;result=i;}
    }
    return result;
}
inline std::pair<double,double> support(double r) noexcept {
    auto upper=std::upper_bound(profiles.begin(),profiles.end(),r,
        [](double x,const Profile& k){return x<k.r;});
    if(upper==profiles.begin())++upper;
    if(upper==profiles.end())--upper;
    const auto a=*(upper-1),b=*upper;
    const double slope=(b.height-a.height)/(b.r-a.r);
    return {a.height+slope*(std::clamp(r,a.r,b.r)-a.r),slope};
}
struct Frame {
    glm::vec3 ballLocal=displayBall;
    float rotorYaw=0.f; // radians about +Y
    bool spinning=false;
    std::optional<std::string_view> pocket{};
};
class Simulation {
    static constexpr double gravity=9.81;
    double rotor_=0, rotorSpeed_=0, theta_=0, tangential_=0, r_=.402, radial_=0, left_=0, dwell_=0;
    bool running_=false, started_=false;
    std::optional<unsigned> barrier_, result_;
    void substep() noexcept {
        constexpr auto h=stepSeconds;
        rotorSpeed_*=std::exp(-.21*h);
        rotor_=wrap(rotor_+rotorSpeed_*h);
        const auto floor=support(r_);
        const auto slope=floor.second;
        // Gravity down the authored track and outward centrifugal motion.
        radial_+=(tangential_*tangential_/r_ - gravity*slope/(1+slope*slope))*h;
        radial_*=std::exp(-(barrier_?8.0:2.2)*h);
        r_+=radial_*h;
        if(r_>outerCenter){r_=outerCenter;if(radial_>0)radial_*=-.28;}
        if(r_<innerCenter){r_=innerCenter;if(radial_<0)radial_*=-.21;}
        if(barrier_) {
            const double carry=rotorSpeed_*r_;
            tangential_=carry+(tangential_-carry)*std::exp(-8.0*h);
        } else tangential_*=std::exp(-.18*h);
        theta_=wrap(theta_+tangential_/r_*h);
        // Finite radius contacts with the two walls of the *physical* sector.
        // The lower of the measured fret crests is 0.114m, pocket floor 0.104m.
        if(!barrier_ && r_<fretBand && support(r_).first <= .114) barrier_=nearestPocket(theta_-rotor_);
        if(!barrier_)return;
        const double middle=pocketAngle(*barrier_);
        const double side=std::max(.004,wedge-std::asin(std::min(.99,double(ballRadius)/r_)));
        const double inPocket=wrap(theta_-rotor_-middle);
        if(std::abs(inPocket)>side) {
            theta_=wrap(rotor_+middle+std::copysign(side,inPocket));
            const double carry=rotorSpeed_*r_;
            if((tangential_-carry)*inPocket>0) tangential_=carry-.27*(tangential_-carry);
        }
        if(r_>=.229)r_=std::min(r_,fretBand);
        if(std::abs(radial_)<.016 && std::abs(tangential_-rotorSpeed_*r_)<.023 && r_<.231) dwell_+=h;
        else dwell_=0;
        if(dwell_>=.45) {
            result_=nearestPocket(theta_-rotor_);
            running_=false;rotorSpeed_=0;
        }
    }
public:
    void start(double wheelPhase=0) noexcept {
        // The phase (and thus the result) describes the observed initial rotor angle,
        // not a preselected winning number. Host supplies stochastic initial phase.
        rotor_=std::isfinite(wheelPhase)?wrap(wheelPhase):0;
        rotorSpeed_=.83;theta_=tau*.08;tangential_=-2.55;r_=.402;radial_=.02;left_=0;dwell_=0;
        barrier_.reset(); result_.reset();started_=true;running_=true;
    }
    void advance(double frameSeconds) noexcept {
        if(!running_||!std::isfinite(frameSeconds)||frameSeconds<=0) return;
        left_+=std::min(frameSeconds,.10);
        // Budget <= 49 contacts per game tick, no variable wall step.
        unsigned steps=0;
        while(running_ && left_+1.e-12>=stepSeconds && steps++<49) {
            left_-=stepSeconds;substep();
        }
    }
    Frame frame() const noexcept {
        if(!started_)return {};
        const auto height=support(r_).first+ballRadius;
        return {{float(std::sin(theta_)*r_),float(height),float(std::cos(theta_)*r_)},
                float(rotor_),running_,result_?std::optional{pockets[*result_].label}:std::nullopt};
    }
};
}
