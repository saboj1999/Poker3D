#include "../src/BetChipPhysics.h"
#include "../src/ChipContactGate.h"
#include <iostream>
#include <tuple>
int main(){
    using namespace Poker3D;
    namespace P=chipPhysics;
    auto run=[](bool travel) {
        P::Chip rested{},slider{},drop{};
        rested.pos={0.f,P::floor,0.f};rested.stopped=true;
        slider.pos={-.070f,P::floor,0.f};slider.velocity={1.8f,0.f,0.f};
        drop.pos={.30f,P::floor+.25f,0.f};
        std::array<P::Chip*,3> all{&rested,&slider,&drop};
        ChipContactGate gate;
        unsigned felt=0,chip=0;
        for(unsigned step=0;step<350;++step) {
            gate.advance(P::tick);
            const auto pulse=P::advance(all);
            const auto cues=gate.consume(pulse.felt,pulse.chip,!travel || step>=100);
            felt+=cues.felt;chip+=cues.chip;
        }
        return std::tuple{rested.pos,slider.pos,drop.pos,felt,chip};
    };
    const auto [a,b,c,f,k]=run(false);
    const auto [d,e,g,ff,kk]=run(true);
    if(a!=d || b!=e || c!=g || !f || !k || ff>=f || kk>=k) return 1;
    ChipContactGate gate;
    auto hit=gate.consume(1.f,1.f,false);
    if(hit.felt || hit.chip) return 2;
    gate.advance(.11f);
    hit=gate.consume(1.f,1.f,true);
    if(hit.felt || !hit.chip) return 3;
    gate.advance(.04f);
    hit=gate.consume(0.f,0.f,true);
    if(hit.felt || hit.chip) return 4;
    hit=gate.consume(1.f,1.f,true);
    if(!hit.felt || hit.chip) return 5;
    std::cout<<"PASS: outdoors contact muted, exact same physics positions, independent cooldown progression and no replay on reentry.\n";
}
