#include "../src/PaintingEasterEgg.h"
#include <cassert>
#include <iostream>

int main() {
    const Poker3D::PaintingSurface painting;
    Poker3D::PaintingEasterEgg trigger(painting);
    const auto center=painting.center;
    assert(Poker3D::paintingU(.0014648f,false)<.5f);
    assert(Poker3D::paintingU(.0014648f,true)>.5f);
    assert(Poker3D::paintingU(.4985352f,true)<1.f);
    assert(Poker3D::paintingOccluder({2.94f,.7325f,-2.f},{0,0,-1},2.f));
    assert(!Poker3D::paintingOccluder(center+glm::vec3(0,0,1.7f),{0,0,-1},1.7f));
    auto eye=center+glm::vec3(0,0,1.7f);
    glm::vec3 look(0,0,-1);
    std::optional<float> obstruction;
    int played=0;
    const auto frame=[&](bool solo=true,bool clip=true,double dt=.125) {
        return trigger.update(solo,clip,dt,eye,look,
           [&](glm::vec3,glm::vec3 ray,float metres) {
              assert(std::abs(glm::length(ray)-1.f)<.001f && metres>0.f);
              return obstruction;
           },[&]{++played;});
    };
    const auto frames=[&](int n) { for(int i=0;i<n;++i) assert(!frame()); };
    for(int i=0;i<48;++i) { assert(!frame(true,false)); assert(!frame(false,true)); }
    frames(23);
    look={.3f,0,-1.f}; frames(1); // looking just beside rather than at the painting
    look={0,0,-1}; frames(23);
    obstruction=.4f; frames(1);
    obstruction.reset(); frames(23); assert(frame() && played==1 && trigger.revealed());
    look={1,0,0}; frames(30);
    look={0,0,-1}; frames(30); assert(played==1 && trigger.revealed());
    eye=center+glm::vec3(0,0,2.01f); frames(1); assert(!trigger.revealed()); // rearm
    eye=center+glm::vec3(0,0,-1.f); look={0,0,1}; frames(30); // back of frame
    eye=center+glm::vec3(0,0,1.7f); look={0,0,-2}; frames(23);
    assert(!frame(true,true,.5)); // no dwell credit across a stalled camera update
    frames(23); assert(frame() && played==2);
    std::cout<<"PASS: direct front-canvas gaze, occlusion and miss reset, solo/artwork gate and left/right atlas UVs, 3-second continuous dwell, once per 2m visit.\n";
}
