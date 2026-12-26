// Console only: place tests/cashier-stub before the Caldera SDK includes.
// Compile with C++20, -I src and POKER3D_SCREEN_HUD/POKER3D_SCREEN_SPRITES.
#include <Caldera/Engine/Engine.h>
#include "CashierMenu.h"
#include "HoldemTable.h"
#include <cstdlib>
#include <iostream>
using namespace Poker3D;
struct GLFWwindow {};
namespace { int button=GLFW_RELEASE; double cursorX=0,cursorY=0; int fakeCursorMode=GLFW_CURSOR_DISABLED; }
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int* x,int* y){*x=3840;*y=2160;}
void glfwGetWindowSize(GLFWwindow*,int* x,int* y){*x=1920;*y=1080;}
void glfwGetCursorPos(GLFWwindow*,double* x,double* y){*x=cursorX;*y=cursorY;}
int glfwGetInputMode(GLFWwindow*,int){return fakeCursorMode;}
void glfwSetInputMode(GLFWwindow*,int,int mode){fakeCursorMode=mode;}
int glfwGetWindowAttrib(GLFWwindow*,int){return GLFW_TRUE;}
int glfwGetKey(GLFWwindow*,int){return GLFW_RELEASE;}
int glfwGetMouseButton(GLFWwindow*,int){return button;}
}
static void expect(bool ok,const char* text){if(!ok){std::cerr<<text<<'\n';std::exit(1);}}
int main() try {
    Caldera::Engine::Engine engine;
    GLFWwindow win;
    CashierMenu cashier(engine);
    HoldemTable table(engine);
    Holdem game;
    game.street=Street::Complete;
    LocalWallet wallet;
    const auto refresh=[&]{
#ifdef POKER3D_OLD_BANKROLL_PATH
        table.refresh(game,-1,-1,{});
#else
        table.refreshBankroll(game);
#endif
    };
    refresh();
    int applied=0;
    auto& stack=game.players[0].stack;
    const auto exchange=[&](CashierRequest request) {
        const auto result=wallet.exchange(0,request,stack,!game.inHand(),0);
        if(result==ExchangeResult::Applied){++applied;refresh();}
        return CashierBalances{result,wallet.cash(0),stack};
    };
    const auto tick=[&](bool open=false) {
        expect(cashier.tick(&win,true,true,open,wallet.cash(0),stack,wallet.cashierRules(),exchange)
               && cashier.active(),"cashier closed");
    };
    const auto click=[&](const char*,std::size_t row) {
        const HudViewport vp(&win);
        for(const auto id:{row==2?CashierMenu::Buy:CashierMenu::Sell,CashierMenu::Confirm}) {
            const auto b=InventoryControlsLayout::fit(vp,CashierMenu::actionRect(id));
            cursorX=(b.x+b.w/2)/2; cursorY=(b.y+b.h/2)/2;
            button=GLFW_PRESS; tick(); tick();
            button=GLFW_RELEASE; tick();
        }
        unsigned entries=0;
        engine.screenSprites().submit(3840,2160,[&](const auto&,float,float){++entries;});
        expect(entries>70 && entries<1024,"4K HUD grew, clipped, or vanished");
    };
    tick(true);
    for(int i=0;i<52;++i) click("Buy 100 Chips for 100 Money",2);
    expect(applied==50 && stack==6000 && wallet.cash(0)==0,"repeated buy or capacity invalid");
    for(int i=0;i<62;++i) click("Sell 100 Chips for 100 Money",3);
    expect(applied==110 && stack==0 && wallet.cash(0)==6000,"repeated sell or denial invalid");
    const auto allocated=engine.totalObjects;
    expect(allocated<=2u*4u*bankrollGeometry::perSeatCap,"chip pool grew past per-seat limit");
    game.players[0].stack=1000000;
    refresh();
    expect(engine.totalObjects==allocated,"large balance expanded scenes beyond previous visual cap");
    std::cout<<"Cashier 4K: 110 applied buys/sells plus repeated denials, accurate balances, bounded actual sprite and mesh-object paths PASS\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"Poker3D: "<<e.what()<<'\n';
    return 1;
}
