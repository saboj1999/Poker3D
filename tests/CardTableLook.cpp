#include "../src/CardTableLook.h"
#include <cassert>

int main() {
    using Poker3D::CardTableLook;
    struct Camera { float yaw=17.f,pitch=-8.f,fov=55.f,x=2.f; unsigned updates{};
        void updateVectors() {++updates;}
    } camera;
    CardTableLook look;
    look.capture(camera);
    camera.yaw=92.f; camera.pitch=-32.f; camera.x=11.f;
    look.restore(camera);
    assert(camera.yaw==17.f && camera.pitch==-8.f && camera.x==11.f && camera.fov==55.f && camera.updates==1);
    static_assert(CardTableLook::lens(false,90.f,55.f)==90.f);
    static_assert(CardTableLook::lens(false,58.5f,55.f)==58.5f);
    static_assert(CardTableLook::lens(true,90.f,55.f)==55.f);
    static_assert(CardTableLook::lens(true,90.f,51.f)==51.f);
}
