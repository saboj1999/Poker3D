#include <Caldera/Engine/Engine.h>
#include "InventoryMenu.h"
#include <cstdlib>
#include <iostream>

struct GLFWwindow {};
namespace {
int w=1280,h=720,mouse=GLFW_RELEASE,cursorState=GLFW_CURSOR_DISABLED,focus=GLFW_TRUE;
double fakeX=0,fakeY=0;
std::array<int,GLFW_KEY_LAST+1> keys{};
}
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int* a,int* b){*a=w;*b=h;}
void glfwGetWindowSize(GLFWwindow*,int* a,int* b){*a=w/2;*b=h/2;}
void glfwGetCursorPos(GLFWwindow*,double* a,double* b){*a=fakeX;*b=fakeY;}
int glfwGetInputMode(GLFWwindow*,int){return cursorState;}
void glfwSetInputMode(GLFWwindow*,int,int mode){cursorState=mode;}
int glfwGetWindowAttrib(GLFWwindow*,int){return focus;}
int glfwGetKey(GLFWwindow*,int k){return keys[k];}
int glfwGetMouseButton(GLFWwindow*,int){return mouse;}
}
using namespace Poker3D;
using Rect=InventoryTileLayout::Rect;
static void expect(bool ok,const char* why){if(!ok){std::cerr<<why<<'\n';std::exit(1);}}

