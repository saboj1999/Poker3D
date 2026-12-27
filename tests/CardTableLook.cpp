#include "../src/CardTableLook.h"
#include <cassert>

int main() {
    using Poker3D::CardTableLook;
    struct Camera { glm::vec3 position{},forward{},up{},right{}; float yaw=17.f,pitch=-8.f,fov=55.f,x=2.f; unsigned updates{};
        void updateVectors() {++updates;}
    } camera;
    CardTableLook look;
    look.capture(camera);
    camera.yaw=92.f; camera.pitch=-32.f; camera.x=11.f;
    look.restore(camera);
    assert(camera.yaw==17.f && camera.pitch==-8.f && camera.x==11.f && camera.fov==55.f && camera.updates==1);
    CardTableLook::overhead(camera,{1.f,.8f,2.f},{1.f,0.f,3.f},2.36f);
    assert(camera.fov==55.f && camera.pitch==-90.f && camera.up==glm::vec3(0,0,-1) &&
           camera.forward==glm::vec3(0,-1,0) && camera.right==glm::vec3(1,0,0));
    CardTableLook::PeekGate peeks;
    using Peek=CardTableLook::Peek;
    assert(peeks.sample(false,true,false)==Peek::None);
    assert(peeks.sample(true,true,false)==Peek::None);
    assert(peeks.sample(true,false,true)==Peek::Dealer);
    assert(peeks.sample(true,true,true)==Peek::Player);
    assert(peeks.sample(true,false,false)==Peek::None);
    static_assert(CardTableLook::lens(false,90.f,55.f)==90.f);
    static_assert(CardTableLook::lens(false,58.5f,55.f)==58.5f);
    static_assert(CardTableLook::lens(true,90.f,55.f)==55.f);
    static_assert(CardTableLook::lens(true,90.f,51.f)==51.f);
}
