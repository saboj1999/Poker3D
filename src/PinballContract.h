#pragma once
// Shared authored mechanical anchors and presentation contract. No physics,
// wallet, tickets, chips, RNG or network. x left/right, s front->rear.
// Runtime ball physics is owned by developer through PinballNativeEvents.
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
enum class Phase:std::uint8_t { Ready,Playing,GameOver,AwaitingLaunch };
enum class EventKind:std::uint8_t { None,Launch,Pop,Sling,Target,TargetBank,Lane,LaneBank,Spinner,Drain,GameOver,FlipperContact,Reset };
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
        case EventKind::FlipperContact:return "FLIPPER CONTACT";
        case EventKind::Reset:return "NEW GAME";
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
    // Exact feedback state from the native-event controller. Harnesses may
    // leave explicitLights false and use the historical visual event ring.
    bool explicitLights{},ballPoseValid{true};
    double ballNormalOffset{radius}; // native visual height above authored surface
    std::array<float,3> popFlash{},laneFlash{};
    std::array<float,2> slingFlash{},flipperFlash{};
    std::array<float,5> targetFlash{};
    std::array<float,4> routeFlash{}; // visual only; no score or wire change
    float spinnerFlash{};
    std::uint64_t spinnerSerial{},visualReset{};

};
}
