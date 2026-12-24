#pragma once
#include <algorithm>
#include <cmath>
namespace Poker3D {
struct Crouch {
    float linear=0.f;
    float step(float dt,bool held,bool grounded,bool seated) {
        if(seated || !grounded) {linear=0.f;return 0.f;}
        dt=std::isfinite(dt)?std::clamp(dt,0.f,.05f):0.f;
        linear=std::clamp(linear+dt*(held?1.f/.18f:-1.f/.22f),0.f,1.f);
        return weight();
    }
    float weight() const {return linear*linear*(3.f-2.f*linear);}
    static constexpr float drop=.37f;
    static constexpr float speed=1.12f;
};
}
