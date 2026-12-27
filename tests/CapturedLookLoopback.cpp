#include <Caldera/Core/InputManager.h>
#include "CapturedLook.h"
#include <cmath>
#include <iostream>
#include <limits>
using namespace Caldera::Core;
using namespace Poker3D;
#define REQUIRE(expr) do{if(!(expr)){std::cerr<<"line "<<__LINE__<<": "<<#expr<<'\n';return 1;}}while(false)
int main() {
    REQUIRE(glfwInit());
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_FOCUSED,GLFW_FALSE);
    Window hidden;hidden.init("Captured look callback fixture",320,240);
    REQUIRE(!glfwGetWindowAttrib(hidden.getWindow(),GLFW_VISIBLE));
    InputManager input;input.init(&hidden);
    const auto original=glfwSetCursorPosCallback(hidden.getWindow(),nullptr);
    REQUIRE(original);
    glfwSetCursorPosCallback(hidden.getWindow(),original);
    Camera camera;camera.yaw=0.f;camera.pitch=0.f;camera.mouseSens=.1f;
    const auto direct=[&](double x,double y){
        original(hidden.getWindow(),x,y);input.handleFrame(0,camera);
    };
    direct(100,100);
    direct(102,100);
    REQUIRE(std::abs(camera.yaw-.2f)<.01f);
    direct(7300,100);
    const auto reproduced=camera.yaw-.2f;
    REQUIRE(reproduced>360.f);
    // Prime the filter from the last genuine callback, then mirror the
    // installed SDK callback with captured/uncaptured/focus/warp samples.
    CapturedLookDelta filter;
    const auto guarded=[&](double x,double y,bool captured=true,bool focused=true,bool raw=false) {
        if(const auto next=filter.sample(x,y,captured,focused,raw))direct(next->x,next->y);
    };
    const float start=camera.yaw;
    guarded(7300,100);guarded(7302,100);
    REQUIRE(std::abs(camera.yaw-start-.2f)<.01f);
    guarded(14500,100); // pointer warp: must not produce another 719.8 degree turn
    REQUIRE(std::abs(camera.yaw-start-.2f)<.01f);
    guarded(14502,100);
    REQUIRE(std::abs(camera.yaw-start-.4f)<.01f);
    guarded(16002,100); // ordinary large mouse movement remains unchanged
    REQUIRE(std::abs(camera.yaw-start-150.4f)<.02f);
    guarded(25002,100,true,true,true); // actual raw relative mode is never thresholded
    REQUIRE(std::abs(camera.yaw-start-1050.4f)<.02f);
    const auto beforeMode=camera.yaw;
    guarded(32,60,false);guarded(105,220,false);
    guarded(7000,50); // first captured sample establishes the new baseline
    REQUIRE(camera.yaw==beforeMode);
    filter.rebase(); // focus callback can fire without any cursor event
    guarded(1220,100);
    REQUIRE(camera.yaw==beforeMode);
    guarded(1222,100);
    REQUIRE(std::abs(camera.yaw-beforeMode-.2f)<.01f);
    guarded(std::numeric_limits<double>::infinity(),100);
    guarded(1225,100);
    REQUIRE(std::abs(camera.yaw-beforeMode-.2f)<.01f);

    // Lifetime: our callback wrapper must leave Caldera's installed callback in place.
    {CapturedLook bridge(hidden.getWindow());bridge.detach();}
    const auto restored=glfwSetCursorPosCallback(hidden.getWindow(),original);
    REQUIRE(restored==original);
    input.destroy();hidden.destroy();
    std::cout<<"Captured look PASS: SDK spin reproduced ("<<reproduced
             <<" degrees); guarded warp/focus/menu, continuous and raw motion, restored input callback.\n";
}
