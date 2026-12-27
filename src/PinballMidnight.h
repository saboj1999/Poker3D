#pragma once
// Original score-only free-play machine. No wallet, tickets, chips, RNG,
// real money, network, renderer or assets. Coordinates are metres in the
// authored playfield plane: x left/right, s front->rear. Host/solo owner
// drives fixed-step controls; visual assets read exact state and event ring.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string_view>

namespace Poker3D::PinballMidnight {
struct Vec {
    double x{},s{};
    constexpr Vec operator+(Vec v)const{return{x+v.x,s+v.s};}
    constexpr Vec operator-(Vec v)const{return{x-v.x,s-v.s};}
    constexpr Vec operator*(double k)const{return{x*k,s*k};}
    constexpr Vec operator/(double k)const{return{x/k,s/k};}
    constexpr Vec& operator+=(Vec v){x+=v.x;s+=v.s;return *this;}
};
inline constexpr double dot(Vec a,Vec b){return a.x*b.x+a.s*b.s;}
inline double norm(Vec a){return std::sqrt(dot(a,a));}
inline Vec unit(Vec a,Vec fallback={0,1}){const double n=norm(a);return n>1.e-8?a/n:fallback;}
inline constexpr double radius=.0135, halfWidth=.30, length=1.20;
inline constexpr double fixedStep=1./480., speedLimit=4.8, gravity=1.057;
inline constexpr unsigned ballsPerGame=3;
inline constexpr std::uint32_t scoreCap=999999999;
inline constexpr double pi=3.14159265358979323846;
inline constexpr Vec launchPosition{.272,.09};
inline constexpr std::array<Vec,2> pivots{{{-.115,.19},{.115,.19}}};
inline constexpr double flipperLength=.105,flipperRadius=.012;
inline constexpr std::array<double,2> restAngles{-.45,pi+.45},upAngles{.55,pi-.55};
inline constexpr std::array<Vec,3> bumpers{{{-.105,.83},{.105,.83},{0,.66}}};
inline constexpr std::array<Vec,5> targets{{{-.19,.995},{-.095,.995},{0,.995},{.095,.995},{.19,.995}}};
inline constexpr std::array<Vec,3> lanes{{{-.14,1.10},{0,1.10},{.14,1.10}}};
inline constexpr Vec spinner{.16,.58};
inline constexpr double bumperRadius=.045,targetRadius=.017,laneRadius=.028,spinnerRadius=.035,railRadius=.006;
struct Segment {Vec a,b;};
inline constexpr std::array<Segment,8> rails{{
    {{-.30,-.04},{-.30,1.08}},{{.30,-.04},{.30,1.08}},
    {{-.30,1.08},{-.18,1.20}},{{.30,1.08},{.18,1.20}},
    {{-.18,1.20},{.18,1.20}},{{.235,.095},{.235,1.03}},
    {{-.30,.22},{-.145,.11}},{{.235,.22},{.145,.11}}
}};
inline constexpr std::array<Segment,2> slings{{{{-.225,.29},{-.16,.42}},{{.225,.29},{.16,.42}}}};
enum class Phase:std::uint8_t { Ready,Playing,GameOver };
enum class EventKind:std::uint8_t { None,Launch,Pop,Sling,Target,TargetBank,Lane,LaneBank,Spinner,Drain,GameOver };
constexpr std::string_view label(EventKind k){
    switch(k){
        case EventKind::Launch:return "LAUNCH";
        case EventKind::Pop:return "POP BUMPER";
        case EventKind::Sling:return "SLINGSHOT";
        case EventKind::Target:return "STATION TARGET";
        case EventKind::TargetBank:return "STATIONS COMPLETE";
        case EventKind::Lane:return "TOP LANE";
        case EventKind::LaneBank:return "TOP LANES COMPLETE";
        case EventKind::Spinner:return "SPINNER";
        case EventKind::Drain:return "BALL DRAINED";
        case EventKind::GameOver:return "GAME OVER";
        default:return "";
    }
}
constexpr unsigned points(EventKind k){
    switch(k){
        case EventKind::Pop:return 1000;
        case EventKind::Sling:return 100;
        case EventKind::Target:return 500;
        case EventKind::TargetBank:return 2500;
        case EventKind::Lane:return 250;
        case EventKind::LaneBank:return 1500;
        case EventKind::Spinner:return 100;
        default:return 0;
    }
}
struct Event {std::uint64_t serial{};EventKind kind{};std::uint8_t index{};std::uint32_t awarded{};};
struct Input {bool launch{},left{},right{};};
struct View {
    Phase phase{Phase::Ready};
    Vec ball{launchPosition},velocity{};
    std::array<double,2> flippers{restAngles};
    double charge{};
    unsigned ballNumber{1};
    std::uint32_t score{},best{};
    std::uint8_t targetMask{},laneMask{};
    std::array<Event,16> events{};
    std::uint64_t eventSerial{};
};
inline Vec closest(Vec p,Segment s){
    const auto d=s.b-s.a;const double denom=dot(d,d);
    return denom>1.e-12?s.a+d*std::clamp(dot(p-s.a,d)/denom,0.,1.):s.a;
}
inline Vec flipperTip(unsigned i,double angle){
    return pivots[i]+Vec{std::cos(angle),std::sin(angle)}*flipperLength;
}
class Game {
    View v_{};
    double timeDebt_{};
    bool launchHeld_{};
    std::array<unsigned,3> popCooldown_{};
    std::array<unsigned,2> slingCooldown_{};
    std::array<unsigned,5> targetCooldown_{};
    std::array<bool,3> laneInside_{};
    bool spinnerInside_{};
    std::uint32_t stalledTicks_{};
    void emit(EventKind k,unsigned index=0){
        const auto requested=points(k);
        const auto gain=std::min(requested,scoreCap-v_.score);
        v_.score+=gain;v_.best=std::max(v_.best,v_.score);
        // A fixed-size sequenced ring retains several events in a physics
        // step. UI reads serials newer than its cursor, never re-awards.
        if(v_.eventSerial==std::numeric_limits<std::uint64_t>::max())return;
        const auto serial=++v_.eventSerial;
        v_.events[(serial-1)%v_.events.size()]={serial,k,static_cast<std::uint8_t>(index),gain};
    }
    static void down(unsigned& x){if(x)--x;}
    void limitSpeed(){
        const auto speed=norm(v_.velocity);
        if(speed>speedLimit)v_.velocity=v_.velocity*(speedLimit/speed);
    }
    // A bounded step is shorter than the ball radius at capped speed.
    // Resolve penetration then reflect only incoming normal velocity.
    bool circle(Vec center,double solid,double restitution,double kick){
        Vec d=v_.ball-center;double n=norm(d),distance=solid+radius;
        if(n>=distance)return false;
        const auto normal=unit(d,unit(v_.velocity*-1));
        v_.ball=center+normal*(distance+1.e-6);
        const double toward=dot(v_.velocity,normal);
        if(toward>=0)return false;
        const double outward=std::max(-toward*restitution,kick);
        v_.velocity+=normal*(outward-toward);return true;
    }
    bool segment(Segment rail,double solid,double restitution,double kick,Vec moving={}){
        const auto near=closest(v_.ball,rail);
        const Vec d=v_.ball-near;const double n=norm(d),distance=radius+solid;
        if(n>=distance)return false;
        const auto normal=unit(d,unit(v_.velocity*-1));
        v_.ball=near+normal*(distance+1.e-6);
        const auto relative=v_.velocity-moving;
        const double incoming=dot(relative,normal);
        if(incoming>=0)return false;
        const double outward=std::max(-incoming*restitution,kick);
        v_.velocity+=normal*(outward-incoming);
        return true;
    }
    void readyBall(){
        v_.phase=Phase::Ready;v_.ball=launchPosition;v_.velocity={};v_.charge=0;
        launchHeld_=false;stalledTicks_=0;laneInside_.fill(false);spinnerInside_=false;
        popCooldown_.fill(0);slingCooldown_.fill(0);targetCooldown_.fill(0);
    }
    void drain(){
        emit(EventKind::Drain,v_.ballNumber-1);
        if(v_.ballNumber>=ballsPerGame){
            v_.phase=Phase::GameOver;v_.velocity={};v_.charge=0;emit(EventKind::GameOver);return;
        }
        ++v_.ballNumber;readyBall();
    }
    void step(Input in){
        std::array<double,2> rates{};
        for(unsigned i=0;i<2;++i){
            const double target=(i==0?in.left:in.right)?upAngles[i]:restAngles[i];
            const double delta=std::clamp(target-v_.flippers[i],-18.*fixedStep,18.*fixedStep);
            v_.flippers[i]+=delta;rates[i]=delta/fixedStep;
        }
        if(v_.phase==Phase::GameOver)return;
        if(v_.phase==Phase::Ready){
            if(in.launch){launchHeld_=true;v_.charge=std::min(1.,v_.charge+fixedStep/.80);}
            else if(launchHeld_){
                // A genuine plunger impulse into the right lane, no scripted
                // teleport or random outcome. Minimum charge still reaches top.
                v_.velocity={0.,2.3+1.65*v_.charge};
                v_.phase=Phase::Playing;v_.charge=0;launchHeld_=false;emit(EventKind::Launch);
            }
            return;
        }
        for(auto& x:popCooldown_)down(x);
        for(auto& x:slingCooldown_)down(x);
        for(auto& x:targetCooldown_)down(x);
        const auto old=v_.ball;
        v_.velocity.s-=gravity*fixedStep;
        v_.velocity=v_.velocity*(1.-.19*fixedStep);
        limitSpeed();v_.ball+=v_.velocity*fixedStep;
        // 2 bounded correction passes for adjacent rails; one score per
        // contact/cooldown, sensors latch until ball leaves their area.
        for(unsigned pass=0;pass<2;++pass){
            for(const auto rail:rails)segment(rail,railRadius,.82,0.);
            for(unsigned i=0;i<2;++i){
                if(segment(slings[i],railRadius,.90,slingCooldown_[i]?0.:1.55)&&!slingCooldown_[i]){
                    slingCooldown_[i]=48;emit(EventKind::Sling,i);
                }
            }
            for(unsigned i=0;i<bumpers.size();++i){
                if(circle(bumpers[i],bumperRadius,.94,popCooldown_[i]?0.:2.15)&&!popCooldown_[i]){
                    popCooldown_[i]=58;emit(EventKind::Pop,i);
                }
            }
            for(unsigned i=0;i<targets.size();++i){
                if(circle(targets[i],targetRadius,.84,0.)&&!targetCooldown_[i]){
                    targetCooldown_[i]=58;emit(EventKind::Target,i);v_.targetMask|=std::uint8_t(1u<<i);
                    if(v_.targetMask==31){emit(EventKind::TargetBank);v_.targetMask=0;}
                }
            }
            for(unsigned i=0;i<2;++i){
                const Segment f{pivots[i],flipperTip(i,v_.flippers[i])};
                const auto arm=closest(v_.ball,f)-f.a;
                const Vec moving{-arm.s*rates[i],arm.x*rates[i]};
                segment(f,flipperRadius,.88,0.,moving);
            }
            limitSpeed();
        }
        // Swept segment-to-circle distance ensures even a sensor skim across
        // one bounded physics step is detected; latch until outside.
        for(unsigned i=0;i<lanes.size();++i){
            const bool inside=norm(v_.ball-lanes[i])<=laneRadius+radius;
            const bool swept=norm(closest(lanes[i],{old,v_.ball})-lanes[i])<=laneRadius+radius;
            if(!laneInside_[i]&&swept){
                emit(EventKind::Lane,i);v_.laneMask|=std::uint8_t(1u<<i);
                if(v_.laneMask==7){emit(EventKind::LaneBank);v_.laneMask=0;}
            }
            laneInside_[i]=inside;
        }
        const bool inside=norm(v_.ball-spinner)<=spinnerRadius+radius;
        if(!spinnerInside_&&norm(closest(spinner,{old,v_.ball})-spinner)<=spinnerRadius+radius)emit(EventKind::Spinner);
        spinnerInside_=inside;
        // A ball below the open lower edge is gone; side escape/nonfinite
        // defensive states also drain rather than manufacturing a bonus ball.
        if(!std::isfinite(v_.ball.x)||!std::isfinite(v_.ball.s)||
           v_.ball.s<-.035||std::abs(v_.ball.x)>.36||v_.ball.s>1.26){drain();return;}
        // Avoid permanent rest in the closed launch-lane corner or a rail
        // junction. A truly stationary ball is returned as a used ball, not
        // teleported to a scoring feature or granted a random impulse.
        if(norm(v_.velocity)<.025&&norm(v_.ball-old)<.00015){
            if(++stalledTicks_>=2400)drain();
        }else stalledTicks_=0;
    }
public:
    const View& view()const{return v_;}
    void restart(){const auto best=v_.best;const auto serial=v_.eventSerial;v_={};v_.best=best;v_.eventSerial=serial;timeDebt_=0;readyBall();}
    // Focus loss or leaving cancels a held plunger rather than treating the
    // next released key as a shot. Pause preserves the ball and score.
    void suspendInputs(){launchHeld_=false;v_.charge=0;timeDebt_=0;}
    // The owning simulation accumulates wall-clock seconds; render FPS has
    // no effect on rules. Drop excess pause/time-jump rather than integrate
    // a giant unsafe frame. Feed input on each normal frame.
    void advance(double elapsed,Input in){
        if(!std::isfinite(elapsed)||elapsed<=0)return;
        timeDebt_+=std::min(elapsed,.10);
        while(timeDebt_+1.e-12>=fixedStep){
            timeDebt_=std::max(0.,timeDebt_-fixedStep);step(in);
        }
    }
#ifdef POKER3D_PINBALL_TEST
    // Fixture-only precise physical launch vectors, masks and score cap
    // setup. This is never compiled into an ordinary source build.
    void testBall(Vec position,Vec speed){v_.phase=Phase::Playing;v_.ball=position;v_.velocity=speed;stalledTicks_=0;limitSpeed();}
    void testScore(std::uint32_t value){v_.score=std::min(value,scoreCap);v_.best=std::max(v_.best,v_.score);}
#endif
};
}
