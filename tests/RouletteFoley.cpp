#include "RouletteFoleyPlayer.h"
#include "RouletteWheel.h"
#include <cassert>
#include <iostream>
#include <numeric>
int main(){
    using namespace Poker3D;
    namespace A=RouletteAudio;
    namespace W=RouletteWheel;
    A::Clips clips{};
#ifdef _WIN32
    std::array<AudioDetail::Clip,A::clipCount> storage{};
    for(unsigned i=0;i<storage.size();++i){
        storage[i]=AudioDetail::readMonoWav(A::clipNames[i]);
        assert(storage[i].rate==A::sampleRate && storage[i].pcm.size()<=A::sampleRate);
        assert(!storage[i].pcm.empty());
        const auto [lo,hi]=std::minmax_element(storage[i].pcm.begin(),storage[i].pcm.end());
        assert(*hi>750 && *lo<-750 && *hi<22000 && *lo>-22000);
        clips[i]=storage[i].pcm;
    }
#endif
    constexpr auto E=[](A::Cue c){return static_cast<unsigned>(c);};
    A::Trace a,b;
    W::Simulation first,second;
    const ItemAudio::Point listener{};
    const ItemAudio::Point left{0,.8f,-2},right{0,.8f,2};
    const auto send=[&](A::Trace& f,const W::Simulation& sim,std::uint64_t round,A::Stage stage,
                        bool inside,ItemAudio::Point where,float dt=.025f){
        const auto w=sim.frame();
        return f.update(inside,round,stage,{w.ballLocal.x,w.ballLocal.y,w.ballLocal.z},w.rotorYaw,
            where,listener,0.f,dt);
    };
    send(a,first,7,A::Stage::Idle,true,left);send(b,second,19,A::Stage::Idle,true,right);
    first.start(.4);second.start(1.8);
    auto x=send(a,first,7,A::Stage::Roll,true,left),y=send(b,second,19,A::Stage::Roll,true,right);
    assert(x.speed>2 && y.speed>2 && x.left>x.right && y.right>y.left);
    assert(x.events[E(A::Cue::Release)]==1 && y.events[E(A::Cue::Release)]==1);
#ifdef _WIN32
    A::Mixer m;
    std::array<std::int16_t,480> both{},one{},other{},silent{};
    A::Mixer onlyA,onlyB;
    onlyA.write(one,A::Controls{x,A::State{}},clips);onlyB.write(other,A::Controls{A::State{},y},clips);m.write(both,A::Controls{x,y},clips);
    long long eL=0,eR=0,oneL=0,oneR=0,otherL=0,otherR=0;
    for(unsigned i=0;i<both.size();i+=2){
        eL+=std::abs(both[i]);eR+=std::abs(both[i+1]);oneL+=std::abs(one[i]);oneR+=std::abs(one[i+1]);
        otherL+=std::abs(other[i]);otherR+=std::abs(other[i+1]);
    }
    assert(eL>oneL && eR>otherR && oneL>3*oneR && otherR>3*otherL);
    m.write(silent,{A::State{}, A::State{}},clips);
    assert(std::all_of(silent.begin(),silent.end(),[](auto sample){return sample==0;}));
#endif
    bool firstSlow=false,secondSlow=false;
    for(unsigned i=0;i<1500;++i){
        first.advance(.025);second.advance(.025);
        const auto f=first.frame(),g=second.frame();
        x=send(a,first,7,f.pocket?A::Stage::Result:A::Stage::Roll,true,left);
        y=send(b,second,19,g.pocket?A::Stage::Result:A::Stage::Roll,true,right);
        firstSlow|=x.speed>.04f && x.speed<.70f;secondSlow|=y.speed>.04f && y.speed<.70f;
        if(f.pocket && g.pocket)break;
    }
    assert(first.frame().pocket && second.frame().pocket && firstSlow && secondSlow);
    assert(x.events[E(A::Cue::Pocket)]==1 && y.events[E(A::Cue::Pocket)]==1);
    assert(x.events[E(A::Cue::Contact)]>=1 && y.events[E(A::Cue::Contact)]>=1);
    assert(x.events[E(A::Cue::Contact)]<=7 && y.events[E(A::Cue::Contact)]<=7);
    assert(x.events[E(A::Cue::Release)]==1 && y.events[E(A::Cue::Release)]==1 && x.speed==0 && y.speed==0);
    x=send(a,first,7,A::Stage::Result,false,left);
    assert(!x.audible && !x.speed);
    x=send(a,first,7,A::Stage::Result,true,left);
    assert(x.events[E(A::Cue::Pocket)]==1);
    A::Trace late;
    x=send(late,first,7,A::Stage::Roll,true,left);
    assert(x.events[E(A::Cue::Release)]==0); // Mid-spin attach: no repeat release.
    std::cout<<"Roulette Foley PASS: 5 compatible original clips, 2 physical wheels, speed, contact budget, stereo mix, late-attach, and settle/scene silence.\n";
}
