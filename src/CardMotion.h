#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace Poker3D::CardMotion {
// Render-only cards addressed by stable semantic slot IDs, not by card identity.
// Positions and yaw are in the caller's local table frame (metres and radians).
// The caller, never this class, constructs the recipient-authorized projection.
enum class Surface : std::uint8_t { Absent, Back, Face };
struct Pose {
    float x{},y{},z{},yaw{};
    friend constexpr bool operator==(const Pose&,const Pose&)=default;
};
struct Target {
    Surface surface=Surface::Absent;
    std::uint8_t face{}; // 1+suit*13+(rank-2), Ace=14; always 0 for Back/Absent
    Pose pose{};
    unsigned order{};
    friend constexpr bool operator==(const Target&,const Target&)=default;
};
struct Stamp { std::uint64_t round{}, revision{}; };
// Rebase only after clearing Track for a new room/table lifetime. Explicit
// Baseline installs already-present cards without replay on a late join/scene attach.
enum class Observe { Live, Baseline };
struct Sample {
    Pose pose{};
    Surface surface=Surface::Absent;
    std::uint8_t face{};
    float roll{}; // unsigned radians toward edge-on, caller swaps mesh after midpoint
    constexpr bool visible() const {return surface!=Surface::Absent;}
};
struct SlotSamples {Sample card{}, collecting{};};
inline constexpr float pi=3.14159265358979323846f;
inline constexpr float dealSeconds=.42f, dealStagger=.067f, flipSeconds=.24f, collectSeconds=.36f;
inline constexpr float maxDealDelay=.80f, moveSeconds=.22f;
inline bool validPose(Pose p) {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && std::isfinite(p.yaw) &&
           std::abs(p.x)<1.e6f && std::abs(p.y)<1.e6f && std::abs(p.z)<1.e6f && std::abs(p.yaw)<10000.f;
}
inline Target sanitized(Target t) {
    if((t.surface!=Surface::Face && t.surface!=Surface::Back) || !validPose(t.pose)) return {};
    if(t.surface==Surface::Face && (t.face==0 || t.face>52)) t.surface=Surface::Back;
    if(t.surface!=Surface::Face) t.face=0;
    return t;
}
inline float ease(float t) {return t*t*(3.f-2.f*t);}
inline Pose interpolate(Pose a,Pose b,float t,float lift=0.f) {
    const float u=ease(t);
    return {a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u+lift*4.f*t*(1.f-t),a.z+(b.z-a.z)*u,
            a.yaw+std::remainder(b.yaw-a.yaw,2.f*pi)*u};
}
// Per-game timing policies preserve unrelated render paths.
struct DefaultTiming {static constexpr float deal=dealSeconds,stagger=dealStagger,maxDelay=maxDealDelay,flip=flipSeconds,move=moveSeconds;};
struct BaccaratTiming:DefaultTiming {static constexpr float deal=.66f,stagger=.62f,maxDelay=3.10f;};
struct CasualTiming:DefaultTiming {static constexpr float deal=.72f,stagger=.115f,maxDelay=1.84f,flip=.48f,move=.36f;};
template<std::size_t N,class Timing=DefaultTiming>
class Track {
    enum class Phase : std::uint8_t {None, Rest, Deal, Flip, Move, Collect};
    struct Motion {
        Phase phase=Phase::None;
        Target finish{};
        Pose from{};
        float age{},duration{};
        float startRoll{};
        bool beganFaceUp{};
    };
    std::array<Motion,N> active_{},collecting_{};
    std::array<Target,N> desired_{};
    Stamp last_{};
    static Motion rest(Target t){return {t.surface==Surface::Absent?Phase::None:Phase::Rest,t,t.pose,0,0,0,false};}
    static void tickMotion(Motion& m,float dt) {
        if(m.phase!=Phase::None && m.phase!=Phase::Rest) {
            m.age+=dt;
            if(m.age>=m.duration) m=m.phase==Phase::Collect?Motion{}:rest(m.finish);
        }
    }
    static Sample pose(const Motion& m) {
        if(m.phase==Phase::None || m.age<0.f) return {};
        if(m.phase==Phase::Rest) return {m.finish.pose,m.finish.surface,m.finish.face,0};
        const auto t=std::clamp(m.age/m.duration,0.f,1.f);
        const auto lift=m.phase==Phase::Deal?.10f:m.phase==Phase::Collect?.07f:0.f;
        const auto p=interpolate(m.from,m.finish.pose,t,lift);
        if(m.phase==Phase::Collect) return {p,Surface::Back,0,m.startRoll*(1.f-t)};
        if(m.finish.surface!=Surface::Face) return {p,Surface::Back,0,m.startRoll*(1.f-t)};
        if(m.beganFaceUp) return {p,Surface::Face,m.finish.face,m.startRoll*(1.f-t)};
        // The front is first emitted at the edge-on midpoint; before then
        // a renderer can only request a generic back, even if the host sent a face.
        const auto flip=m.phase==Phase::Deal?std::clamp((t-.46f)/.54f,0.f,1.f):t;
        const float roll=flip<.5f ? m.startRoll+(pi*.5f-m.startRoll)*(2.f*flip)
                                 : pi*(1.f-flip);
        return flip>=.5f?Sample{p,Surface::Face,m.finish.face,roll}:Sample{p,Surface::Back,0,roll};
    }
    void collect(std::size_t i,Sample prior,Pose discard) {
        if(!prior.visible()) return;
        auto to=validPose(discard)?discard:prior.pose;
        to.y+=.00025f*float(i%36); // small stack bias; do not change authored x/z
        collecting_[i]={Phase::Collect,{Surface::Back,0,to,0},prior.pose,0,collectSeconds,prior.roll,false};
    }
    static Motion deal(Target t,Pose shoe) {
        const auto delay=std::min(Timing::maxDelay,Timing::stagger*float(std::min(t.order,16u)));
        return {Phase::Deal,t,validPose(shoe)?shoe:t.pose,-delay,Timing::deal,0,false};
    }
public:
    void clear(){*this={};}
    bool observe(Stamp stamp,const std::array<Target,N>& targets,Pose shoe,Pose discard,Observe mode=Observe::Live) {
        if(!stamp.round || !stamp.revision || (last_.round && (stamp.round<last_.round ||
           (stamp.round==last_.round && stamp.revision<=last_.revision)))) return false;
        const bool baseline=!last_.round || mode==Observe::Baseline;
        const bool newRound=last_.round && stamp.round!=last_.round;
        last_=stamp;
        for(std::size_t i=0;i<N;++i) {
            auto next=sanitized(targets[i]);
            auto& old=desired_[i];
            auto& m=active_[i];
            const bool same=old.surface==next.surface && old.face==next.face && old.pose==next.pose;
            if(baseline) {
                m=rest(next);collecting_[i]={};
            } else if(newRound) {
                collect(i,pose(m),discard);
                m=next.surface==Surface::Absent?Motion{}:deal(next,shoe);
            } else if(!same) {
                const auto current=pose(m);
                if(next.surface==Surface::Absent) {
                    collect(i,current,discard);
                    m={};
                } else if(old.surface==Surface::Absent) {
                    m=deal(next,shoe);
                } else if(m.phase==Phase::Deal && m.age<0.f) {
                    m.finish=next; // unchanged flight timing before launch
                } else if(old.surface==Surface::Face && next.surface==Surface::Face && old.face!=next.face) {
                    // Slot changed identity within a round: e.g. a split moves
                    // a card into another role. Never continue displaying old face.
                    collect(i,current,discard);
                    m=deal(next,shoe);
                } else {
                    const bool faceAlreadyShown=current.surface==Surface::Face && next.surface==Surface::Face &&
                                                current.face==next.face;
                    const bool reveal=next.surface==Surface::Face && !faceAlreadyShown;
                    m={reveal?Phase::Flip:Phase::Move,next,current.visible()?current.pose:next.pose,
                       0,reveal?Timing::flip:Timing::move,current.roll,faceAlreadyShown};
                }
            }
            old=next; // contains no back/absent identity
        }
        return true;
    }
    // A split moves an already authorized physical card into an empty slot.
    // An absent/hidden/mismatched source must not become a revealed split card.
    bool carryFace(std::size_t from,std::size_t to,std::uint8_t face) {
        if(from>=N || to>=N || from==to || face==0 ||
           desired_[from].surface!=Surface::Face || desired_[from].face!=face ||
           desired_[to].surface!=Surface::Absent) return false;
        desired_[to]=desired_[from];active_[to]=active_[from];
        desired_[from]={};active_[from]={};
        return true;
    }
    void tick(float dt) {
        if(!std::isfinite(dt) || dt<=0) return;
        dt=std::min(dt,.25f);
        for(std::size_t i=0;i<N;++i){tickMotion(active_[i],dt);tickMotion(collecting_[i],dt);}
    }
    bool settled() const {
        return std::all_of(active_.begin(),active_.end(),[](const Motion& m){return m.phase==Phase::None || m.phase==Phase::Rest;});
    }
    SlotSamples sample(std::size_t i) const {return i<N?SlotSamples{pose(active_[i]),pose(collecting_[i])}:SlotSamples{};}
};
}
