#include <Caldera/Engine/Engine.h>
#include "CashierMenu.h"
#include "CashierWire.h"
#include <cstdlib>
#include <iostream>
using namespace Poker3D;
struct GLFWwindow {};
namespace {int width=1920,height=1080,mode=GLFW_CURSOR_DISABLED;}
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int* x,int* y){*x=width;*y=height;}
void glfwGetWindowSize(GLFWwindow*,int* x,int* y){*x=width;*y=height;}
void glfwGetCursorPos(GLFWwindow*,double* x,double* y){*x=0;*y=0;}
int glfwGetInputMode(GLFWwindow*,int){return mode;}
void glfwSetInputMode(GLFWwindow*,int,int m){mode=m;}
int glfwGetWindowAttrib(GLFWwindow*,int){return GLFW_FALSE;}
int glfwGetKey(GLFWwindow*,int){return GLFW_RELEASE;}
int glfwGetMouseButton(GLFWwindow*,int){return GLFW_RELEASE;}
}
static void check(bool b,const char* text){if(!b){std::cerr<<text<<'\n';std::exit(1);}}
int main() {
    check(CashierAmount::maximum(5000,1000,{2,5,5100},ExchangeDirection::BuyChips)==820,"receiving chip cap");
    check(CashierAmount::maximum(5000,1000,{2,5,5100},ExchangeDirection::SellChips)==50,"receiving money cap");
    check(CashierAmount::maximum(5000,1000,{0,5,5100},ExchangeDirection::BuyChips)==0,"invalid rate");
    auto packet=CashierWire::encodeRequest({1,ExchangeDirection::BuyChips,137});
    check(CashierWire::decodeRequest(packet)->lots==137,"variable wire");
    packet[5]=1;check(!CashierWire::decodeRequest(packet),"payload version");
    packet=CashierWire::encodeRequest({1,ExchangeDirection::BuyChips,137});
    packet.resize(14);check(!CashierWire::decodeRequest(packet),"legacy fixed packet rejected");
    Caldera::Engine::Engine engine;GLFWwindow window;CashierMenu menu(engine);
    LocalWallet wallet;int chips=1000,calls=0;
    CashierMenu::TestInput input;
    const auto exchange=[&](CashierRequest r) {
        ++calls;return CashierBalances{wallet.exchange(0,r,chips,true,0),wallet.cash(0),chips};
    };
    const auto tick=[&](bool open=false) {
        return menu.tick(&window,true,true,open,wallet.cash(0),chips,wallet.cashierRules(),exchange,&input);
    };
    const auto click=[&](unsigned id) {
        const HudViewport vp(&window);auto r=InventoryControlsLayout::fit(vp,CashierMenu::actionRect(id));
        input.x=r.x+r.w/2;input.y=r.y+r.h/2;input.pointerDown=true;tick();tick();
        input.pointerDown=false;tick();
    };
    tick(true);tick();
    input.plus=true;tick();tick();check(menu.selectedLots()==101,"held plus repeated");
    input.plus=false;tick();check(calls==0&&wallet.cash(0)==5000,"preview debited");
    auto r=InventoryControlsLayout::fit(HudViewport(&window),CashierMenu::sliderRect());
    input.x=r.x+r.w/2;input.y=r.y+r.h/2;input.pointerDown=true;tick();
    input.x=r.x+r.w-1;tick();check(calls==0&&menu.selectedLots()>101,"slider preview");
    const auto beforeResize=menu.selectedLots();
    width=960;height=640;input.x=1;tick();tick();
    check(menu.selectedLots()==beforeResize,"resize did not cancel pointer capture");
    input.pointerDown=false;tick();
    check(calls==0,"resize spent");
    input.escape=true;check(tick()&&!menu.active(),"escape close");
    check(tick(),"escape held leaked");input.escape=false;check(tick(),"release frame leaked");
    tick(true);tick();check(menu.active(),"reopen");
    click(CashierMenu::Sell);check(calls==0,"selector spent");
    input.max=true;tick();input.max=false;tick();check(menu.selectedLots()==1000,"max");
    click(CashierMenu::Confirm);
    check(calls==1&&wallet.cash(0)==6000&&chips==0,"exactly one variable exchange");
    input.escape=true;tick();input.escape=false;tick();tick(true);tick();
    // An unresolved host request locks every further submission until matching receipt.
    int pendingCalls=0;
    const auto pending=[&](CashierRequest) {++pendingCalls;return CashierBalances{{},wallet.cash(0),chips};};
    const auto pendingTick=[&] {menu.tick(&window,true,true,false,wallet.cash(0),chips,wallet.cashierRules(),pending,&input);};
    click(CashierMenu::Buy);
    r=InventoryControlsLayout::fit(HudViewport(&window),CashierMenu::actionRect(CashierMenu::Confirm));
    input.x=r.x+r.w/2;input.y=r.y+r.h/2;input.pointerDown=true;pendingTick();
    input.pointerDown=false;pendingTick();
    input.pointerDown=true;pendingTick();input.pointerDown=false;pendingTick();
    check(pendingCalls==1&&menu.pending()&&wallet.cash(0)==6000,"pending duplicate or early debit");
    std::cout<<"CashierVariable: ratio/caps, version, preview, keys, slider, resize, Esc release fence, exact-once and pending PASS\n";
}