int main() {
    Caldera::Engine::Engine engine;
    InventoryMenu menu(engine);
    SoloPrizes prizes;
    GLFWwindow win;
    constexpr auto id=SoloPrizes::localPlayer;
    auto time=std::chrono::steady_clock::time_point{};
    const auto tick=[&](bool allow=true){return menu.tick(&win,&prizes,allow,time);};
    const auto elapsed=[&](int ms){time+=std::chrono::milliseconds(ms);return tick();};
    const auto tap=[&](int k,bool allow=true){keys[k]=GLFW_PRESS;auto r=tick(allow);keys[k]=GLFW_RELEASE;tick(allow);return r;};
    const auto cell=[&](std::size_t n){return InventoryTileLayout::backpack(HudViewport(&win),n);};
    const auto slot=[&](std::size_t n){return InventoryTileLayout::quick(HudViewport(&win),n);};
    const auto aim=[&](Rect r){fakeX=(r.x+r.side*.5f)/2.;fakeY=(r.y+r.side*.5f)/2.;};
    const auto drag=[&](Rect from,Rect to) {
        aim(from);mouse=GLFW_PRESS;expect(tick().primaryAction==ItemAction::None,"modal drag used item");
        aim(to);tick();mouse=GLFW_RELEASE;
        expect(tick().primaryAction==ItemAction::None,"modal drop leaked primary action");
    };
    const auto drawn=[&](Rect r,int cellIndex) {
        unsigned n=0;
        engine.screenSprites().submit(static_cast<float>(w),static_cast<float>(h),[&](const auto& sp,float sx,float sy) {
            if(std::abs(sx-r.x)<.02f&&std::abs(sy-r.y)<.02f&&std::abs(sp.width-r.side)<.02f&&
               std::abs(sp.height-r.side)<.02f&&std::abs(sp.u0-(cellIndex*64.f+.5f)/640.f)<.0001f) ++n;
        });
        return n;
    };
    const auto tooltip=[&](std::string_view name) {
        const float s=HudViewport::scale(w,h);
        const auto measure=HudStyleLayout::box(name,HudAnchor::TopLeft,0,0,w,h);
        const float mx=static_cast<float>(fakeX*2),my=static_cast<float>(fakeY*2);
        const auto x=mx+s*14.f+measure.w<=w?mx+s*14.f:mx-s*14.f-measure.w;
        const auto y=my+s*18.f+measure.h<=h?my+s*18.f:my-s*14.f-measure.h;
        const auto expected=HudStyleLayout::box(name,HudAnchor::TopLeft,x/s,y/s,w,h);
        bool found=false;
        engine.screenSprites().submit(static_cast<float>(w),static_cast<float>(h),[&](const auto& sp,float sx,float sy) {
            if(std::abs(sx-expected.x)<.02f&&std::abs(sy-expected.y)<.02f&&
               std::abs(sp.width-expected.w)<.02f&&std::abs(sp.height-expected.h)<.02f) found=true;
        });
        return found;
    };
    prizes.settleCompletedHand(1,true,true);
    expect(prizes.buy({1,"rubber-duck"},true)==PrizeResult::Applied,"purchase failed");
    const auto cube=prizes.inventory().hotbarId(id,0);
    const auto duck=prizes.inventory().hotbarId(id,1);
    expect(cube&&duck&&cube!=duck,"missing distinct IDs");
    tick();
    expect(drawn(slot(0),0)==1 && drawn(cell(0),0)==0,"gameplay hotbar/grid visibility");
    tap(GLFW_KEY_2,false);
    expect(!prizes.inventory().selectedSlot(id)&&drawn(slot(0),0)==1,"other room UI leaked input or hid bar");
    expect(tap(GLFW_KEY_I).consumeGameplay&&menu.active(),"I failed to open backpack");
    for(auto size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160}}) {
        w=size.first;h=size.second;tick();
        for(unsigned i=0;i<20;++i) expect(drawn(cell(i),0)==1,"missing backpack tile");
        for(unsigned i=0;i<5;++i) expect(drawn(slot(i),0)==1,"missing hotbar tile");
        expect(drawn(slot(0).inset(.14f),3)==1 && drawn(slot(1).inset(.14f),4)==1 &&
               drawn(cell(0).inset(.14f),3)==0,"items were rendered in two places");
        aim(slot(1));tick();
        expect(!tooltip("Rubber Duck"),"tooltip appeared immediately");
        elapsed(999);
        expect(!tooltip("Rubber Duck"),"tooltip appeared before one second");
        elapsed(1);
        expect(tooltip("Rubber Duck"),"same item didn't show tooltip at one second");
        aim(cell(4));tick();
        expect(!tooltip("Rubber Duck"),"leaving item didn't hide the tooltip");
        aim(slot(0));tick();
        expect(!tooltip("Test Cube"),"switching to a new instance reused delay");
        elapsed(1000);
        expect(tooltip("Test Cube"),"tooltip missing after new item dwell");
        aim(slot(1));tick();
        expect(!tooltip("Rubber Duck"),"return to previous instance did not reset timer");
        drag(slot(0),slot(1));
        expect(prizes.inventory().hotbarId(id,0)==duck&&prizes.inventory().hotbarId(id,1)==cube,
               "hotbar-to-hotbar swap failed");
        drag(slot(1),cell(0));
        expect(!prizes.inventory().hotbarId(id,1)&&prizes.inventory().instanceId(id,0)==cube,
               "hotbar-to-backpack move duplicated item");
        drag(slot(0),cell(0));
        expect(prizes.inventory().hotbarId(id,0)==cube&&prizes.inventory().instanceId(id,0)==duck,
               "hotbar-to-occupied-backpack did not swap");
        drag(cell(0),cell(1));
        expect(!prizes.inventory().instanceId(id,0)&&prizes.inventory().instanceId(id,1)==duck,
               "backpack-to-backpack move failed");
        drag(cell(1),slot(0));
        expect(prizes.inventory().hotbarId(id,0)==duck&&prizes.inventory().instanceId(id,1)==cube,
               "backpack-to-occupied-hotbar did not swap");
        drag(cell(1),slot(1));
        expect(!prizes.inventory().instanceId(id,1)&&prizes.inventory().hotbarId(id,1)==cube,
               "backpack-to-hotbar move duplicated item");
        drag(slot(1),slot(0));
    }
    aim(slot(0));tick();elapsed(1000);
    expect(tooltip("Test Cube"),"tooltip not armed before drag");
    mouse=GLFW_PRESS;tick();
    expect(!tooltip("Test Cube"),"drag left tooltip visible");
    w=1920;h=1080;aim(cell(1));tick();mouse=GLFW_RELEASE;tick();
    expect(prizes.inventory().hotbarId(id,0)==cube,"stale drag survived resize");
    aim(slot(0));mouse=GLFW_PRESS;tick();
    focus=GLFW_FALSE;tick(); focus=GLFW_TRUE;aim(cell(1));mouse=GLFW_RELEASE;
    expect(tick().primaryAction==ItemAction::None && !menu.active()&&cursorState==GLFW_CURSOR_DISABLED&&
           prizes.inventory().hotbarId(id,0)==cube,"focus loss leaked stale drag or primary action");
    tick();tap(GLFW_KEY_I);aim(slot(0));mouse=GLFW_PRESS;tick();
    keys[GLFW_KEY_ESCAPE]=GLFW_PRESS;tick();keys[GLFW_KEY_ESCAPE]=GLFW_RELEASE;
    aim(cell(1));mouse=GLFW_RELEASE;
    expect(tick().primaryAction==ItemAction::None&&!menu.active()&&prizes.inventory().hotbarId(id,0)==cube,"close leaked stale drag");
    tick();tap(GLFW_KEY_I);
    aim(slot(0));tick();
    expect(!tooltip("Test Cube"),"close/reopen revived a stale tooltip");
    elapsed(1000);
    expect(tooltip("Test Cube"),"reopened tooltip did not mature normally");
    focus=GLFW_FALSE;tick();focus=GLFW_TRUE;tick();tap(GLFW_KEY_I);
    aim(slot(0));tick();
    expect(!tooltip("Test Cube"),"focus loss and reopen revived stale tooltip");
    tap(GLFW_KEY_I);tick();tap(GLFW_KEY_2);
    expect(drawn(slot(1),1)==1,"selected hotbar outline missing");
    mouse=GLFW_PRESS;expect(tick().primaryAction==ItemAction::Squeak&&tick().primaryAction==ItemAction::None,"gameplay duck input regressed");
    mouse=GLFW_RELEASE;tick();
    menu.hide(&win);
    expect(drawn(slot(0),0)==0,"title still has hotbar");
    std::cout<<"Inventory grid 720p/1080p/4K: 20+5 real sprites, cube/duck, cursor tooltip, drag/swap/clear, resize/focus/close fences, gameplay action PASS\n";
}
