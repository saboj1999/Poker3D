#pragma once
#include <string_view>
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
    "step-1","step-2","sit","stand","land","turn","duck-squeak"});
inline constexpr unsigned firstMotion=10, turnIndex=15;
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
    struct Voice { HWAVEOUT output{}; WAVEHDR header{}; };
    CueQueue queue_;
    std::jthread thread_;
    bool muteTurn_{};

    static bool reclaim(Voice& v) noexcept {
        if(!(v.header.dwFlags&WHDR_PREPARED)) return true;
        if(waveOutUnprepareHeader(v.output,&v.header,sizeof(v.header))!=MMSYSERR_NOERROR) return false;
        v.header={};
        return true;
    }
    static void open(Voice& v) noexcept {
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,outputRate,outputRate*2,2,16,0};
        if(waveOutOpen(&v.output,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR)
            v.output=nullptr;
    }
    static void submit(Voice& v,Clip& clip) noexcept {
        if(!v.output) open(v);
        if(!v.output) return;
        v.header.lpData=reinterpret_cast<LPSTR>(clip.pcm.data());
        v.header.dwBufferLength=static_cast<DWORD>(clip.pcm.size()*sizeof(std::int16_t));
        if(waveOutPrepareHeader(v.output,&v.header,sizeof(v.header))==MMSYSERR_NOERROR)
            if(waveOutWrite(v.output,&v.header,sizeof(v.header))!=MMSYSERR_NOERROR)
                static_cast<void>(reclaim(v));
    }
    void run(std::stop_token stop) noexcept {
        std::array<Clip,names.size()> clips;
        try {
            for(unsigned i=0;i<names.size();++i)
                if(i!=turnIndex) clips[i]=readMonoWav(names[i]);
            clips[turnIndex]=makeTurnClip();
        } catch (...) { return; }
        std::array<Voice,6> voices{};
        // Pre-open one voice from each lane; additional voices open only once.
        // Every driver operation is here, never on the render/input thread.
        open(voices[0]);open(voices[3]);open(voices[5]);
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
            const unsigned first=r.index==turnIndex ? 5u : movement ? 3u : 0u;
            const unsigned end=r.index==turnIndex ? 6u : movement ? 5u : 3u;
            for(unsigned i=first;i<end;++i){
                if(!reclaim(voices[i])) continue;
                submit(voices[i],clip);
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
    void enqueue(std::string_view name) noexcept {
        if(name.empty() || !thread_.joinable()) return;
        for(unsigned i=0;i<names.size();++i) if(names[i]==name){
            if(i!=turnIndex || !muteTurn_)
                static_cast<void>(queue_.push({i,std::chrono::steady_clock::now()}));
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
inline void playEffect(std::string_view name, bool movement=false) noexcept {
    static_cast<void>(movement); // The known name selects the appropriate audio lane.
#ifdef _WIN32
    AudioDetail::player().enqueue(name);
#else
    static_cast<void>(name);
#endif
}
}
