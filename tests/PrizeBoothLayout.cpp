#include <Caldera/Engine/Engine.h>
#include "PrizeBoothMenu.h"
#include <cstdlib>
#include <iostream>
struct GLFWwindow {};
namespace {
int w=1280,h=720,button=GLFW_RELEASE,cursorState=GLFW_CURSOR_DISABLED;
double mouseX=0,mouseY=0;
}
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int* x,int* y){*x=w;*y=h;}
void glfwGetWindowSize(GLFWwindow*,int* x,int* y){*x=w/2;*y=h/2;}
void glfwGetCursorPos(GLFWwindow*,double* x,double* y){*x=mouseX;*y=mouseY;}
int glfwGetInputMode(GLFWwindow*,int){return cursorState;}
void glfwSetInputMode(GLFWwindow*,int,int mode){cursorState=mode;}
int glfwGetWindowAttrib(GLFWwindow*,int){return GLFW_TRUE;}
int glfwGetKey(GLFWwindow*,int){return GLFW_RELEASE;}
int glfwGetMouseButton(GLFWwindow*,int){return button;}
}
using namespace Poker3D;
static void expect(bool ok,const char* why){if(!ok){std::cerr<<why<<'\n';std::exit(1);}}
int main(){
    Caldera::Engine::Engine engine;
    PrizeBoothMenu menu(engine);
    SoloPrizes prizes;
    GLFWwindow win;
    const auto tick=[&](bool open=false){return menu.tick(&win,&prizes,true,true,open);};
    const auto click=[&](std::string_view label,std::size_t row,bool gap=false) {
        const auto b=BoothRows::bounds(label,row,w,h);
        mouseX=(b.x+b.w/2)/2;
        mouseY=(gap ? b.y+b.h+2 : b.y+b.h/2)/2;
        button=GLFW_PRESS; tick();
        button=GLFW_RELEASE; tick();
    };
    const auto layout=[&](const std::array<std::string,6>& labels) {
        std::array<HudStyleLayout::Box,6> boxes{};
        for(std::size_t i=0;i<labels.size();++i) {
            boxes[i]=BoothRows::bounds(labels[i],i,w,h);
            if(i) expect(boxes[i-1].y+boxes[i-1].h<boxes[i].y,"overlapping panel rows");
        }
        std::array<unsigned,6> emitted{};
        engine.screenSprites().submit(static_cast<float>(w),static_cast<float>(h),
           [&](const auto& sprite,float x,float y) {
               for(std::size_t i=0;i<boxes.size();++i) {
                   const auto b=boxes[i];
                   if(!labels[i].empty() && std::abs(x-b.x)<.02f && std::abs(y-b.y)<.02f &&
                      std::abs(sprite.width-b.w)<.02f && std::abs(sprite.height-b.h)<.02f) ++emitted[i];
               }
           });
        for(std::size_t i=0;i<labels.size();++i)
            expect(emitted[i]==unsigned(!labels[i].empty()),"rendered panel isn't at pointer bounds");
    };
    const auto& duck=prizes.inventory().catalog().front();
    const std::string item(duck.name);
    const auto buy="Buy "+item+" (3 Tickets)";
    expect(tick(true)&&menu.active()&&cursorState==GLFW_CURSOR_NORMAL,"prize modal didn't open");
    layout({"Prize Booth","Tickets: 0",buy,"Equip "+item,"Close",""});
    click(buy,2);
    expect(prizes.tickets()==0&&!prizes.inventory().owns(SoloPrizes::localPlayer,duck.sku),"denied purchase changed inventory");
    layout({"Prize Booth","Tickets: 0",buy,"Equip "+item,"Close","Not enough Tickets"});
    prizes.settleCompletedHand(1,true,true);
    w=1920; h=1080; tick();
    click(buy,2,true);
    expect(prizes.tickets()==3,"gap activated purchase");
    click(buy,2);
    expect(prizes.tickets()==0&&prizes.inventory().owns(SoloPrizes::localPlayer,duck.sku),"purchase click failed after resize");
    w=3840; h=2160; tick();
    prizes.settleCompletedHand(2,true,true);
    click(buy,2);
    const auto first=prizes.inventory().hotbarId(SoloPrizes::localPlayer,1);
    const auto second=prizes.inventory().hotbarId(SoloPrizes::localPlayer,2);
    expect(first && second && first!=second && prizes.tickets()==0,"repeated purchase didn't charge and create a separate instance");
    const bool equipped=prizes.inventory().equipped(SoloPrizes::localPlayer)==duck.sku;
    const auto toggle=(equipped ? "Unequip ":"Equip ")+item;
    layout({"Prize Booth","Tickets: 0",buy,toggle,"Close","Purchased"});
    click(toggle,3);
    expect((prizes.inventory().equipped(SoloPrizes::localPlayer)==duck.sku)!=equipped,"equip toggle click failed at 4K");
    click("Close",4);
    expect(!menu.active()&&cursorState==GLFW_CURSOR_DISABLED,"close did not restore cursor");
    std::cout<<"Prize booth: actual sprites and pointer at 720p/1080p/4K, insufficient tickets, buy, equip toggle and close PASS\n";
}
