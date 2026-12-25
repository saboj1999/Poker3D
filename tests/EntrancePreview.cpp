#include "../src/EntrancePreviewState.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::EntrancePreview;
int main() {
    Transition gate;
    assert(gate.scene()==Scene::Exterior);
    const auto facing=glm::vec3(0,0,-1);
    assert(!canEnter(Scene::Exterior,exterior.spawn,exterior.spawn+glm::vec3(0,1.52f,0),facing));
    const auto near=glm::vec3(0,0,.75f);
    const auto eye=near+glm::vec3(0,1.52f,0);
    assert(canEnter(Scene::Exterior,near,eye,facing));
    assert(!canEnter(Scene::Exterior,near,eye,-facing));
    assert(walkable(Scene::Interior,interior.spawn) && !walkable(Scene::Interior,{0,0,17.4f}));
    for(int z=-84;z<=153;++z) assert(walkable(Scene::Interior,{0,0,float(z)/10.f}));
    assert(!walkable(Scene::Interior,{8,0,9.6f})); // Wall just east of the lobby-to-hall portal.
    const auto lobbyEye=interior.spawn+glm::vec3(0,1.52f,0);
    assert(canEnter(Scene::Interior,interior.spawn,lobbyEye,-facing));
    assert(!canEnter(Scene::Interior,interior.spawn,lobbyEye,facing));
    assert(!gate.update(.01f,true,true,true) && !gate.busy()); // Already-held at startup.
    assert(!gate.update(.01f,true,false,true));
    assert(!gate.update(.01f,true,true,true) && gate.busy());
    assert(!gate.update(.10f,true,true,true) && gate.shade()>0.f);
    assert(gate.update(.03f,true,true,true)==Scene::Interior);
    assert(!gate.update(.20f,true,true,true) && !gate.busy());
    assert(!gate.update(.20f,true,true,true) && !gate.busy()); // Held E can't re-enter.
    assert(!gate.update(.01f,true,false,true));
    assert(!gate.update(.01f,false,true,true));
    assert(!gate.update(.01f,true,true,true) && !gate.busy()); // Focus fences stale presses.
    assert(!gate.update(.01f,true,false,true));
    assert(!gate.update(.01f,true,true,true) && gate.busy());
    assert(gate.update(.24f,true,false,true)==Scene::Exterior && !gate.busy());
    assert(!gate.update(.10f,true,true,true) && !gate.busy()); // Release during fade isn't a new edge.
    std::cout << "Entrance preview PASS: aim/range, distinct scenes, outward/inward swap, repeated E, focus and release fence." << std::endl;
}
