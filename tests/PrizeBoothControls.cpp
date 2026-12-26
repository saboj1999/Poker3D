#include <Caldera/Engine/Engine.h>
#include "PrizeBoothMenu.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
struct GLFWwindow {};
namespace {int button=GLFW_RELEASE,mode=GLFW_CURSOR_HIDDEN,arrow=GLFW_RELEASE;
int left=GLFW_RELEASE,enter=GLFW_RELEASE,downKey=GLFW_RELEASE,escape=GLFW_RELEASE;
int focus=GLFW_TRUE,w=3840,h=2160;double x=0,y=0;}
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int* a,int* b){*a=w;*b=h;}
void glfwGetWindowSize(GLFWwindow*,int* w,int* h){*w=1920;*h=1080;}
void glfwGetCursorPos(GLFWwindow*,double* a,double* b){*a=x;*b=y;}
int glfwGetInputMode(GLFWwindow*,int){return mode;}
void glfwSetInputMode(GLFWwindow*,int,int m){mode=m;}
int glfwGetWindowAttrib(GLFWwindow*,int){return focus;}
int glfwGetKey(GLFWwindow*,int k){return k==GLFW_KEY_RIGHT?arrow:k==GLFW_KEY_LEFT?left:k==GLFW_KEY_ENTER?enter:
    k==GLFW_KEY_DOWN?downKey:k==GLFW_KEY_ESCAPE?escape:GLFW_RELEASE;}
