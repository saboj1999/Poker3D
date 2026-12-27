#pragma once
#include "TableProps.h"
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <span>

namespace Poker3D::chipPhysics {
inline constexpr unsigned capacity=64;
inline constexpr float r=tableProps::chipR,t=tableProps::chipT;
inline constexpr float floor=tableProps::feltY+t*.5f+.001f;
inline constexpr float gravity=9.81f,tick=1.f/240.f;
inline constexpr float diameter=2.f*r;
struct Chip {
    glm::vec3 pos{}, velocity{}, spinAxis{1,0,0};
    glm::quat rotation{1,0,0,0};
    float spin{},age{},delay{};
    int impacts{};
    bool stopped{};
    float quiet{};
    bool grounded{};
};

struct Contacts {
    float felt{},chip{};
    void merge(Contacts v) {felt=std::max(felt,v.felt);chip=std::max(chip,v.chip);}
};
inline glm::vec3 insideFelt(glm::vec3 p) {
    // Keep the outer rim of a chip inside the raised leather cushion.
    constexpr float maxDistance=.49f,capsuleHalfSection=.64f;
    const glm::vec3 center(std::clamp(p.x,-capsuleHalfSection,capsuleHalfSection),p.y,0);
    const auto d=p-center;
    const auto dist=glm::length(d);
    return dist>maxDistance?center+d*(maxDistance/dist):p;
}
inline float thickness(const Chip& c) {
    const float n=std::clamp(std::abs((c.rotation*glm::vec3(0,1,0)).y),0.f,1.f);
    return r*std::sqrt(std::max(0.f,1.f-n*n))+.5f*t*n;
}
inline glm::quat horizontal(const Chip& c) {
    const auto right=c.rotation*glm::vec3(1,0,0);
    return glm::angleAxis(std::atan2(-right.z,right.x),glm::vec3(0,1,0));
}
inline float planarOverlap(glm::vec3 a,glm::vec3 b) {
    const float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}

// Table-local disc solver, one fixed tick per call. Stable cylinders persist
// and support other discs, not a prefilled height-map or a decorative pile.
inline Contacts advance(std::span<Chip*> chips,float dt=tick) {
    Contacts contacts;
    if(chips.size()>capacity || !std::isfinite(dt) || dt<=0.f || dt>tick*1.001f) return contacts;
    std::array<float,capacity> oldY{};
    std::array<unsigned,capacity> order{};
    for(unsigned i=0;i<chips.size();++i) {
        auto& c=*chips[i];oldY[i]=c.pos.y;order[i]=i;
        if(c.stopped) continue;
        float movement=dt;
        if(c.delay>0.f) {
            c.delay-=dt;
            if(c.delay>0.f) continue;
            movement=-c.delay;
            c.delay=0.f;
        }
        c.age+=movement;
        c.velocity.y-=gravity*movement;
        c.pos+=c.velocity*movement;
        const auto bounded=insideFelt(c.pos);
        if(planarOverlap(c.pos,bounded)>1.e-10f && c.pos.y>floor) {
            c.velocity.x*=.55f;c.velocity.z*=.55f;
        }
        c.pos=bounded;
        c.rotation=glm::normalize(glm::angleAxis(c.spin*movement,c.spinAxis)*c.rotation);
    }
    std::sort(order.begin(),order.begin()+chips.size(),[&](unsigned a,unsigned b){
        return oldY[a]<oldY[b] || (oldY[a]==oldY[b] && a<b);
    });
    // Process bottom-to-top so each accepted surface is available to the next
    // chip. Upper support tolerance is only the height swept this fixed tick.
    for(unsigned j=0;j<chips.size();++j) {
        const unsigned i=order[j];auto& c=*chips[i];
        if(c.delay>0.f || c.stopped) continue;
        const float half=thickness(c),base=floor-t*.5f;
        float surface=base;
        bool onChip=false,supportStill=true;
        if(c.velocity.y<=0.f) {
            for(unsigned k=0;k<j;++k) {
                const auto& lower=*chips[order[k]];
                if(lower.delay>0.f || (!lower.grounded && !lower.stopped) ||
                    planarOverlap(c.pos,lower.pos)>=diameter*diameter) continue;
                const float top=lower.pos.y+thickness(lower);
                if(top>surface && oldY[i]>=lower.pos.y+t*.35f && c.pos.y-half<=top) {
                    surface=top;onChip=true;supportStill=lower.stopped;
                }
            }
        }
        if(c.pos.y-half>surface) {c.grounded=false;c.quiet=0;continue;}
        c.pos.y=surface+half;
        const float speed=std::max(0.f,-c.velocity.y);
        if(!c.grounded||speed>.24f) {
            if(speed>.22f) {
                ++c.impacts;
                auto& pulse=onChip?contacts.chip:contacts.felt;
                pulse=std::max(pulse,speed);
            }
            if(c.impacts<4 && speed>.36f) {
                c.velocity.y=speed*(onChip?.34f:.24f);
                c.velocity.x*=.48f;c.velocity.z*=.48f;c.spin*=.52f;
                c.grounded=false;continue;
            }
        }
        c.velocity.y=0.f;c.grounded=true;
        const float damp=std::max(0.f,1.f-23.f*dt);
        c.velocity.x*=damp;c.velocity.z*=damp;c.spin*=damp;
        const auto flat=horizontal(c);
        c.rotation=glm::normalize(glm::slerp(c.rotation,flat,std::min(1.f,28.f*dt)));
        if(std::abs(c.velocity.x)+std::abs(c.velocity.z)<.025f && std::abs(c.spin)<.17f)
            c.quiet+=dt;
        else c.quiet=0.f;
        if(supportStill && (c.quiet>=.11f || c.age>2.65f)) {
            c.pos.y=surface+t*.5f;c.rotation=flat;c.velocity={};c.spin=0.f;c.stopped=true;
        }
    }
    // Resolve cylinder side contacts. Imperceptible resting velocities do
    // not wake both sides and make a pile creep. Fresh, visible impacts nudge
    // the moving disc; a hit can propagate to one loose non-resting neighbor.
    for(unsigned a=0;a<chips.size();++a) {
        auto& x=*chips[a];if(x.delay>0.f) continue;
        for(unsigned b=a+1;b<chips.size();++b) {
            auto& y=*chips[b];
            if(y.delay>0.f || (x.stopped&&y.stopped) ||
               std::abs(x.pos.y-y.pos.y)>=std::min(t*.83f,.5f*(thickness(x)+thickness(y)))) continue;
            glm::vec2 d{x.pos.x-y.pos.x,x.pos.z-y.pos.z};
            const float len=glm::length(d);
            if(len>=diameter) continue;
            d=len>.00001f?d/len:glm::vec2{1.f,0.f};
            const glm::vec3 n{d.x,0.f,d.y};
            const float into=glm::dot(x.velocity-y.velocity,n);
            const float share=x.stopped?0.f:y.stopped?1.f:.5f;
            const auto correction=n*(diameter-len+.0001f);
            if(!x.stopped) x.pos=insideFelt(x.pos+correction*share);
            if(!y.stopped) y.pos=insideFelt(y.pos-correction*(1.f-share));
            if(into<-.08f) {
                contacts.chip=std::max(contacts.chip,-into);
                if(!x.stopped) x.velocity-=n*(1.22f*into*share);
                if(!y.stopped) y.velocity+=n*(1.22f*into*(1.f-share));
            }
        }
    }
    return contacts;
}
}
