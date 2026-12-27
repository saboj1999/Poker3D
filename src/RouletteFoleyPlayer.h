#pragma once
#include "RouletteFoleyMixer.h"
#include "SceneAmbience.h"
#include "GameAudio.h"

namespace Poker3D::RouletteAudio {
#ifdef _WIN32
inline constexpr std::array recordedLoops{"roulette-wheel-roll-recorded-fast","roulette-wheel-roll-recorded-slow"};
inline AudioDetail::Clip loadWheelClip(unsigned index,bool preferRecorded=true) {
    if(index>=clipCount)return {};
    if(preferRecorded && index>=1 && index<=2) {
        auto recorded=AudioDetail::readMonoWav(recordedLoops[index-1]);
        if(recorded.rate==sampleRate && !recorded.pcm.empty())return recorded;
    }
    return AudioDetail::readMonoWav(clipNames[index]);
}
#endif
class Player {
    SceneAmbience::Level ambience_;
#ifdef _WIN32
    struct Message {
        std::atomic<std::uint32_t> mix{};
        std::array<std::atomic<std::uint16_t>,cueCount> cues{};
    };
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free && std::atomic<std::uint16_t>::is_always_lock_free);
    std::array<Message,wheelCount> messages_{};
    std::atomic<unsigned> scene_{static_cast<unsigned>(SceneAmbience::Scene::Silent)};
    std::jthread thread_;
    const bool muted_=effectsMuted();
    bool failed_{};
    void ensureRunning() noexcept {
        if(!muted_ && !failed_ && !thread_.joinable())
            try {thread_=std::jthread([this](auto token){run(token);});} catch(...) {failed_=true;}
    }
    static constexpr unsigned frames=240;
    struct Buffer {std::array<std::int16_t,frames*2> pcm{};WAVEHDR header{};bool queued{};};
    static unsigned encode(float x,float scale) {
        return std::isfinite(x)?static_cast<unsigned>(std::round(std::clamp(x*scale,0.f,255.f))):0u;
    }
    Controls read() const {
        Controls out{};
        for(unsigned i=0;i<wheelCount;++i){
            const auto m=messages_[i].mix.load(std::memory_order_acquire);
            auto& o=out[i];
            o.audible=(m>>24)!=0;o.left=float(m&255u)/255.f;o.right=float((m>>8)&255u)/255.f;
            o.speed=float((m>>16)&255u)/85.f;
            for(unsigned e=0;e<cueCount;++e) o.events[e]=messages_[i].cues[e].load(std::memory_order_relaxed);
        }
        return out;
    }
    void run(std::stop_token stop) noexcept {
        std::array<AudioDetail::Clip,clipCount> data{};
        Clips clips{};
        static_assert(SceneAmbience::sampleRate==sampleRate);
        std::array<AudioDetail::Clip,SceneAmbience::names.size()> beds{};
        SceneAmbience::Clips bedPcm{};
        try {
            for(unsigned i=0;i<clipCount;++i) {
                data[i]=loadWheelClip(i);
                if(data[i].rate==sampleRate) clips[i]=data[i].pcm;
            }
            if(ambience_!=SceneAmbience::Level::Off) for(unsigned i=0;i<beds.size();++i) {
                beds[i]=AudioDetail::readMonoWav(SceneAmbience::names[i]);
                if(beds[i].rate==sampleRate) bedPcm[i]=beds[i].pcm;
            }
        } catch(...) {return;}
        const auto empty=[](const auto c){return c.empty();};
        const bool bedAssets=std::any_of(bedPcm.begin(),bedPcm.end(),[&](const auto c){return !empty(c);});
        if(!bedAssets && std::all_of(clips.begin(),clips.end(),empty)) return;
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,sampleRate,sampleRate*4,4,16,0};
        HWAVEOUT device{};
        if(waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) return;
        std::array<Buffer,2> buffers{};
        Mixer mixer;
        SceneAmbience::Mixer bedMixer;
        for(auto& b:buffers) {
            b.header.lpData=reinterpret_cast<LPSTR>(b.pcm.data());
            b.header.dwBufferLength=static_cast<DWORD>(sizeof(b.pcm));
            if(waveOutPrepareHeader(device,&b.header,sizeof(b.header))!=MMSYSERR_NOERROR) break;
        }
        while(!stop.stop_requested()){
            const auto controls=read();
            auto scene=static_cast<SceneAmbience::Scene>(scene_.load(std::memory_order_acquire));
            if((scene==SceneAmbience::Scene::Hall && bedPcm[0].empty()) ||
               (scene==SceneAmbience::Scene::Night && bedPcm[1].empty()))
                scene=SceneAmbience::Scene::Silent;
            const bool wheelActive=mixer.active(controls);
            const bool ambienceActive=bedAssets && bedMixer.active(scene,ambience_);
            if(!wheelActive && !ambienceActive) {
                std::this_thread::sleep_for(std::chrono::milliseconds(6));continue;
            }
            for(auto& b:buffers) {
                if(!(b.header.dwFlags&WHDR_PREPARED) || (b.queued && !(b.header.dwFlags&WHDR_DONE))) continue;
                mixer.write(b.pcm,controls,clips);
                if(ambienceActive) bedMixer.add(b.pcm,bedPcm,scene,ambience_);
                b.queued=waveOutWrite(device,&b.header,sizeof(b.header))==MMSYSERR_NOERROR;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        waveOutReset(device);
        for(auto& b:buffers) if(b.header.dwFlags&WHDR_PREPARED)
            waveOutUnprepareHeader(device,&b.header,sizeof(b.header));
        waveOutClose(device);
    }
#endif
public:
    explicit Player(SceneAmbience::Level ambience=SceneAmbience::Level::Off):ambience_(ambience){}
    void setScene(SceneAmbience::Scene scene) noexcept {
#ifdef _WIN32
        if(muted_ || ambience_==SceneAmbience::Level::Off)return;
        scene_.store(static_cast<unsigned>(scene),std::memory_order_release);
        if(scene!=SceneAmbience::Scene::Silent) ensureRunning();
#else
        (void)scene;(void)ambience_;
#endif
    }
    void set(unsigned wheel,const State& state) noexcept {
#ifdef _WIN32
        if(wheel>=wheelCount || muted_) return;
        auto& m=messages_[wheel];
        for(unsigned e=0;e<cueCount;++e) m.cues[e].store(state.events[e],std::memory_order_relaxed);
        m.mix.store((unsigned(state.audible)<<24)|(encode(state.speed,85.f)<<16)|
                    (encode(state.right,255.f)<<8)|encode(state.left,255.f),std::memory_order_release);
        if(state.audible && state.speed>0.f) ensureRunning();
#else
        (void)wheel;(void)state;
#endif
    }
};
}