int glfwGetMouseButton(GLFWwindow*,int){return button;}
}
struct DeferredPrizes:SoloPrizes {
    bool waiting=false;unsigned requests=0;
    std::optional<PrizeResult> receipt;
    std::string lastSku;
    bool purchasePending() const {return waiting;}
    PrizeResult buy(PrizeRequest request,bool) {++requests;lastSku=request.sku;waiting=true;return PrizeResult::Unavailable;}
    std::optional<PrizeResult> takePurchaseResult() {return std::exchange(receipt,{});}
};
int main() {
    Caldera::Engine::Engine engine;GLFWwindow window;
    const auto click=[&](auto& booth,auto& prizes,InventoryControlsLayout::Rect design) {
        const auto r=InventoryControlsLayout::fit(HudViewport(&window),design);
        x=(r.x+r.w*.5f)*1920/w;y=(r.y+r.h*.5f)*1080/h;
        button=GLFW_PRESS;booth.tick(&window,&prizes,true,true,false);
        booth.tick(&window,&prizes,true,true,false);
        button=GLFW_RELEASE;booth.tick(&window,&prizes,true,true,false);
    };
    SoloPrizes solo;solo.applyRouletteTickets(100);
    PrizeBoothMenu booth(engine);
    assert(booth.tick(&window,&solo,true,true,true)&&mode==GLFW_CURSOR_NORMAL);
    click(booth,solo,InventoryControlsLayout::prizePrevious());assert(booth.page()==0&&solo.tickets()==100);
    // A disabled arrow also fences a simultaneous confirm through its release.
    auto first=InventoryControlsLayout::fit(HudViewport(&window),InventoryControlsLayout::prizePrevious());
    x=(first.x+first.w*.5f)*1920/w;y=(first.y+first.h*.5f)*1080/h;
    button=GLFW_PRESS;enter=GLFW_PRESS;booth.tick(&window,&solo,true,true,false);
    button=GLFW_RELEASE;booth.tick(&window,&solo,true,true,false);
    booth.tick(&window,&solo,true,true,false);
    enter=GLFW_RELEASE;booth.tick(&window,&solo,true,true,false);
    assert(booth.page()==0&&solo.tickets()==100);
    click(booth,solo,InventoryControlsLayout::prizeNext());assert(booth.page()==1&&solo.tickets()==100);
    click(booth,solo,InventoryControlsLayout::prizeNext());assert(booth.page()==2);
    click(booth,solo,InventoryControlsLayout::prizeNext());assert(booth.page()==2&&solo.tickets()==100);
    // Arrow capture dragged to Buy cannot dispatch a purchase.
    auto move=[&](InventoryControlsLayout::Rect r) {
        r=InventoryControlsLayout::fit(HudViewport(&window),r);
        x=(r.x+r.w*.5f)*1920/w;y=(r.y+r.h*.5f)*1080/h;
    };
    move(InventoryControlsLayout::prizePrevious());button=GLFW_PRESS;booth.tick(&window,&solo,true,true,false);
    move(InventoryControlsLayout::buy());button=GLFW_RELEASE;booth.tick(&window,&solo,true,true,false);
    assert(booth.page()==2&&solo.tickets()==100);
    // Resize while captured cancels the release; held Enter is fenced as well.
    move(InventoryControlsLayout::prizePrevious());button=GLFW_PRESS;booth.tick(&window,&solo,true,true,false);
    w=1600;h=900;enter=GLFW_PRESS;booth.tick(&window,&solo,true,true,false);
    move(InventoryControlsLayout::prizePrevious());button=GLFW_RELEASE;booth.tick(&window,&solo,true,true,false);
    enter=GLFW_RELEASE;booth.tick(&window,&solo,true,true,false);
    assert(booth.page()==2&&solo.tickets()==100);
    click(booth,solo,InventoryControlsLayout::prizePrevious());assert(booth.page()==1);
    click(booth,solo,InventoryControlsLayout::prizePrevious());assert(booth.page()==0);
    // Existing item-by-item keyboard browsing still crosses page boundaries.
    left=GLFW_PRESS;booth.tick(&window,&solo,true,true,false);
    left=GLFW_RELEASE;booth.tick(&window,&solo,true,true,false);assert(booth.page()==2);
    arrow=GLFW_PRESS;booth.tick(&window,&solo,true,true,false);
    arrow=GLFW_RELEASE;booth.tick(&window,&solo,true,true,false);assert(booth.page()==0);
    click(booth,solo,InventoryControlsLayout::buy());
    click(booth,solo,InventoryControlsLayout::buy());
    assert(solo.tickets()==94&&solo.inventory().slotted(1,1)->sku=="rubber-duck");
    assert(solo.inventory().slotted(1,2)->sku=="rubber-duck"&&!solo.inventory().equipped(1));
    click(booth,solo,InventoryControlsLayout::tile(1));
    click(booth,solo,InventoryControlsLayout::buy());
    assert(solo.tickets()==90&&solo.inventory().slotted(1,3)->sku=="pistol");
    for(int i=0;i<21;++i) assert(solo.itemAuthority().grantItem(1,"rubber-duck"));
    click(booth,solo,InventoryControlsLayout::buy());assert(solo.tickets()==90);
    click(booth,solo,InventoryControlsLayout::close());
    assert(!booth.active()&&mode==GLFW_CURSOR_HIDDEN);
    DeferredPrizes remote;remote.applyRouletteTickets(100);
    PrizeBoothMenu joined(engine);joined.tick(&window,&remote,true,true,true);
    click(joined,remote,InventoryControlsLayout::buy());
    click(joined,remote,InventoryControlsLayout::buy());
    assert(remote.requests==1&&remote.purchasePending());
    remote.waiting=false;remote.receipt=PrizeResult::Applied;
    joined.tick(&window,&remote,true,true,false);
    click(joined,remote,InventoryControlsLayout::buy());
    assert(remote.requests==2);
    click(joined,remote,InventoryControlsLayout::close());
    // Every visible tile retains its own SDK action, on all three pages.
    DeferredPrizes grid;grid.applyRouletteTickets(100);
    PrizeBoothMenu tiled(engine);tiled.tick(&window,&grid,true,true,true);
    for(std::size_t page=0;page<PrizeBoothMenu::pageCount;++page) {
        for(std::size_t i=0;i<6&&page*6+i<PrizeCatalog::sales.size();++i) {
            click(tiled,grid,InventoryControlsLayout::tile(i));
            grid.waiting=false;
            click(tiled,grid,InventoryControlsLayout::buy());
            assert(grid.lastSku==PrizeCatalog::get(PrizeCatalog::sales[page*6+i])->sku);
        }
        if(page+1<PrizeBoothMenu::pageCount) click(tiled,grid,InventoryControlsLayout::prizeNext());
    }
    assert(grid.requests==16);
    // The two unused last-page cells are not targets; selected item is stable.
    const auto sku=grid.lastSku;
    click(tiled,grid,InventoryControlsLayout::tile(5));grid.waiting=false;
    click(tiled,grid,InventoryControlsLayout::buy());assert(grid.lastSku==sku);
    // Losing focus while an arrow is held cancels capture and restores OS cursor.
    move(InventoryControlsLayout::prizePrevious());button=GLFW_PRESS;tiled.tick(&window,&grid,true,true,false);
    focus=GLFW_FALSE;tiled.tick(&window,&grid,true,true,false);
    assert(!tiled.active()&&mode==GLFW_CURSOR_HIDDEN);
    button=GLFW_RELEASE;focus=GLFW_TRUE;
    assert(tiled.tick(&window,&grid,true,true,false)); // release still consumed
    assert(!tiled.tick(&window,&grid,true,true,false));
    SoloPrizes keyboard;keyboard.applyRouletteTickets(100);
    PrizeBoothMenu keys(engine);keys.tick(&window,&keyboard,true,true,true);
    for(int i=0;i<6;++i) {
        downKey=GLFW_PRESS;keys.tick(&window,&keyboard,true,true,false);
        downKey=GLFW_RELEASE;keys.tick(&window,&keyboard,true,true,false);
    }
    enter=GLFW_PRESS;keys.tick(&window,&keyboard,true,true,false);
    keys.tick(&window,&keyboard,true,true,false);assert(keyboard.tickets()==97);
    enter=GLFW_RELEASE;keys.tick(&window,&keyboard,true,true,false);
    escape=GLFW_PRESS;assert(keys.tick(&window,&keyboard,true,true,false));
    assert(!keys.active()&&mode==GLFW_CURSOR_HIDDEN);
    assert(keys.tick(&window,&keyboard,true,true,false));
    escape=GLFW_RELEASE;assert(keys.tick(&window,&keyboard,true,true,false));
    assert(!keys.tick(&window,&keyboard,true,true,false));
    std::cout<<"PASS: actual booth adapter first/last paging, disabled ends, drag-to-Buy and resize/held-Enter fences, keyboard wrap, scaled grid/Buy, repeat/no-autoequip/full-bag, pending gates, hidden cursor restores\n";
}
