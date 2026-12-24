#pragma once

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

namespace Poker3D {
class HoldZoom {
public:
    static constexpr float normalZoom=.65f;
    static constexpr float minZoom=.35f;
    static constexpr float maxZoom=.85f;

    // Normalize from the FOV actually chosen by update(), not the raw button
    // or wheel. At the lightest active hold the eyes still change a little.
    static float intensity(float renderedFov,float ordinaryFov) noexcept {
        if(!std::isfinite(renderedFov) || !std::isfinite(ordinaryFov) || ordinaryFov<=0.f)
            return 0.f;
        return std::clamp((1.f-renderedFov/ordinaryFov)/(1.f-minZoom),0.f,1.f);
    }

    // A denied frame cancels the gesture. Wait for an eligible release before
    // arming again; reopening gameplay must not reactivate a held button.
    float update(bool allowed,bool rightDown,float ordinaryFov) {
        if(!allowed) {
            armed_=false;
            release();
            return ordinaryFov;
        }
        if(!rightDown) {
            armed_=true;
            release();
            return ordinaryFov;
        }
        if(!armed_) return ordinaryFov;
        factor_=std::clamp(factor_-.05f*wheel_,minZoom,maxZoom);
        wheel_=0.f;
        return ordinaryFov*factor_;
    }

    bool scroll(bool rightDown,double y) {
        if(!rightDown || !armed_) return false;
        if(std::isfinite(y)) wheel_=std::clamp(wheel_+static_cast<float>(y),-64.f,64.f);
        return true;
    }

    void release() { factor_=normalZoom; wheel_=0.f; }
    void cancel() { armed_=false; release(); }
private:
    bool armed_=false;
    float factor_=normalZoom,wheel_=0.f;
};

// Poker3D has one gameplay window. Do not replace its user pointer: Caldera
// owns it. Chain unclaimed events to the installed SDK and restore on detach.
class HoldZoomInput {
public:
    explicit HoldZoomInput(GLFWwindow* window): window_(window) {
        attached_=this;
        previousScroll_=glfwSetScrollCallback(window_,scrollCallback);
        previousFocus_=glfwSetWindowFocusCallback(window_,focusCallback);
        previousMouse_=glfwSetMouseButtonCallback(window_,mouseCallback);
    }
    ~HoldZoomInput() { detach(); }
    HoldZoomInput(const HoldZoomInput&)=delete;
    HoldZoomInput& operator=(const HoldZoomInput&)=delete;

    float update(bool allowed,float ordinaryFov) {
        return zoom_.update(allowed && hasGameCursor(window_),rightDown(window_),ordinaryFov);
    }
    void cancel() { zoom_.cancel(); }

    void detach() {
        if(!window_) return;
        restore(glfwSetScrollCallback,window_,previousScroll_,scrollCallback);
        restore(glfwSetWindowFocusCallback,window_,previousFocus_,focusCallback);
        restore(glfwSetMouseButtonCallback,window_,previousMouse_,mouseCallback);
        attached_=nullptr;
        window_=nullptr;
    }
private:
    template<typename Set,typename Callback>
    static void restore(Set set,GLFWwindow* window,Callback previous,Callback ours) {
        // Preserve a newer callback if an overlay installed one after us.
        if(auto current=set(window,previous); current!=ours) set(window,current);
    }
    static bool hasGameCursor(GLFWwindow* win) {
        return glfwGetWindowAttrib(win,GLFW_FOCUSED)==GLFW_TRUE &&
               glfwGetInputMode(win,GLFW_CURSOR)==GLFW_CURSOR_DISABLED;
    }
    static bool rightDown(GLFWwindow* win) {
        return glfwGetMouseButton(win,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;
    }
    static void scrollCallback(GLFWwindow* win,double x,double y) {
        auto* self=attached_;
        if(!self || self->window_!=win) return;
        if(y!=0.0 && hasGameCursor(win) && self->zoom_.scroll(rightDown(win),y)) {
            if(x!=0.0 && self->previousScroll_) self->previousScroll_(win,x,0.0);
        } else if(self->previousScroll_) self->previousScroll_(win,x,y);
    }
    static void focusCallback(GLFWwindow* win,int focus) {
        auto* self=attached_;
        if(!self || self->window_!=win) return;
        if(focus==GLFW_FALSE) self->cancel();
        if(self->previousFocus_) self->previousFocus_(win,focus);
    }
    static void mouseCallback(GLFWwindow* win,int button,int action,int modifiers) {
        auto* self=attached_;
        if(!self || self->window_!=win) return;
        if(button==GLFW_MOUSE_BUTTON_RIGHT && action==GLFW_RELEASE) self->zoom_.release();
        if(self->previousMouse_) self->previousMouse_(win,button,action,modifiers);
    }

    inline static HoldZoomInput* attached_=nullptr;
    GLFWwindow* window_;
    GLFWscrollfun previousScroll_=nullptr;
    GLFWwindowfocusfun previousFocus_=nullptr;
    GLFWmousebuttonfun previousMouse_=nullptr;
    HoldZoom zoom_;
};
} // namespace Poker3D
