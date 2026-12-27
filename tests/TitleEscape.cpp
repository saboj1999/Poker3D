#include "../src/PokerMenus.h"
#include <cassert>
#include <iostream>

struct GLFWwindow {};
namespace { std::array<int,GLFW_KEY_LAST+1> keys{}; }
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int* x,int* y){*x=1280;*y=720;}
void glfwGetWindowSize(GLFWwindow*,int* x,int* y){*x=1280;*y=720;}
void glfwGetCursorPos(GLFWwindow*,double* x,double* y){*x=*y=0;}
int glfwGetInputMode(GLFWwindow*,int){return GLFW_CURSOR_NORMAL;}
void glfwSetInputMode(GLFWwindow*,int,int){}
int glfwGetWindowAttrib(GLFWwindow*,int){return GLFW_TRUE;}
int glfwGetKey(GLFWwindow*,int i){return keys[i];}
int glfwGetMouseButton(GLFWwindow*,int){return GLFW_RELEASE;}
const char* glfwGetClipboardString(GLFWwindow*){return nullptr;}
}
int main(){
    using namespace Poker3D;
    Caldera::Engine::Engine engine;
    GLFWwindow win;
    PokerMenus menu(engine);
    const auto tick=[&](bool pending=false){return menu.tick(&win,true,pending).action;};
    const auto press=[&](int key,bool pending=false){
        keys[key]=GLFW_PRESS;
        const auto result=tick(pending);
        assert(tick(pending)==MenuAction::None);
        keys[key]=GLFW_RELEASE;
        assert(tick(pending)==MenuAction::None);
        return result;
    };
    menu.openTitle();
    tick();
    assert(press(GLFW_KEY_ESCAPE)==MenuAction::None && menu.active());
    assert(press(GLFW_KEY_UP)==MenuAction::None);
    assert(press(GLFW_KEY_ESCAPE)==MenuAction::None && menu.active()); // Quit highlighted
    assert(press(GLFW_KEY_ENTER)==MenuAction::Exit);
    menu.openTitle("Connecting... Esc cancels");
    tick(true);
    assert(press(GLFW_KEY_ESCAPE,true)==MenuAction::CancelPending);
    menu.openTitle("Join cancelled.");
    tick();
    assert(press(GLFW_KEY_ESCAPE)==MenuAction::None);
    menu.openPause();
    tick();
    assert(press(GLFW_KEY_ESCAPE)==MenuAction::Resume);
    std::cout<<"Title Esc stays open; highlighted Quit requires activation; pending Join cancels once; Pause resumes.\n";
}
