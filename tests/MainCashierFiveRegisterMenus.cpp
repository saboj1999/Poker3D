// CPU-only actual CashierMenu/InteractionMenu source, existing sprite recorder.
#include <Caldera/Engine/ScreenSprites.h>
#include "CashierMenu.h"
#include "CashierAccess.h"
#include "RoomPokerTables.h"
#include "CashierWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace G=GrandStations;namespace A=CashierAccess;
struct GLFWwindow {};
namespace {int mode=GLFW_CURSOR_DISABLED;}
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int* x,int* y){*x=1280;*y=720;}
void glfwGetWindowSize(GLFWwindow*,int* x,int* y){*x=1280;*y=720;}
void glfwGetCursorPos(GLFWwindow*,double* x,double* y){*x=0;*y=0;}
int glfwGetInputMode(GLFWwindow*,int){return mode;}
void glfwSetInputMode(GLFWwindow*,int,int m){mode=m;}
int glfwGetWindowAttrib(GLFWwindow*,int){return GLFW_TRUE;}
int glfwGetKey(GLFWwindow*,int){return GLFW_RELEASE;}
int glfwGetMouseButton(GLFWwindow*,int){return GLFW_RELEASE;}
}
int main(){
 LocalWallet wallet;
 Phase2::RoomPokerTables host;host.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
 GLFWwindow win;Caldera::Engine::Engine engine;
 unsigned opened=0,callbacks=0;
 for(unsigned peer=0;peer<2;++peer){
  CashierMenu menu(engine);
  auto state=[&]{return *host.cashierState(peer);};
  for(unsigned t=0;t<G::count(true,G::Cashier);++t){
   auto e=G::approach(true,G::Cashier,t,1.80f);
   auto target=G::bounds(true,G::Cashier,t).center;
   auto fwd=glm::normalize(target-e);
   auto site=A::reachable(true,e);auto aim=A::aim(true,e,fwd,e);
   Net::Pose pose{};pose.x=e.x;pose.z=e.z;pose.y=0;pose.scene=Net::PoseScene::Interior;pose.active=true;
   auto exchange=[&](CashierRequest r)->CashierBalances{
    ++callbacks;
    const auto s=peer?A::peerSite(true,pose):site;
    auto packet=CashierWire::decodeRequest(CashierWire::encodeRequest(r));assert(packet&&*packet==r);
    auto result=host.submitCashier(peer,*packet,A::permits(s,*packet));auto v=state();
    return {result,v.money,v.chips};
   };
   CashierMenu::TestInput input;
   auto tick=[&](bool open=false,bool reached=true,bool aimed=true){
    auto v=state();return menu.tick(&win,reached&&site.has_value(),aimed&&aim.has_value(),open,v.money,v.chips,wallet.cashierRules(),exchange,&input);
   };
   mode=GLFW_CURSOR_DISABLED;
   assert(!menu.active());auto before=state();
   assert(tick(true)&&menu.active()&&menu.selectedLots()==100&&state()==before);
   ++opened;tick();
   auto click=[&](unsigned id){
    auto rect=InventoryControlsLayout::fit(HudViewport(&win),CashierMenu::actionRect(id));
    input.x=rect.x+rect.w*.5;input.y=rect.y+rect.h*.5;input.pointerDown=true;
    tick();tick();input.pointerDown=false;tick();
   };
   click(CashierMenu::Buy);click(CashierMenu::Confirm);
   assert(state().money==before.money-100&&state().chips==before.chips+100);
   click(CashierMenu::Sell);click(CashierMenu::Confirm);
   assert(state().money==before.money&&state().chips==before.chips);
   input.escape=true;tick();assert(!menu.active());input.escape=false;tick();tick();
   assert(!menu.active()&&mode==GLFW_CURSOR_DISABLED);
   tick(true,false,true);assert(!menu.active());
   tick(true,true,false);assert(!menu.active());
  }
 }
 assert(opened==10&&callbacks==20);
 std::cout<<"Actual cashier E/menu path: all five positions for host and guest (10 opens), 20 exact confirm exchanges, no held-click double debit, wrong aim/unreachable/escape deny; captured cursor restored PASS\n";
}
