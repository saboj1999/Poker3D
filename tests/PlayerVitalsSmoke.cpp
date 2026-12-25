#include "../src/PlayerVitals.h"
#include <limits>
#include <iostream>

int main() {
    Poker3D::PlayerVitals v;
    if(v.health()!=100.f || v.stamina()!=100.f) return 1;
    v.damage(30.f); v.damage(-4.f); v.damage(std::numeric_limits<float>::quiet_NaN());
    if(v.health()!=70.f) return 2;
    v.damage(100.f); if(v.health()!=0.f) return 3;
    v.heal(10.f); if(v.health()!=10.f) return 4;
    v.heal(1000.f); if(v.health()!=100.f) return 5;
    if(v.step(.1f,true,false,true,true) || v.step(.1f,true,true,false,true)) return 6;
    if(!v.step(.1f,true,true,true,false) || v.stamina()!=100.f) return 7;
    for(int i=0;i<40;++i) if(!v.step(.1f,false,true,true,true)) {
        if(v.stamina()!=100.f) return 14;
    } else return 15;
    for(int i=0;i<40;++i) if(!v.step(.1f,true,true,true,true)) return 8;
    const float sprintLoss=100.f-v.stamina();
    if(std::abs(sprintLoss-4.f)>.01f) return 16;
    for(int i=0;i<980 && !v.exhausted();++i)
        if(!v.step(.1f,true,true,true,true)) return 17;
    std::cout << "Four-second grounded sprint cost " << sprintLoss << "%; normal walking cost 0%.\n";
    if(v.stamina()!=0.f || !v.exhausted() || v.step(.1f,true,true,true,true)) return 9;
    for(int i=0;i<35;++i) if(v.step(.1f,true,true,true,true)) return 10;
    if(v.stamina()<25.f || !v.exhausted()) return 11;
    if(v.step(.1f,false,false,false,true) || v.exhausted()) return 12;
    if(!v.step(.1f,true,true,true,true)) return 13;
    std::cout << "Player vitals: clamp, invalid inputs, exhaustion, recovery and gating passed.\n";
}
