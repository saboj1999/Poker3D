#pragma once
#include <string_view>
#include "ItemAudioSpatial.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#pragma push_macro("near")
#pragma push_macro("far")
#include <windows.h>
#include <mmsystem.h>
#pragma pop_macro("far")
#pragma pop_macro("near")
#include <array>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <atomic>
#include <chrono>
#include <cmath>
#include <thread>
#include <vector>
#pragma comment(lib, "winmm.lib")
#endif

namespace Poker3D {
inline bool effectsMuted() noexcept {
#ifdef _WIN32
    char mute[2]{};
    return GetEnvironmentVariableA("POKER3D_MUTE_SFX",mute,2)==1 && mute[0]=='1';
#else
    return true;
#endif
}

#ifdef _WIN32
namespace AudioDetail {
struct Clip { unsigned rate{}; std::vector<std::int16_t> pcm; };

inline Clip readMonoWav(std::string_view name) {
    std::ifstream file("assets/audio/"+std::string(name)+".wav",std::ios::binary);
    if(!file) return {};
    file.seekg(0,std::ios::end);
    const auto size=file.tellg();
    if(size<44 || size>1024*1024) return {};
    file.seekg(0,std::ios::beg);
    std::vector<unsigned char> raw(static_cast<std::size_t>(size));
    if(!file.read(reinterpret_cast<char*>(raw.data()),static_cast<std::streamsize>(raw.size()))) return {};
    const auto tag=[&](std::size_t pos,std::string_view s) {
        return std::equal(s.begin(),s.end(),raw.begin()+pos);
    };
    const auto u16=[&](std::size_t p) {
        return static_cast<std::uint16_t>(unsigned(raw[p])|(unsigned(raw[p+1])<<8));
    };
    const auto u32=[&](std::size_t p) {
        return std::uint32_t(u16(p))|(std::uint32_t(u16(p+2))<<16);
    };
    if(!tag(0,"RIFF") || !tag(8,"WAVE") || u32(4)!=raw.size()-8) return {};
    unsigned rate=0;
    std::size_t samples=0,pos=0;
    for(std::size_t i=12;i+8<=raw.size();){
        const auto len=u32(i+4);
        const auto o=i+8;
        if(len>raw.size()-o) return {};
        if(tag(i,"fmt ")) {
            if(len<16 || u16(o)!=1 || u16(o+2)!=1 || u16(o+12)!=2 || u16(o+14)!=16) return {};
            rate=u32(o+4);
            if(rate<8000 || rate>48000 || u32(o+8)!=2*rate) return {};
        } else if(tag(i,"data")) {
            if(len%2 || samples>0) return {};
            samples=len/2; pos=o;
        }
        const auto padded=static_cast<std::size_t>(len)+(len&1u);
        if(padded>raw.size()-o) return {};
        i=o+padded;
    }
    if(!rate || !samples || samples>rate*3u) return {};
    Clip clip{rate,std::vector<std::int16_t>(samples)};
    for(std::size_t i=0;i<samples;++i) clip.pcm[i]=std::bit_cast<std::int16_t>(u16(pos+i*2));
    return clip;
}

struct CueRequest {
    unsigned index{};
    float gain{1.f},rightGain{1.f};
    std::chrono::steady_clock::time_point queued{};
};
class CueQueue {
    static constexpr unsigned count=64;
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    std::array<CueRequest,count> data_{};
    std::atomic<unsigned> head_{},tail_{};
public:
    bool push(CueRequest request) noexcept {
        const auto h=head_.load(std::memory_order_relaxed);
        const auto next=(h+1)%count;
        if(next==tail_.load(std::memory_order_acquire)) return false;
        data_[h]=request;
        head_.store(next,std::memory_order_release);
        return true;
    }
    bool pop(CueRequest& request) noexcept {
        const auto t=tail_.load(std::memory_order_relaxed);
        if(t==head_.load(std::memory_order_acquire)) return false;
        request=data_[t];
        tail_.store((t+1)%count,std::memory_order_release);
        return true;
    }
};

inline constexpr unsigned outputRate=24000;
inline constexpr auto names=std::to_array<std::string_view>({
    "check","bet","raise","call","fold","deal","win","booth-open","booth-ok","booth-denied",
    "step-1","step-2","sit","stand","land","turn","duck-squeak","pistol-pop"});
inline constexpr unsigned firstMotion=10, turnIndex=15;
inline constexpr unsigned firstMotionVoice=3, turnVoice=7;
inline constexpr unsigned firstItemVoice=8, voiceCount=10, duckIndex=16;
inline Clip makeTurnClip() {
    Clip clip{outputRate,std::vector<std::int16_t>(outputRate*16/100)};
    constexpr double pi=3.141592653589793;
    for(std::size_t i=0;i<clip.pcm.size();++i) {
        const double t=static_cast<double>(i)/outputRate;
        const auto voice=[t](double start,double freq,double len) {
            const double phase=(t-start)/len;
            if(phase<=0 || phase>=1) return 0.0;
            const double env=std::sin(pi*phase);
            return env*env*(std::sin(2*pi*freq*(t-start))+.09*std::sin(4*pi*freq*(t-start)));
        };
        clip.pcm[i]=static_cast<std::int16_t>(2900*(voice(0,523.25,.092)+voice(.055,659.25,.104)));
    }
    return clip;
}

class Player {
    struct Voice {
        HWAVEOUT output{};
        WAVEHDR header{};
        std::vector<std::int16_t> adjusted;
    };
    CueQueue queue_;
    std::jthread thread_;
    bool muteTurn_{};

