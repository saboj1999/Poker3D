#pragma once
#include "CatBehavior.h"
namespace Poker3D {
#include "../assets/models/room-cat/CatPhaseMap.inl"
inline constexpr unsigned compactCatFrames=760, compactCatVertices=9725, compactCatIndices=47016;
constexpr bool validCompactCatPhaseMap() {
    if(std::size(catPhaseRanges)!=std::size(catClips)) return false;
    unsigned nextClip=0,nextMap=0,playable=0;
    for(unsigned i=0;i<std::size(catClips);++i) {
        const auto clip=catClips[i];const auto range=catPhaseRanges[i];
        if(clip.first!=nextClip || range.first!=nextMap || !(clip.seconds>0.f) ||
           (clip.count==0)!=(range.count==0)) return false;
        if(clip.count) {
            if(clip.count<2 || range.count<clip.count || range.first+range.count>std::size(catPhaseToLocalFrame)) return false;
            if(catPhaseToLocalFrame[range.first]!=0 ||
               catPhaseToLocalFrame[range.first+range.count-1]!=clip.count-1) return false;
            for(unsigned j=1;j<range.count;++j) {
                const auto a=catPhaseToLocalFrame[range.first+j-1],b=catPhaseToLocalFrame[range.first+j];
                if(b<a || b>a+1 || b>=clip.count) return false;
            }
            ++playable;
        }
        nextClip+=clip.count;nextMap+=range.count;
    }
    return playable==28 && nextClip==compactCatFrames && nextMap==std::size(catPhaseToLocalFrame);
}
static_assert(validCompactCatPhaseMap());
inline unsigned compactCatPoseIndex(CatMotion motion,float phase) {
    const auto safe=playableCatMotion(motion)?motion:CatMotion::Idle;
    const auto clip=catClip(safe);const auto range=catPhaseRanges[static_cast<unsigned>(safe)];
    const auto t=std::isfinite(phase)?std::clamp(phase,0.f,1.f):0.f;
    const auto original=std::min(range.count-1,static_cast<unsigned>(t*float(range.count-1)+.5f));
    return clip.first+catPhaseToLocalFrame[range.first+original];
}
}
