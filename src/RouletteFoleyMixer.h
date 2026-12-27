#pragma once
#include "RouletteAudioTrace.h"
#include <algorithm>
#include <array>
#include <span>
#include <limits>

namespace Poker3D::RouletteAudio {
constexpr unsigned wheelCount=2,clipCount=5,sampleRate=24000;
inline constexpr std::array<const char*,clipCount> clipNames{{
    "roulette-wheel-release","roulette-wheel-roll-fast","roulette-wheel-roll-slow",
    "roulette-wheel-contact","roulette-wheel-pocket"
}};
constexpr std::array<unsigned,cueCount> cueClip{0,3,4};
using Controls=std::array<State,wheelCount>;
using Clips=std::array<std::span<const std::int16_t>,clipCount>;
class Mixer {
    struct Wheel {
        std::array<std::uint16_t,cueCount> seen{};
        std::array<std::size_t,cueCount> cursor{};
        std::array<bool,cueCount> playing{};
        std::array<float,2> loop{};
        float speed{},l{},r{};
    };
    std::array<Wheel,wheelCount> wheels_{};
    static float loop(const std::span<const std::int16_t> clip,float& at,float step) {
        if(clip.empty()) return 0.f;
        const auto i=static_cast<std::size_t>(at);
        const float u=at-static_cast<float>(i);
        const auto a=static_cast<float>(clip[i]),b=static_cast<float>(clip[(i+1)%clip.size()]);
        at+=step;
        while(at>=static_cast<float>(clip.size())) at-=static_cast<float>(clip.size());
        return a+(b-a)*u;
    }
public:
    bool active(const Controls& controls) {
        bool any=false;
        for(unsigned i=0;i<wheels_.size();++i){
            auto& w=wheels_[i];const auto& s=controls[i];
            if(!s.audible) {
                w.playing={};w.seen=s.events;w.speed=w.l=w.r=0.f;
            } else {
                any|=s.speed>0.f || w.seen!=s.events ||
                    std::any_of(w.playing.begin(),w.playing.end(),[](bool live){return live;});
            }
        }
        return any;
    }
    void write(std::span<std::int16_t> output,const Controls& in,const Clips& clips) {
        std::fill(output.begin(),output.end(),std::int16_t{});
        for(unsigned i=0;i<wheels_.size();++i){
            auto& w=wheels_[i];
            const auto& s=in[i];
            if(!s.audible) {
                w.playing={};w.seen=s.events;w.speed=w.l=w.r=0.f;continue;
            }
            for(unsigned e=0;e<cueCount;++e) if(w.seen[e]!=s.events[e]){
                w.seen[e]=s.events[e];w.cursor[e]=0;w.playing[e]=true;
            }
            const auto targetSpeed=std::clamp(s.speed,0.f,3.f);
            if(targetSpeed==0.f)w.speed=0.f; // End of roll never keeps the loop running.
            for(std::size_t f=0;f+1<output.size();f+=2){
                w.speed+=(targetSpeed-w.speed)*.006f;
                w.l+=(std::clamp(s.left,0.f,1.f)-w.l)*.009f;
                w.r+=(std::clamp(s.right,0.f,1.f)-w.r)*.009f;
                const float blend=std::clamp((w.speed-.35f)/1.2f,0.f,1.f);
                float sample=0.f;
                if(w.speed>.025f) {
                    const auto fast=loop(clips[1],w.loop[0],.72f+.15f*w.speed);
                    const auto slow=loop(clips[2],w.loop[1],.55f+.25f*w.speed);
                    sample+=(fast*blend+slow*(1.f-blend))*std::min(.82f,w.speed*.85f);
                }
                for(unsigned e=0;e<cueCount;++e) if(w.playing[e]){
                    const auto clip=clips[cueClip[e]];
                    if(w.cursor[e]<clip.size()) sample+=static_cast<float>(clip[w.cursor[e]++])*.65f;
                    else w.playing[e]=false;
                }
                const auto sum=[](std::int16_t a,float b){
                    return static_cast<std::int16_t>(std::clamp(float(a)+b,-32768.f,32767.f));
                };
                output[f]=sum(output[f],sample*w.l);
                output[f+1]=sum(output[f+1],sample*w.r);
            }
        }
    }
};
}
