#include <Caldera/Engine/Engine.h>
#include "../src/PokerMenus.h"
#include <array>
#include <cstdlib>
#include <iostream>

struct GLFWwindow {};
namespace {
int w=1280,h=720,lw=1280,lh=720,cursor=GLFW_CURSOR_NORMAL;
int click=GLFW_RELEASE;
double px=0,py=0;
std::array<int,GLFW_KEY_LAST+1> key{};
const char* clipboard="76561197960265731";
}
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int* x,int* y){*x=w;*y=h;}
void glfwGetWindowSize(GLFWwindow*,int* x,int* y){*x=lw;*y=lh;}
void glfwGetCursorPos(GLFWwindow*,double* x,double* y){*x=px;*y=py;}
int glfwGetInputMode(GLFWwindow*,int){return cursor;}
void glfwSetInputMode(GLFWwindow*,int,int mode){cursor=mode;}
int glfwGetWindowAttrib(GLFWwindow*,int){return GLFW_TRUE;}
int glfwGetKey(GLFWwindow*,int i){return key[i];}
int glfwGetMouseButton(GLFWwindow*,int){return click;}
const char* glfwGetClipboardString(GLFWwindow*){return clipboard;}
}
using namespace Poker3D;
using Caldera::Engine::HudSprite;
static void expect(bool ok,const char* why){if(!ok){std::cerr<<why<<'\n';std::exit(1);}}
int main(){
    Caldera::Engine::Engine engine;
    GLFWwindow win;
    PokerMenus menu(engine);
    auto tick=[&]{return menu.tick(&win,true);};
    auto tap=[&](std::string_view row,unsigned index) {
        const auto b=HudStyleLayout::box(row,HudAnchor::Center,0.f,-170.f+56.f*static_cast<float>(index),w,h);
        px=(b.x+b.w/2)*lw/w; py=(b.y+b.h/2)*lh/h;
        click=GLFW_PRESS; const auto action=tick(); click=GLFW_RELEASE; tick(); return action;
    };
    auto paste=[&]{
        key[GLFW_KEY_LEFT_CONTROL]=key[GLFW_KEY_V]=GLFW_PRESS; tick();
        key[GLFW_KEY_LEFT_CONTROL]=key[GLFW_KEY_V]=GLFW_RELEASE; tick();
    };
    auto find=[&](const auto& rect){
        bool found=false;
        engine.screenSprites().submit(static_cast<float>(w),static_cast<float>(h),
            [&](const HudSprite& sprite,float x,float y){
                expect(x>=-.02f&&y>=-.02f&&x+sprite.width<=w+.02f&&y+sprite.height<=h+.02f,"rendered sprite clipped");
                const float inset=3.f*rect.scale;
                if(std::abs(x-rect.x-inset)<.02f && std::abs(y-rect.y-inset)<.02f &&
                   std::abs(sprite.width-rect.w+2*inset)<.02f&&std::abs(sprite.height-rect.h+2*inset)<.02f) found=true;
            });
        return found;
    };
    auto row=[&](std::string_view label,float offset) { return HudStyleLayout::box(label,HudAnchor::Center,0.f,offset,w,h); };
    menu.openTitle(); tick();
    const auto small=row("Poker3D",-248);
    expect(find(small),"title sprite at 720p");
    w=1920;h=1080;lw=1280;lh=720; tick();
    const auto normal=row("Poker3D",-248);
    expect(find(normal)&&normal.w>small.w,"live title resize increased rendered size");
    expect(tap("Host",0).action==MenuAction::None && find(row("Host a private room",-248)),"host click under HiDPI");
    paste();
    expect(find(row("Guest 1: 76561197960265731",-170)),"host form displays entered ID");
    w=3840;h=2160;lw=1920;lh=1080; tick();
    expect(find(row("Guest 1: 76561197960265731",-170)),"host form retained text at 4K resize");
    const auto host=tap("Start room",3);
    expect(host.action==MenuAction::Host && host.steamIds.size()==1,"4K host pointer submits host request");
    menu.openTitle(); tick();
    expect(tap("Join",1).action==MenuAction::None && find(row("Join a private room",-248)),"join click and draw");
    paste();
    w=1280;h=720;lw=1280;lh=720; tick();
    const auto join=tap("Connect",1);
    expect(join.action==MenuAction::Join && join.steamIds.size()==1,"join pointer submits after resize");
    menu.openPause(); tick();
    expect(find(row("Pause",-248)),"pause redisplays same HUD style");
    w=3840;h=2160;lw=1920;lh=1080;tick();
    expect(tap("Resume",0).action==MenuAction::Resume,"pause pointer after HiDPI resize");
    menu.close();
    expect(!find(row("Pause",-248)),"closed menu clears retained sprites");
    NeutralHud gameplay(engine);
    gameplay.set("wallet","Money: 5000",HudAnchor::TopRight,-24.f,120.f);
    gameplay.set("pot","POT 50",HudAnchor::TopLeft,24.f,24.f);
    gameplay.set("turn","YOUR TURN",HudAnchor::Center,0.f,-400.f);
    gameplay.set("seat","E: SIT",HudAnchor::BottomLeft,24.f,-24.f);
    for(auto [nextW,nextH]:{std::pair{3840,2160},std::pair{1920,1080},std::pair{1280,720},std::pair{1024,768}}) {
        w=nextW; h=nextH; gameplay.draw(w,h);
        expect(find(HudStyleLayout::box("Money: 5000",HudAnchor::TopRight,-24.f,120.f,w,h)),"wallet did not resize");
        expect(find(HudStyleLayout::box("POT 50",HudAnchor::TopLeft,24.f,24.f,w,h)),"table did not resize");
        expect(find(row("YOUR TURN",-400.f)),"turn did not resize");
        expect(find(HudStyleLayout::box("E: SIT",HudAnchor::BottomLeft,24.f,-24.f,w,h)),"seat prompt did not resize");
    }
    std::cout<<"Responsive HUD: one live resize session, actual sprite submission, title/host/join/pause HiDPI clicks and game anchors PASS\n";
}
