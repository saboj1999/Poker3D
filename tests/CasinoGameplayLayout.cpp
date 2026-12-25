#include "../src/CasinoGameplayLayout.h"
#include "../src/WalkController.h"
#include "../src/AvatarPreview.h"
#include <cassert>
#include <iostream>
int main() {
    using namespace Poker3D;
    using Layout=CasinoGameplayLayout;
    static_assert(Layout::movementSpeed(true,true)==4.2f);
    static_assert(Layout::movementSpeed(false,true)==3.8f);
    static_assert(Layout::movementSpeed(true,false)==2.1f);
    assert(Layout::permitsFeet(Layout::lobbySpawn));
    assert(!Layout::permitsFeet(glm::vec3(8.f,0,9.60f)+Layout::shellOrigin));
    WalkController walk{Layout::lobbySpawn+glm::vec3(0,1.464f,0),49.f,45.f,{},{},Layout::permitsFeet};
    Caldera::Engine::Engine e;
    AvatarPreview avatar(e,1,2,true);
    avatar.advance(1.f/60,false,Layout::lobbySpawn,3.14159265f,Motion::Idle,0,0);
    const auto firstEye=avatar.hostEyePivot();
    for(int frame=0;frame<600;++frame) {
        walk.step(1.f/60.f,-90.f,1.f,0.f,Layout::movementSpeed(true,false));
        avatar.advance(1.f/60,false,{walk.eye.x,0,walk.eye.z},3.14159265f,
            Motion::Walk,0,glm::length(walk.velocity));
    }
    assert(walk.eye.z-Layout::shellOrigin.z<0.f); // crossed the real lobby opening.
    assert(firstEye.z-avatar.hostEyePivot().z>15.f);
    assert(walk.usable(glm::vec3(0,0,9.6f)+Layout::shellOrigin) && !walk.usable(glm::vec3(8.f,0,9.6f)+Layout::shellOrigin));
    assert(Layout::permitsFeet({0,0,0}) && !walk.usable({0,0,0})); // legacy table remains a collider
    WalkController original{{0,1.464f,2.12f},4.5f,4.f};
    assert(!original.usable(Layout::lobbySpawn) && !original.usable({0,0,0}));
    std::cout << "Playable v017: legacy WalkController/AvatarPreview traveled " << firstEye.z-avatar.hostEyePivot().z
              << "m through the lobby opening; wall, default footprint and sprint variants PASS." << std::endl;
}
