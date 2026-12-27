#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <string_view>

namespace Poker3D::SceneAmbience {
enum class Scene : std::uint8_t { Silent, Hall, Night };
enum class Level : std::uint8_t { Off, Quiet, Standard };
constexpr Level parse(std::string_view setting) {
    if(setting=="quiet") return Level::Quiet;
    if(setting=="standard") return Level::Standard;
    return Level::Off;
}
constexpr Scene select(bool casino,bool outdoor) {
    return !casino?Scene::Silent:outdoor?Scene::Night:Scene::Hall;
}
inline constexpr unsigned sampleRate=24000;
inline constexpr unsigned fadeSamples=15600; // 650 ms; independent of render rate.
inline constexpr std::array<const char*,2> names{"ambience-hall","ambience-night"};
using Gains=std::array<float,2>;
using Clips=std::array<std::span<const std::int16_t>,2>;
constexpr Gains target(Scene scene,Level level) {
    const float gain=level==Level::Standard?.125f:level==Level::Quiet?.065f:0.f;
    return {scene==Scene::Hall?gain:0.f,scene==Scene::Night?gain:0.f};
}
class Envelope {
    Gains current_{},from_{},to_{};
    unsigned remain_{};
public:
    void aim(Scene scene,Level level) {
        const auto newTarget=target(scene,level);
        if(newTarget==to_) return;
        from_=current_;to_=newTarget;remain_=fadeSamples;
    }
    bool active() const {
        return current_[0]>0.f || current_[1]>0.f || to_[0]>0.f || to_[1]>0.f;
    }
    const Gains& advance(unsigned samples=1) {
        if(remain_) {
            remain_-=std::min(remain_,samples);
            const float u=1.f-float(remain_)/float(fadeSamples);
            for(unsigned i=0;i<current_.size();++i) current_[i]=std::lerp(from_[i],to_[i],u);
        }
        return current_;
    }
};

class Mixer {
    Envelope fade_;
    std::array<std::size_t,2> cursor_{};
public:
    bool active(Scene scene,Level level) {
        fade_.aim(scene,level);return fade_.active();
    }
    void add(std::span<std::int16_t> stereo,const Clips& clips,Scene scene,Level level) {
        fade_.aim(scene,level);
        if(!fade_.active())return;
        for(std::size_t frame=0;frame+1<stereo.size();frame+=2) {
            const auto& gain=fade_.advance();
            float bed=0.f;
            for(unsigned i=0;i<cursor_.size();++i) if(!clips[i].empty() && gain[i]>0.f) {
                bed+=float(clips[i][cursor_[i]])*gain[i];
                cursor_[i]=(cursor_[i]+1)%clips[i].size();
            }
            // Bed is added beneath (never attenuates) the existing wheel mix.
            const auto sample=static_cast<int>(bed);
            for(unsigned channel=0;channel<2;++channel)
                stereo[frame+channel]=static_cast<std::int16_t>(std::clamp(
                    static_cast<int>(stereo[frame+channel])+sample,-32768,32767));
        }
    }
};
}