    static bool reclaim(Voice& v) noexcept {
        if(!(v.header.dwFlags&WHDR_PREPARED)) return true;
        if(waveOutUnprepareHeader(v.output,&v.header,sizeof(v.header))!=MMSYSERR_NOERROR) return false;
        v.header={};
        return true;
    }
    static void open(Voice& v,WORD channels=1) noexcept {
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,channels,outputRate,outputRate*channels*2u,
            static_cast<WORD>(channels*2u),16,0};
        if(waveOutOpen(&v.output,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR)
            v.output=nullptr;
    }
    static void submit(Voice& v,Clip& clip,float gain,float rightGain,bool spatial) noexcept {
        if(!v.output) open(v,spatial ? 2 : 1);
        if(!v.output) return;
        auto* samples=clip.pcm.data();
        const auto length=clip.pcm.size()*(spatial ? 2u : 1u);
        if(spatial) {
            if(v.adjusted.size()<length) return;
            for(std::size_t i=0;i<clip.pcm.size();++i) {
                v.adjusted[2*i]=static_cast<std::int16_t>(clip.pcm[i]*gain);
                v.adjusted[2*i+1]=static_cast<std::int16_t>(clip.pcm[i]*rightGain);
            }
            samples=v.adjusted.data();
        } else if(gain<1.f) {
            if(v.adjusted.size()<clip.pcm.size()) return;
            std::transform(clip.pcm.begin(),clip.pcm.end(),v.adjusted.begin(),
                [gain](std::int16_t sample){return static_cast<std::int16_t>(sample*gain);});
            samples=v.adjusted.data();
        }
        v.header.lpData=reinterpret_cast<LPSTR>(samples);
        v.header.dwBufferLength=static_cast<DWORD>(length*sizeof(std::int16_t));
        if(waveOutPrepareHeader(v.output,&v.header,sizeof(v.header))==MMSYSERR_NOERROR)
            if(waveOutWrite(v.output,&v.header,sizeof(v.header))!=MMSYSERR_NOERROR)
                static_cast<void>(reclaim(v));
    }
    void run(std::stop_token stop) noexcept {
        std::array<Clip,names.size()> clips;
        std::array<Voice,voiceCount> voices{};
        try {
            for(unsigned i=0;i<names.size();++i)
                if(i!=turnIndex) clips[i]=readMonoWav(names[i]);
            clips[turnIndex]=makeTurnClip();
            const auto stepCapacity=std::max(clips[firstMotion].pcm.size(),clips[firstMotion+1].pcm.size());
            for(unsigned i=firstMotionVoice;i<turnVoice;++i) voices[i].adjusted.resize(stepCapacity);
            std::size_t itemCapacity=0;
            for(unsigned i=duckIndex;i<clips.size();++i) itemCapacity=std::max(itemCapacity,clips[i].pcm.size());
            for(unsigned i=firstItemVoice;i<voiceCount;++i)
                voices[i].adjusted.resize(itemCapacity*2u);
        } catch (...) { return; }
        // Pre-open one voice from each lane; additional voices open only once.
        // Every driver operation is here, never on the render/input thread.
        open(voices[0]);open(voices[firstMotionVoice]);open(voices[turnVoice]);open(voices[firstItemVoice],2);
        if(std::none_of(voices.begin(),voices.end(),[](const Voice& v){return v.output!=nullptr;}))
            return;
        using namespace std::chrono;
        while(!stop.stop_requested()){
            CueRequest r;
            if(!queue_.pop(r)){std::this_thread::sleep_for(milliseconds(3));continue;}
            if(steady_clock::now()-r.queued>milliseconds(300)) continue;
            auto& clip=clips[r.index];
            if(clip.pcm.empty() || clip.rate!=outputRate) continue;
            const bool movement=r.index>=firstMotion && r.index<turnIndex;
            const bool spatial=r.index>=duckIndex;
            const unsigned first=spatial ? firstItemVoice : r.index==turnIndex ? turnVoice : movement ? firstMotionVoice : 0u;
            const unsigned end=spatial ? voiceCount : r.index==turnIndex ? turnVoice+1 : movement ? turnVoice : firstMotionVoice;
            for(unsigned i=first;i<end;++i){
                if(!reclaim(voices[i])) continue;
                const bool footsteps=r.index==firstMotion || r.index==firstMotion+1;
                submit(voices[i],clip,spatial || footsteps ? r.gain : 1.f,r.rightGain,spatial);
                break;
            }
        }
        for(auto& v:voices) if(v.output) {
            waveOutReset(v.output);
            static_cast<void>(reclaim(v));
            waveOutClose(v.output);
        }
    }
public:
    void start() {
        if(thread_.joinable() || effectsMuted()) return;
        char mute[2]{};
        muteTurn_=GetEnvironmentVariableA("POKER3D_MUTE_TURN_CUE",mute,2)==1 && mute[0]=='1';
        thread_=std::jthread([this](std::stop_token stop){run(stop);});
    }
    void enqueue(std::string_view name,float gain,float rightGain=1.f) noexcept {
        if(name.empty() || !thread_.joinable() || !std::isfinite(gain) || !std::isfinite(rightGain) ||
           (gain<=0.f && rightGain<=0.f)) return;
        for(unsigned i=0;i<names.size();++i) if(names[i]==name){
            if((i!=turnIndex || !muteTurn_) && (i>=duckIndex || gain>0.f))
                static_cast<void>(queue_.push({i,std::clamp(gain,0.f,1.f),std::clamp(rightGain,0.f,1.f),std::chrono::steady_clock::now()}));
            return;
        }
    }
    ~Player() {
        if(thread_.joinable()){thread_.request_stop();thread_.join();}
    }
};
inline Player& player(){static Player p;return p;}
}
#endif

inline void warmGameAudio() noexcept {
#ifdef _WIN32
    try {AudioDetail::player().start();} catch (...) {}
#endif
}
inline void playItemEffect(std::string_view name,ItemAudio::StereoGains gains) noexcept {
#ifdef _WIN32
    if(gains.left>0.f || gains.right>0.f) AudioDetail::player().enqueue(name,gains.left,gains.right);
#else
    static_cast<void>(name); static_cast<void>(gains);
#endif
}
inline void playEffect(std::string_view name, bool movement=false,float stepGain=1.f) noexcept {
    static_cast<void>(movement); // The known name selects the appropriate audio lane.
#ifdef _WIN32
    AudioDetail::player().enqueue(name,stepGain);
#else
    static_cast<void>(name);
    static_cast<void>(stepGain);
#endif
}
}
