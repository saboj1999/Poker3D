#include "RouletteFoleyPlayer.h"
#include "SceneAmbience.h"
#include <cassert>
#include <iostream>
#include <numeric>

int main() {
    namespace A=Poker3D::SceneAmbience;
    using S=A::Scene;using L=A::Level;
    static_assert(A::parse("off")==L::Off && A::parse("quiet")==L::Quiet &&
                  A::parse("standard")==L::Standard && A::parse("")==L::Quiet && A::parse("bad")==L::Quiet);
    static_assert(A::select(false,true)==S::Silent && A::select(true,false)==S::Hall && A::select(true,true)==S::Night);
    A::Envelope envelope;
    envelope.aim(S::Night,L::Quiet);
    auto mid=envelope.advance(A::fadeSamples/2);
    assert(std::abs(mid[1]-.0325f)<.00001f && mid[0]==0.f);
    auto night=envelope.advance(A::fadeSamples/2);
    assert(night[0]==0.f && night[1]==.065f);
    envelope.aim(S::Hall,L::Quiet);
    mid=envelope.advance(A::fadeSamples/2);
    assert(mid[0]>0.f && mid[1]>0.f && std::abs(mid[0]+mid[1]-.065f)<.00001f);
    envelope.aim(S::Night,L::Quiet); // Rapid door reversal: no step in current level.
    auto reversed=envelope.advance(0);
    assert(reversed==mid);
    envelope.advance(A::fadeSamples);
    envelope.aim(S::Night,L::Off);
    assert(envelope.active() && envelope.advance(A::fadeSamples)==A::Gains{} && !envelope.active());
#ifdef _WIN32
    std::array<Poker3D::AudioDetail::Clip,2> data{};
    A::Clips clips{};
    for(unsigned i=0;i<data.size();++i){
        data[i]=Poker3D::AudioDetail::readMonoWav(A::names[i]);
        assert(data[i].rate==A::sampleRate && data[i].pcm.size()>A::sampleRate &&
               data[i].pcm.size()<=3u*A::sampleRate);
        clips[i]=data[i].pcm;
        const auto last=data[i].pcm.back(),first=data[i].pcm.front();
        assert(std::abs(int(last)-int(first))<400); // No wrap click.
    }
    A::Mixer quiet,standard,muted;
    std::array<std::int16_t,2*A::sampleRate> q{},s{},z{},joined{};
    quiet.add(q,clips,S::Hall,L::Quiet);
    standard.add(s,clips,S::Hall,L::Standard);
    muted.add(z,clips,S::Hall,L::Off);
    const auto sum=[](const auto& range){
        return std::accumulate(range.begin(),range.end(),0LL,[](long long n,std::int16_t p){return n+std::abs(int(p));});
    };
    assert(sum(q)>0 && sum(s)>1.8*double(sum(q)) && sum(s)<2.1*double(sum(q)) && sum(z)==0);
    for(unsigned i=0;i<joined.size();i+=2){joined[i]=2000;joined[i+1]=1000;}
    quiet.add(joined,clips,S::Night,L::Quiet);
    for(unsigned i=0;i<joined.size();i+=2) {
        assert(int(joined[i])-int(joined[i+1])==1000); // Existing stereo foreground untouched.
        assert(std::abs(int(joined[i])-2000) < 650); // The quiet bed stays substantially below the foreground.
    }
    quiet.add(z,clips,S::Silent,L::Quiet);
    assert(!quiet.active(S::Silent,L::Quiet));
#endif
    std::cout<<"Scene ambience PASS: authored hall/night PCM, off/quiet/standard, 650 ms crossfade, rapid reversal, quiet foreground coexistence and stop.\n";
}
