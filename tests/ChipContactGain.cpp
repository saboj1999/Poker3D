
#include "../src/GameAudio.h"

#ifdef _WIN32
#include <iostream>

int main() {
    using namespace Poker3D::AudioDetail;
    if(!Poker3D::effectsMuted())return 1;
    std::array<Clip,names.size()> clips;
    clips[chipFeltCue]=readMonoWav(names[chipFeltCue]);
    clips[chipCeramicCue]=readMonoWav(names[chipCeramicCue]);
    static_assert(firstMotionVoice==3 && voiceCount==10);
    for(const auto id:{chipFeltCue,chipCeramicCue}) {
        const auto& clip=clips[id];
        if(clip.rate!=outputRate || clip.pcm.empty())return 3;
        std::vector<std::int16_t> out;
        // Historical zero-table-buffer condition declined a normal request.
        if(copyAttenuatedMono(clip,out,.25f))return 4;
        out.resize(chipContactCapacity(clips));
        if(!copyAttenuatedMono(clip,out,.25f))return 5;
        bool signal=false;
        for(std::size_t i=0;i<clip.pcm.size();++i) {
            if(out[i]!=static_cast<std::int16_t>(clip.pcm[i]*.25f))return 6;
            signal|=out[i]!=0;
        }
        if(!signal)return 7;
    }
    std::cout<<"Muted chip gain regression PASS: existing bet/raise load and produce exact quarter-gain mono samples in the unchanged 3/10 voice layout.\n";
}
#else
int main(){return 2;}
#endif
