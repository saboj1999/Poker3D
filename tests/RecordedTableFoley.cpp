
#include "../src/RouletteFoleyPlayer.h"
#include "../src/RouletteWheel.h"
#include "../src/BetChipPhysics.h"
#include <array>
#include <cstdlib>
#include <iostream>

int main() {
    using namespace Poker3D;
    namespace A=RouletteAudio;
    namespace B=AudioDetail;
    namespace P=chipPhysics;
    if(!effectsMuted())return 1;
    A::Clips clips{};
    std::array<B::Clip,A::clipCount> buffers{};
    for(unsigned i=0;i<A::clipCount;++i) {
        buffers[i]=A::loadWheelClip(i);
        const auto old=A::loadWheelClip(i,false);
        if(buffers[i].rate!=24000 || buffers[i].pcm.empty() || old.pcm.empty())return 2;
        if(i==1 || i==2) {
            if(buffers[i].pcm.size()!=(i==1?9864u:14304u) || buffers[i].pcm==old.pcm)return 3;
            const auto& pcm=buffers[i].pcm;
            if(std::abs(int(pcm.front())-int(pcm.back()))>220)return 4;
            // Check against the actual PCM seam at the original sample rate.
            for(const auto sample:pcm)if(std::abs(int(sample))>6000)return 5;
        } else if(buffers[i].pcm!=old.pcm)return 6; // unchanged release, strike, pocket
        clips[i]=buffers[i].pcm;
    }
    const auto runWheel=[&](A::Trace& trace,const RouletteWheel::Simulation& sim,std::uint64_t round,
                           A::Stage phase,float z) {
        const auto w=sim.frame();
        return trace.update(true,round,phase,{w.ballLocal.x,w.ballLocal.y,w.ballLocal.z},
            w.rotorYaw,{0,.8f,z},{},0.f,.025f);
    };
    A::Trace t1,t2;
    RouletteWheel::Simulation w1,w2;
    runWheel(t1,w1,10,A::Stage::Idle,-2.f);runWheel(t2,w2,11,A::Stage::Idle,2.f);
    w1.start(.4);w2.start(1.8);
    auto x=runWheel(t1,w1,10,A::Stage::Roll,-2.f);
    auto y=runWheel(t2,w2,11,A::Stage::Roll,2.f);
    if(x.events[0]!=1 || y.events[0]!=1 || x.speed<2.f || y.right<=y.left || x.left<=x.right)return 7;
    A::Mixer left,right,both;
    constexpr unsigned count=480;
    std::array<std::int16_t,count> l{},r{},lr{};
    std::int64_t energy=0;
    for(unsigned i=0;i<130;++i) {
        w1.advance(.01);w2.advance(.01);
        x=runWheel(t1,w1,10,A::Stage::Roll,-2.f);y=runWheel(t2,w2,11,A::Stage::Roll,2.f);
        if(x.events[0]!=1 || y.events[0]!=1)return 8;
        left.write(l,A::Controls{x,A::State{}},clips);
        right.write(r,A::Controls{A::State{},y},clips);
        both.write(lr,A::Controls{x,y},clips);
        for(unsigned j=0;j<count;++j) {
            if(std::abs(int(lr[j])-(int(l[j])+int(r[j])))>1 || std::abs(int(lr[j]))>18000)return 9;
            energy+=std::abs(int(lr[j]));
        }
    }
    if(energy<100000)return 10;
    // Trigger actual side collision and felt landing through the production
    // settlement input that BetChips feeds to playChipContact.
    P::Chip rested{},slider{},drop{};
    rested.pos={0.f,P::floor,0.f};rested.stopped=true;
    slider.pos={-.070f,P::floor,0.f};slider.velocity={1.8f,0.f,0.f};
    drop.pos={.30f,P::floor+.25f,0.f};
    std::array<P::Chip*,2> side{&rested,&slider};
    std::array<P::Chip*,1> ground{&drop};
    P::Contacts tickSide,tickGround;
    for(unsigned step=0;step<350;++step) {
        tickSide.merge(P::advance(side));tickGround.merge(P::advance(ground));
    }
    if(tickSide.chip<=.18f || tickGround.felt<=.34f || tickGround.chip!=0.f)return 11;
    const auto r0=B::chipContactRequest(true,0),r1=B::chipContactRequest(true,1);
    const auto felt=B::chipContactRequest(false,0);
    std::array<B::Clip,B::names.size()> table{};
    for(const auto id:{felt,B::chipCeramicCue,r0,r1}) {
        table[id]=B::readMonoWav(B::names[id]);
        if(table[id].rate!=24000 || table[id].pcm.empty() || B::isItemCue(id))return 12;
    }
    static_assert(B::firstMotionVoice==3 && B::voiceCount==10);
    if(r0==r1 || felt!=B::chipFeltCue || table[r0].pcm.size()!=4056 || table[r1].pcm.size()!=3600)return 13;
    std::vector<std::int16_t> adjusted(B::chipContactCapacity(table));
    for(const auto id:{r0,r1}) {
        const auto gain=std::clamp(.29f+tickSide.chip*.05f,.29f,.52f);
        if(!B::copyAttenuatedMono(table[id],adjusted,gain))return 14;
        for(unsigned i=0;i<table[id].pcm.size();++i)
            if(adjusted[i]!=static_cast<std::int16_t>(table[id].pcm[i]*gain))return 15;
    }
    table[r0]={};
    if(B::resolvedChipContact(r0,table)!=r1 || B::resolvedChipContact(felt,table)!=felt)return 16;
    table[r1].rate=22050;
    if(B::resolvedChipContact(r0,table)!=B::chipCeramicCue)return 17;
    playChipContact(tickSide.chip>.18f,.42f);
    playChipContact(false,.25f); // existing frontend, muted, without warmGameAudio
    std::cout<<"Recorded table Foley PASS (muted): 2 rolling loops, preserved wheel cue IDs, independent real wheels, one release each, actual chip/felt contacts, two single clacks, mono gain and fallback.\n";
}
