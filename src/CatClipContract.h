#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
namespace Poker3D {
enum class CatMotion { Idle,Walk,Settle,Rise,HopUp,HopDown,Laugh,GoofyWalk,Startle,HopMedium,FloorNap,RollOver,
                       Run,Stretch,SitDown,SeatedIdle,StandUp,MousePlay,MouseSwat,MouseLoop,Eat,Drink,Squat,
                       GoToSleep,Sleep,WakeUp,Dance,TurnLeft,TurnRight,LandSoft,LandHeavy,LickPaw,WashFace,GroomBody,ArchBack,Count };
struct CatClip { unsigned first,count; float seconds; };
inline constexpr CatClip catClips[]={
#ifdef POKER3D_GUNTHER_V059_FULL
#include "../assets/models/room-cat/CatClipsV059.inl"
#else
#include "../assets/models/room-cat/CatClips.inl"
#endif
};
static_assert(std::size(catClips)==static_cast<unsigned>(CatMotion::Count));
inline constexpr bool loopedCatMotion(CatMotion m) {
    return m==CatMotion::Idle || m==CatMotion::Walk || m==CatMotion::GoofyWalk ||
           m==CatMotion::Run || m==CatMotion::SeatedIdle || m==CatMotion::Sleep;
}
inline constexpr auto catClip(CatMotion m) {return catClips[static_cast<unsigned>(m)];}
inline constexpr bool playableCatMotion(CatMotion motion) {
    return static_cast<unsigned>(motion)<std::size(catClips) && catClip(motion).count!=0;
}

// Validated compile-time clip ranges determine the matching cache and peer contract.
inline constexpr bool fullGuntherV059 =
#ifdef POKER3D_GUNTHER_V059_FULL
    true;
#else
    false;
#endif
inline constexpr unsigned catFrames=catClips[std::size(catClips)-1].first+catClips[std::size(catClips)-1].count;
inline constexpr bool validCatClips() {
    unsigned next=0;
    for (const auto& clip:catClips) {
        if(clip.first!=next || !(clip.seconds>0.f) || (fullGuntherV059 && clip.count<2)) return false;
        next+=clip.count;
    }
    return next==catFrames;
}
static_assert(validCatClips());
static_assert(!fullGuntherV059 || catFrames==1596);
inline unsigned catFrameIndex(CatMotion motion,float phase) {
    const auto c=catClip(playableCatMotion(motion)?motion:CatMotion::Idle);
    const float t=std::isfinite(phase)?std::clamp(phase,0.f,1.f):0.f;
    return c.first+std::min(c.count-1,static_cast<unsigned>(t*float(c.count-1)+.5f));
}
}
