#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "JukeboxRoom.h"
#include "GameAudio.h" // Windows waveOut API and the existing winmm link dependency.

namespace Poker3D::LocalMusic {
struct Track { std::string title; std::filesystem::path file; std::string id{}; };
using Catalog=std::vector<Track>;
inline constexpr std::size_t maxTracks=4;
enum class State { Idle, Loading, Playing, Unavailable };
struct Status { State state{}; unsigned track{}; };
struct Gain { unsigned percent=100; bool muted=false; };
// Smooth distance falloff on the listener's horizontal world position, in metres.
inline unsigned proximityPercent(float dx,float dz,bool sameInterior,unsigned sourcePercent=100,bool boostedMax=true) noexcept {
    if(!sameInterior || !sourcePercent || !std::isfinite(dx) || !std::isfinite(dz)) return 0;
    constexpr float nearMetres=2.f;
    // Solo source steps are 8/10/12/18 m. Retain the prior online range.
    const float power=static_cast<float>(std::min(100u,sourcePercent));
    const float farMetres=6.f+.08f*power+
        (boostedMax ? .16f*std::max(0.f,power-75.f) : 0.f);
    const float squared=dx*dx+dz*dz;
    if(squared>=farMetres*farMetres) return 0;
    if(squared<=nearMetres*nearMetres) return 100;
    const float t=(std::sqrt(squared)-nearMetres)/(farMetres-nearMetres);
    return static_cast<unsigned>(100.f*(1.f-t*t*(3.f-2.f*t))+.5f);
}
struct StereoGain {unsigned left=100,right=100; friend constexpr bool operator==(StereoGain,StereoGain)=default;};
inline StereoGain spatialStereo(unsigned gain,float pan) {
    gain=std::min(gain,100u);
    if(!std::isfinite(pan)) pan=0.f;
    pan=std::clamp(pan,-.85f,.85f);
    return {static_cast<unsigned>(float(gain)*(1.f-std::max(0.f,pan))+.5f),
            static_cast<unsigned>(float(gain)*(1.f+std::min(0.f,pan))+.5f)};
}
class Volume {
    static constexpr unsigned muteBit=128;
    std::atomic<unsigned> control_{100};
public:
    Gain get() const {
        const auto bits=control_.load(std::memory_order_relaxed);
        return {bits & (muteBit-1),(bits&muteBit)!=0};
    }
    // These commands have a single producer: the local menu/input thread.
    void cycle() {
        const auto v=get();
        set(v.percent>=100u ? 25u : (v.percent/25u+1u)*25u);
    }
    void set(unsigned percent) {
        const auto v=get();
        control_.store(std::clamp(percent,25u,100u)|(v.muted?muteBit:0u),std::memory_order_relaxed);
    }
    void toggleMute() {control_.fetch_xor(muteBit,std::memory_order_relaxed);}
    unsigned effective() const {const auto v=get(); return v.muted?0:v.percent;}
};
inline constexpr std::int16_t scaledSample(std::int16_t sample,unsigned percent) {
    return static_cast<std::int16_t>(static_cast<std::int32_t>(sample)*static_cast<int>(std::min(100u,percent))/100);
}

inline bool localAbsolute(const std::filesystem::path& p) {
#ifdef _WIN32
    const auto root=p.root_name().native();
    return p.is_absolute() && root.size()==2 && root[1]==L':';
#else
    return p.is_absolute() && p.native().compare(0,2,"//")!=0;
#endif
}

template<class Exists> Catalog readCatalog(std::istream& in,Exists exists) {
    Catalog out;
    std::array<char,4097> row{};
    for(unsigned line=0;line<64 && out.size()<maxTracks && in.getline(row.data(),row.size());++line) {
        std::string text(row.data());
        if(!text.empty() && text.back()=='\r') text.pop_back();
        const auto first=text.find('\t');
        if(text.empty() || text[0]=='#' || first==0 || first==std::string::npos) continue;
        const auto second=text.find('\t',first+1);
        std::string id,title;
        std::size_t pathAt;
        if(second==std::string::npos) {
            title=text.substr(0,first); pathAt=first+1;
        } else {
            id=text.substr(0,first); title=text.substr(first+1,second-first-1); pathAt=second+1;
            if(!JukeboxRoom::validId(id) || text.find('\t',pathAt)!=std::string::npos ||
               std::any_of(out.begin(),out.end(),[&](const Track& track){return track.id==id;})) continue;
        }
        if(title.empty() || title.size()>48) continue;
        const std::u8string utf8(text.begin()+static_cast<std::ptrdiff_t>(pathAt),text.end());
        const std::filesystem::path file(utf8);
        if(!localAbsolute(file) || (file.extension()!=".wav" && file.extension()!=".WAV")) continue;
        if(!exists(file)) continue;
        out.push_back({std::move(title),file,std::move(id)});
    }
    return out;
}

#ifdef _WIN32
// One private Windows device/stream; independent of the short game cues.
class WaveStream {
    static constexpr std::uint32_t bufferSize=16384;
    std::ifstream file_;
    HWAVEOUT out_{};
    struct Block {WAVEHDR header{}; std::array<char,bufferSize> pcm{};};
    std::array<Block,2> blocks_{};
    unsigned next_{};
    std::uint32_t left_{},chunkBytes_{},blockAlign_{};
    StereoGain previousGain_{};
    bool haveGain_{};
    static std::uint32_t u(const char* p,unsigned n) {
        std::uint32_t out=0;
        for(unsigned i=0;i<n;++i) out|=std::uint32_t(static_cast<unsigned char>(p[i]))<<(8*i);
        return out;
    }
public:
    WaveStream()=default;
    WaveStream(const WaveStream&)=delete;
    WaveStream& operator=(const WaveStream&)=delete;
    ~WaveStream(){stop();}
    void stop() {
        if(out_) {
            waveOutReset(out_);
            for(auto& b:blocks_) if(b.header.dwFlags&WHDR_PREPARED)
                while(waveOutUnprepareHeader(out_,&b.header,sizeof(b.header))==WAVERR_STILLPLAYING)
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
            waveOutClose(out_);
        }
        out_=nullptr; for(auto& b:blocks_) b.header={}; next_=0; file_.close(); file_.clear(); left_=0; haveGain_=false;
    }
    bool open(const std::filesystem::path& path,std::uint32_t offsetMs) {
        file_.open(path,std::ios::binary);
        if(!file_) return false;
        file_.seekg(0,std::ios::end);
        const auto size=file_.tellg();
        if(size<44 || size>128*1024*1024) return false;
        file_.seekg(0);
        std::array<char,16> block{};
        if(!file_.read(block.data(),12) || std::string_view(block.data(),4)!="RIFF" ||
           std::string_view(block.data()+8,4)!="WAVE" || u(block.data()+4,4)+8ULL!=static_cast<std::uint64_t>(size)) return false;
        WAVEFORMATEX fmt{};
        std::uint32_t dataPos=0;
        // Bounds work even for oddly ordered chunks; skip unknown chunks without reading them.
        for(std::uint32_t pos=12,count=0;pos+8ULL<=static_cast<std::uint64_t>(size) && count<128;++count) {
            file_.seekg(pos);
            if(!file_.read(block.data(),8)) return false;
            const auto len=u(block.data()+4,4);
            const auto next=pos+8ULL+len+(len&1u);
            if(next>static_cast<std::uint64_t>(size)) return false;
            const std::string_view tag(block.data(),4);
            if(tag=="fmt ") {
                if(fmt.wFormatTag || len<16 || !file_.read(block.data(),16) || u(block.data(),2)!=1) return false;
                fmt.wFormatTag=WAVE_FORMAT_PCM;
                fmt.nChannels=static_cast<WORD>(u(block.data()+2,2));
                fmt.nSamplesPerSec=u(block.data()+4,4);
                fmt.nAvgBytesPerSec=u(block.data()+8,4);
                fmt.nBlockAlign=static_cast<WORD>(u(block.data()+12,2));
                fmt.wBitsPerSample=static_cast<WORD>(u(block.data()+14,2));
            } else if(tag=="data") {
                if(dataPos || !len) return false;
                left_=len; dataPos=pos+8;
            }
            pos=static_cast<std::uint32_t>(next);
        }
        if(!dataPos || !fmt.wFormatTag || (fmt.nChannels!=1 && fmt.nChannels!=2) ||
           fmt.nSamplesPerSec<8000 || fmt.nSamplesPerSec>48000 || fmt.wBitsPerSample!=16 ||
           fmt.nBlockAlign!=2*fmt.nChannels || fmt.nAvgBytesPerSec!=fmt.nBlockAlign*fmt.nSamplesPerSec ||
           left_%fmt.nBlockAlign) return false;
        // Keep at most about 50 ms queued, even for 8 kHz mono.
        blockAlign_=fmt.nBlockAlign;
        chunkBytes_=std::min((bufferSize/4u)*blockAlign_,blockAlign_*static_cast<std::uint32_t>(fmt.nSamplesPerSec/40u));
        const auto bytes=std::uint64_t(offsetMs)*fmt.nSamplesPerSec/1000u*fmt.nBlockAlign;
        if(bytes>=left_) return false;
        left_-=static_cast<std::uint32_t>(bytes);
        file_.seekg(static_cast<std::streamoff>(dataPos+bytes));
        // Each cabinet is an independent Windows stream. Normalize mono input to
        // stereo so balance and position don't depend on the source WAV channels.
        fmt.nChannels=2;fmt.nBlockAlign=4;fmt.nAvgBytesPerSec=4*fmt.nSamplesPerSec;
        return file_ && waveOutOpen(&out_,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)==MMSYSERR_NOERROR;
    }
    // Positive: stream alive; zero: EOF; negative: I/O or output failure.
    int pump(StereoGain gain) {
        for(unsigned count=0;count<blocks_.size();++count) {
            auto& b=blocks_[next_];
            auto& header=b.header;
            if(header.dwFlags&WHDR_PREPARED) {
                const auto done=waveOutUnprepareHeader(out_,&header,sizeof(header));
                if(done==WAVERR_STILLPLAYING) return 1;
                if(done!=MMSYSERR_NOERROR) return -1;
                header={};
            }
            next_=(next_+1)%static_cast<unsigned>(blocks_.size());
            if(!left_) continue;
            const auto bytes=std::min(left_,chunkBytes_);
            if(!file_.read(b.pcm.data(),bytes)) return -1;
            if(!haveGain_) {previousGain_=gain;haveGain_=true;}
            const auto frames=static_cast<int>(bytes/blockAlign_);
            if(gain!=StereoGain{} || previousGain_!=StereoGain{} || blockAlign_==2) {
                // Reverse iteration expands mono frames safely in the same fixed buffer.
                for(int frame=frames-1;frame>=0;--frame) {
                    const auto src=std::uint32_t(frame)*blockAlign_,dst=std::uint32_t(frame)*4u;
                    const auto rawL=static_cast<std::uint16_t>(u(b.pcm.data()+src,2));
                    const auto rawR=blockAlign_==2?rawL:static_cast<std::uint16_t>(u(b.pcm.data()+src+2,2));
                    auto put=[&](std::uint32_t at,std::uint16_t raw,unsigned before,unsigned after) {
                        const int level=int(before)*(frames-frame-1)+int(after)*(frame+1);
                        const auto sample=std::bit_cast<std::int16_t>(raw);
                        const auto scaled=static_cast<std::int16_t>(static_cast<std::int64_t>(sample)*level/(frames*100));
                        const auto out=std::bit_cast<std::uint16_t>(scaled);
                        b.pcm[at]=std::bit_cast<char>(static_cast<unsigned char>(out&255u));
                        b.pcm[at+1]=std::bit_cast<char>(static_cast<unsigned char>(out>>8));
                    };
                    put(dst,rawL,previousGain_.left,gain.left);
                    put(dst+2,rawR,previousGain_.right,gain.right);
                }
            }
            previousGain_=gain;
            header.lpData=b.pcm.data(); header.dwBufferLength=std::uint32_t(frames)*4u;
            if(waveOutPrepareHeader(out_,&header,sizeof(header))!=MMSYSERR_NOERROR ||
               waveOutWrite(out_,&header,sizeof(header))!=MMSYSERR_NOERROR) return -1;
            left_-=bytes;
        }
        for(const auto& b:blocks_) if(b.header.dwFlags&WHDR_PREPARED) return 1;
        return 0;
    }
};
#else
class WaveStream {
public:
    void stop() {}
    bool open(const std::filesystem::path&,std::uint32_t){return false;}
    int pump(StereoGain){return -1;}
};
#endif

template<class Backend=WaveStream> class Player {
    using CatalogFeed=std::atomic<std::shared_ptr<const Catalog>>;
    std::shared_ptr<CatalogFeed> catalog_=std::make_shared<CatalogFeed>();
    // A monotonically increasing command sequence lets the same track be replayed.
    std::atomic<std::uint64_t> request_{};
    std::atomic<unsigned> status_{};
    std::atomic<std::uint64_t> finished_{};
    Volume volume_;
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    std::atomic<unsigned> spatial_{100u|(100u<<8)};
    std::jthread worker_;
    void set(State s,unsigned n=0) { status_.store(static_cast<unsigned>(s)*256+n); }
    template<class Load> void start(Load load,bool publish=true) {
        worker_=std::jthread([this,load=std::move(load),publish](std::stop_token token) {
            try {
                if(publish) catalog_->store(std::make_shared<const Catalog>(load()));
                auto songs=catalog_->load();
                while(!songs && !token.stop_requested()) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(3));
                    songs=catalog_->load();
                }
                if(!songs) return;
                Backend backend;
                std::uint64_t applied=0;
                bool running=false;
                unsigned selected=0;
                while(!token.stop_requested()) {
                    const auto current=request_.load();
                    if(current!=applied) {
                        applied=current; backend.stop(); running=false;
                        selected=static_cast<unsigned>(current&255u);
                        if(selected && selected<=songs->size()) {
                            set(State::Loading,selected);
                            running=backend.open((*songs)[selected-1].file,static_cast<std::uint32_t>(current>>32));
                            if(!running) {backend.stop(); set(State::Unavailable,selected); finished_.store(applied);}
                        } else set(State::Idle);
                    }
                    if(running) {
                        const auto packed=spatial_.load(std::memory_order_relaxed);
                        const auto volume=volume_.effective();
                        const StereoGain gain{(volume*(packed&255u)+50u)/100u,
                            (volume*(packed>>8)+50u)/100u};
                        const int step=[&] {
                            if constexpr(requires {backend.pump(gain);}) return backend.pump(gain);
                            else return backend.pump(std::max(gain.left,gain.right));
                        }();
                        if(step==1) set(State::Playing,selected);
                        else {
                            backend.stop(); running=false;
                            if(step==0) set(State::Idle); else set(State::Unavailable,selected);
                            finished_.store(applied);
                        }
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(3));
                }
                backend.stop();
            } catch(...) {
                if(publish && !catalog_->load()) catalog_->store(std::make_shared<const Catalog>());
                set(State::Unavailable);
            }
        });
    }
