#pragma once
#include <GLFW/glfw3.h>
#include <algorithm>

namespace Poker3D {
struct HudViewport {
    struct Point {float x{},y{};};
    int width{},height{},logicalWidth{},logicalHeight{};
    explicit HudViewport(GLFWwindow* window) {
        glfwGetFramebufferSize(window,&width,&height);
        glfwGetWindowSize(window,&logicalWidth,&logicalHeight);
    }
    bool valid() const { return width>0 && height>0; }
    bool hasPointer() const {return valid() && logicalWidth>0 && logicalHeight>0;}
    Point toFramebuffer(double x,double y) const {
        if(!hasPointer()) return {};
        return {static_cast<float>(x*width/logicalWidth),static_cast<float>(y*height/logicalHeight)};
    }
    static float scale(int w,int h) { return std::max(0.f,std::min(w/1920.f,h/1080.f)); }
};
}
