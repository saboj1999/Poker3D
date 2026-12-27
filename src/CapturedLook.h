#pragma once
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <optional>

namespace Poker3D {
// Convert captured GLFW samples into one continuous, finite coordinate stream
// for Caldera's absolute-position callback. Menus and the OS cursor keep their
// original GLFW coordinates; only the gameplay camera receives this stream.
class CapturedLookDelta {
public:
    struct Point {double x{},y{};};
    static constexpr double maxEventPixels=4096.;
    std::optional<Point> sample(double x,double y,bool captured,bool focused,bool rawMotion=false) {
        if(!std::isfinite(x) || !std::isfinite(y)) {rebase();return {};}
        const Point next{x,y};
        if(!initialized_) {
            last_=continuous_=next;
            initialized_=true;
            ready_=captured && focused;
            return continuous_;
        }
        if(!captured || !focused || !ready_) {
            last_=next;
            ready_=captured && focused;
            return {};
        }
        const auto dx=next.x-last_.x,dy=next.y-last_.y;
        last_=next; // A discontinuity updates the real baseline, not the camera.
        if(!rawMotion && std::max(std::abs(dx),std::abs(dy))>maxEventPixels) return {};
        continuous_.x+=dx;continuous_.y+=dy;
        return continuous_;
    }
    void rebase() {ready_=false;}
private:
    Point last_{},continuous_{};
    bool initialized_{},ready_{};
};

class CapturedLook {
    friend struct CapturedLookNativeSmoke;
public:
    explicit CapturedLook(GLFWwindow* window):window_(window) {
        if(!window_)return;
        self_=this; // Poker3D owns one gameplay window.
        previousCursor_=glfwSetCursorPosCallback(window_,cursor);
        previousFocus_=glfwSetWindowFocusCallback(window_,focus);
        syncMode();
    }
    CapturedLook(const CapturedLook&)=delete;
    CapturedLook& operator=(const CapturedLook&)=delete;
    ~CapturedLook(){detach();}
    void syncMode() {
        if(!window_)return;
        const int mode=glfwGetInputMode(window_,GLFW_CURSOR);
        if(mode!=mode_){mode_=mode;delta_.rebase();}
    }
    void detach() {
        if(!window_)return;
        if(const auto current=glfwSetCursorPosCallback(window_,previousCursor_);current!=cursor)
            glfwSetCursorPosCallback(window_,current);
        if(const auto current=glfwSetWindowFocusCallback(window_,previousFocus_);current!=focus)
            glfwSetWindowFocusCallback(window_,current);
        if(self_==this)self_=nullptr;
        window_=nullptr;
    }
private:
    static inline CapturedLook* self_{};
    GLFWwindow* window_{};
    GLFWcursorposfun previousCursor_{};
    GLFWwindowfocusfun previousFocus_{};
    CapturedLookDelta delta_;
    int mode_{};
    static void cursor(GLFWwindow* window,double x,double y) {
        auto* s=self_;
        if(!s || s->window_!=window)return;
        s->syncMode();
        s->routeSample(x,y,glfwGetWindowAttrib(window,GLFW_FOCUSED)==GLFW_TRUE,
                       glfwGetInputMode(window,GLFW_RAW_MOUSE_MOTION)==GLFW_TRUE);
    }
    void routeSample(double x,double y,bool focused,bool raw) {
        const auto p=delta_.sample(x,y,mode_==GLFW_CURSOR_DISABLED,focused,raw);
        if(p && previousCursor_)previousCursor_(window_,p->x,p->y);
    }
    static void focus(GLFWwindow* window,int focused) {
        auto* s=self_;
        if(!s || s->window_!=window)return;
        s->delta_.rebase();
        if(s->previousFocus_)s->previousFocus_(window,focused);
    }
};
}