public:
    Player() {
#ifdef _WIN32
        std::array<wchar_t,32768> value{};
        const auto len=GetEnvironmentVariableW(L"POKER3D_LOCAL_JUKEBOX",value.data(),static_cast<DWORD>(value.size()));
        if(len && len<value.size()) {
            const std::filesystem::path manifest(value.data());
            if(localAbsolute(manifest)) {start([manifest] {
                const auto actualLocal=[](const std::filesystem::path& file) {
                    const auto drive=GetDriveTypeW(file.root_path().c_str());
                    std::error_code ec;
                    return (drive==DRIVE_FIXED || drive==DRIVE_REMOVABLE) &&
                           std::filesystem::is_regular_file(file,ec);
                };
                if(!actualLocal(manifest)) return Catalog{};
                std::ifstream stream(manifest);
                return readCatalog(stream,actualLocal);
            });return;}
        }
#endif
        catalog_->store(std::make_shared<const Catalog>());
    }
    explicit Player(Catalog tracks) {start([tracks=std::move(tracks)]{return tracks;});}
    explicit Player(Player& shared):catalog_(shared.catalog_) {start([]{return Catalog{};},false);}
    auto catalog() const {return catalog_->load();}
    Status status() const {
        const unsigned s=status_.load();
        return {static_cast<State>(s/256),s%256};
    }
    std::uint64_t request(unsigned n,std::uint32_t offsetMs=0) {
        if(n>maxTracks || offsetMs>JukeboxRoom::maxAge) return 0;
        const auto sequence=((request_.load()>>8)+1)&0xffffff;
        const auto command=(std::uint64_t(offsetMs)<<32)|(sequence<<8)|n;
        request_.store(command);
        return command;
    }
    bool finished(std::uint64_t command) const {return command && finished_.load()==command;}
    Gain gain() const {return volume_.get();}
    void setSpatial(StereoGain g) noexcept {spatial_.store(std::min(g.left,100u)|(std::min(g.right,100u)<<8),std::memory_order_relaxed);}
    void setProximity(unsigned percent) noexcept {setSpatial({percent,percent});}
    void cycleVolume() {volume_.cycle();}
    void setVolume(unsigned percent) {volume_.set(percent);}
    void toggleMute() {volume_.toggleMute();}
    void stop() {request(0);}
    ~Player() {if(worker_.joinable()) {worker_.request_stop(); worker_.join();}}
};
}
