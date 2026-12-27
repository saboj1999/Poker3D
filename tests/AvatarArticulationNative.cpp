#include "../src/AvatarArticulation.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Poker3D::AvatarArticulation;

int main() {
    Pose upright,output;
    for(auto& m:upright) m=glm::mat4(1.f);
    Solver a,b;
    assert(a.start(upright,0,{0,0,-1}) && b.start(upright,0,{0,0,-1}));
    assert(!a.start(upright,0,{1,0,0}));
    a.render(output);
    assert(output==upright);
    const auto head=a.points()[Head];
    float worst{};
    for(unsigned frame=0;frame<240;++frame) {
        a.advance(1.f/60.f);
        if(frame%2==0) b.advance(1.f/30.f);
        worst=std::max(worst,a.lengthError());
        for(unsigned i=0;i<pointCount;++i) {
            const auto& p=a.points()[i];
            assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
            assert(p.y+.0001f>=rest[i].radius);
        }
    }
    a.render(output);
    assert(a.resting()&&b.resting());
    assert(a.points()[Head].y<head.y-.75f);
    assert(worst<.038f);
    for(unsigned bone=1;bone<=16;++bone) {
        const auto vec=glm::vec3(output[bone][0]);
        assert(std::abs(glm::length(vec)-1.f)<.003f);
        assert(std::isfinite(output[bone][3].x));
    }
    assert(glm::distance(glm::vec3(output[2][1]),glm::vec3(output[5][1]))>.1f);
    for(unsigned i=0;i<pointCount;++i) assert(glm::distance(a.points()[i],b.points()[i])<.0008f);
    const auto saved=a.points();a.advance(std::numeric_limits<float>::infinity());a.advance(100.f);
    assert(saved==a.points());
    a.clear();assert(!a.active() && !a.resting());
    a.render(upright);
    assert(!a.start(upright,0,{std::numeric_limits<float>::quiet_NaN(),0,0}));
    assert(a.start(upright,0,{1,0,0}));
    for(unsigned frame=0;frame<240;++frame) a.advance(1.f/60.f);
    assert(glm::distance(a.points()[Chest],saved[Chest])>.25f);
    std::cout<<"Neutral avatar articulation PASS: fixed-step cross-rate agreement, independent limb rotations, floor contacts, bounded length error "
        <<worst<<" m, settled and reset.\n";
}
