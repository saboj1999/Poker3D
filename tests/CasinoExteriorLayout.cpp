#include "../src/CasinoExteriorLayout.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::EntrancePreview;
int main() {
    const auto& plaza=authoredExterior;
    assert(walkable(Scene::Exterior,plaza.spawn,plaza));
    assert(std::abs(exteriorGround(plaza.spawn)-.955f)<.001f);
    float last=exteriorGround(plaza.spawn);
    for(int i=2200;i>=720;--i) {
        glm::vec3 actor{0,0,float(i)/100.f};
        assert(walkable(Scene::Exterior,actor,plaza));
        const auto at=exteriorGround(actor);
        assert(std::abs(at-last)<.30f); last=at;
    }
    assert(last>1.75f && last<2.f);
    glm::vec3 feet{0,last,7.2f}, eye=feet+glm::vec3(0,1.52f,0);
    assert(canEnter(Scene::Exterior,feet,eye,{0,0,-1},plaza));
    assert(!canEnter(Scene::Exterior,feet,eye,{0,0,1},plaza));
    assert(!canEnter(Scene::Exterior,{0,last,6},eye-glm::vec3(0,0,1.3f),{0,0,1},plaza));
    assert(!canEnter(Scene::Exterior,plaza.spawn,plaza.spawn+glm::vec3(0,1.52f,0),{0,0,-1},plaza));
    assert(!walkable(Scene::Exterior,{0,0,6.9f},plaza));
    assert(!walkable(Scene::Exterior,{0,0,25.5f},plaza));
    assert(!walkable(Scene::Exterior,{1.05f,0,14.f},plaza));
    Transition gate;
    gate.update(.01f,true,false,true);
    gate.update(.01f,true,true,true);
    assert(gate.update(.12f,true,true,true)==Scene::Interior);
    std::cout<<"Exterior route PASS: asset spawn, measured stair profile, authored front-only door, bounds, transition."<<std::endl;
}
