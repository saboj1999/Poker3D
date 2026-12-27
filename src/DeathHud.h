#pragma once
#include "PlayerDeath.h"
#include "StationV010.h"

namespace Poker3D {
class DeathHud {
    using Rect=StationV010::Rect;
    using Tone=StationV010::Tone;
    using Align=StationV010::Align;
    using Cell=StationV010::Cell;
    static constexpr Rect button{-193.f,44.f,386.f,49.f};
    StationV010::Skin skin_;
    bool shown_=false, wasHeld_=true, pressed_=false;
    int savedCursor_=GLFW_CURSOR_DISABLED;
public:
    explicit DeathHud(Caldera::Engine::Engine& engine):skin_(engine,"death.v010.") {}
    bool input(GLFWwindow* window,bool active,bool pending,bool ownsInput=true) {
        const bool focused=ownsInput && glfwGetWindowAttrib(window,GLFW_FOCUSED)==GLFW_TRUE;
        const bool held=glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
        const bool confirm=glfwGetKey(window,GLFW_KEY_ENTER)==GLFW_PRESS;
        if(!active) {
            if(shown_ && glfwGetInputMode(window,GLFW_CURSOR)==GLFW_CURSOR_NORMAL)
                glfwSetInputMode(window,GLFW_CURSOR,savedCursor_);
            shown_=pressed_=false;wasHeld_=true;return false;
        }
        const HudViewport view(window);
        double x=0,y=0;glfwGetCursorPos(window,&x,&y);
        const bool hover=view.hasPointer() && StationV010::fit(view,button).contains(view.toFramebuffer(x,y));
        if(!shown_) {
            savedCursor_=glfwGetInputMode(window,GLFW_CURSOR);
            glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_NORMAL);
            shown_=true;pressed_=false;wasHeld_=true;
        }
        if(ownsInput && glfwGetInputMode(window,GLFW_CURSOR)!=GLFW_CURSOR_NORMAL)
            glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_NORMAL);
        if(!focused || pending) {pressed_=false;wasHeld_=true;return false;}
        if(!held && !confirm && !pressed_) {wasHeld_=false;return false;}
        if(confirm && !wasHeld_) {pressed_=false;wasHeld_=true;return true;}
        if(held && !wasHeld_) {pressed_=hover;wasHeld_=true;}
        if(!held && pressed_) {pressed_=false;return hover;}
        return false;
    }
    void draw(GLFWwindow* window,const Death::Life& life,bool clearPad=true) {
        const HudViewport view(window);
        skin_.begin(view);
        if(life.active()) {
            skin_.box({-235.f,-151.f,478.f,312.f},Cell::Shadow);
            skin_.box({-239.f,-156.f,478.f,312.f},Cell::Panel);
            skin_.label({-200.f,-134.f,400.f,28.f},"WHITE HOUSE",Tone::Gold,1.f,Align::Center);
            skin_.label({-200.f,-103.f,400.f,53.f},"You died",Tone::Ivory,2.3f,Align::Center);
            skin_.label({-203.f,-49.f,406.f,33.f},Death::label(life.cause),Tone::Muted,1.05f,Align::Center);
            skin_.solid({-193.f,-4.f,386.f,2.f},Cell::Line);
            skin_.label({-199.f,10.f,398.f,31.f},clearPad?"Return near the main bar":"Respawn area is occupied. Try again.",
                Tone::Muted,.94f,Align::Center);
            skin_.button(button,life.pending?"Waiting for host...":"Respawn",!life.pending,true,true);
            skin_.label({-194.f,106.f,388.f,28.f},"Enter to respawn",Tone::Muted,.85f,Align::Center);
        }
        skin_.end();
    }
};
}
