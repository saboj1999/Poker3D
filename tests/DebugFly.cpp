#include "DebugFly.h"
#include "WalkController.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::DebugFly;
struct Camera {glm::vec3 position;float yaw;};
int main(){
    Camera c{{2,3,4},47};Session<Camera> s;Access good{true,true,true,true,true};
    for(auto a: {Access{false,true,true,true,true},Access{true,false,true,true,true},Access{true,true,false,true,true},Access{true,true,true,false,true},Access{true,true,true,true,false}})assert(!s.begin(c,{1,2,3},a));
    assert(s.edge(true)&&!s.edge(true)&&!s.edge(false)&&s.edge(true));
    assert(s.begin(c,{1,2,3},good)&&s.active()&&c.position==glm::vec3(1,2,3));
    const auto a=advance(c.position,s.anchor,{0,1,0},{1,0,0},1,0,0,false,.05f);assert(a.y>c.position.y);
    const auto b=advance(c.position,s.anchor,{0,0,1},{1,0,0},0,0,-1,true,.05f);assert(b.y<c.position.y);
    const auto d=advance(c.position,s.anchor,{0,0,1},{1,0,0},1,1,1,true,9.f);
    assert(glm::length(d-c.position)<=.60001f);
    // A real controller wall rejects the same destination the debug camera accepts.
    Poker3D::WalkController walk{{1.70f,1.464f,0.f},2.f,2.f};walk.serviceFixtures=false;
    const auto walked=walk.eye;assert(walk.usable(walked));
    const auto through=advance(walked,walked,{1,0,0},{0,0,1},1,0,0,true,.05f);
    assert(through.x>2.f&&!walk.supportedStep(through)&&walk.eye==walked);
    c.position={100.f,30.f,-20.f};c.yaw=9;s.end(c);
    assert(!s.active()&&c.position==glm::vec3(2,3,4)&&c.yaw==47);
    assert(s.consumeFence(false)&&s.fence);assert(s.consumeFence(true)&&!s.fence);assert(!s.consumeFence(true));
    std::cout<<"Debug Fly CPU PASS: offline admission, edge, pitch, vertical, bounded diagonal speed, exact safe return, neutral input fence\n";
}
