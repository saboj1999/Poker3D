#include "../src/HoldZoom.h"
#include <cassert>
#include <cmath>
#include <iostream>

namespace {
GLFWscrollfun scroll;
GLFWmousebuttonfun mouse;
GLFWwindowfocusfun focus;
int button=GLFW_RELEASE, focused=GLFW_TRUE, cursor=GLFW_CURSOR_DISABLED;
unsigned stockScroll=0,stockMouse=0,stockFocus=0;
double stockY=0;
void onStockScroll(GLFWwindow*,double,double y) { ++stockScroll; stockY+=y; }
void onStockMouse(GLFWwindow*,int,int,int) { ++stockMouse; }
void onStockFocus(GLFWwindow*,int) { ++stockFocus; }
bool near(float a,float b) { return std::abs(a-b)<.001f; }
}
extern "C" {
GLFWscrollfun glfwSetScrollCallback(GLFWwindow*,GLFWscrollfun next) {
    auto previous=scroll; scroll=next; return previous;
}
GLFWmousebuttonfun glfwSetMouseButtonCallback(GLFWwindow*,GLFWmousebuttonfun next) {
    auto previous=mouse; mouse=next; return previous;
}
GLFWwindowfocusfun glfwSetWindowFocusCallback(GLFWwindow*,GLFWwindowfocusfun next) {
    auto previous=focus; focus=next; return previous;
}
int glfwGetWindowAttrib(GLFWwindow*,int value) { assert(value==GLFW_FOCUSED); return focused; }
int glfwGetInputMode(GLFWwindow*,int mode) { assert(mode==GLFW_CURSOR); return cursor; }
int glfwGetMouseButton(GLFWwindow*,int which) { assert(which==GLFW_MOUSE_BUTTON_RIGHT); return button; }
}
int main() {
    auto* window=reinterpret_cast<GLFWwindow*>(1);
    scroll=onStockScroll; mouse=onStockMouse; focus=onStockFocus;
    {
        Poker3D::HoldZoomInput input(window);
        const auto press=[&](int action){ button=action; mouse(window,GLFW_MOUSE_BUTTON_RIGHT,action,0); };
        assert(input.update(true,55.f)==55.f);
        scroll(window,0,2);
        assert(stockScroll==1 && stockY==2);
        press(GLFW_PRESS);
        assert(near(input.update(true,55.f),55.f*.65f));
        scroll(window,0,2);
        assert(stockScroll==1 && near(input.update(true,55.f),55.f*.55f));
        scroll(window,0,10000);
        assert(near(input.update(true,55.f),55.f*.35f));
        scroll(window,0,-10000);
        assert(near(input.update(true,64.f),64.f*.85f)); // switching camera base mid-hold
        scroll(window,0,1); // event arrives in the same poll as peeking/opening a modal
        assert(input.update(false,46.f)==46.f); // H/K framing is untouched and drains the delta
        assert(input.update(true,64.f)==64.f); // hold through return does not reactivate
        press(GLFW_RELEASE);
        assert(input.update(true,64.f)==64.f);
        press(GLFW_PRESS);
        assert(near(input.update(true,64.f),64.f*.65f)); // new hold uses default zoom
        focused=GLFW_FALSE; focus(window,focused);
        focused=GLFW_TRUE; focus(window,focused); // even if both happened within one poll
        assert(input.update(true,55.f)==55.f);
        press(GLFW_RELEASE);
        assert(input.update(true,55.f)==55.f);
        press(GLFW_PRESS);
        cursor=GLFW_CURSOR_NORMAL;
        scroll(window,0,1);
        assert(stockScroll==2 && stockY==3 && input.update(true,55.f)==55.f);
        press(GLFW_RELEASE);
        assert(input.update(true,55.f)==55.f); // uncaptured cursor never arms
        assert(stockMouse==6 && stockFocus==2);
    }
    assert(scroll==onStockScroll && mouse==onStockMouse && focus==onStockFocus);
    std::cout<<"PASS: zoom bounds, stock wheel delegation, exact FOV restoration, view switching, modal/peek/focus cancellation, callback restoration\n";
}
