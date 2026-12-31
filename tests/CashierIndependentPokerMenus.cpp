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
void glfwGetFramebufferSize(GLFWwindow*,int* x,int* y){*x=1525;*y=967;}
void glfwGetWindowSize(GLFWwindow*,int* x,int* y){*x=1525;*y=967;}
void glfwGetCursorPos(GLFWwindow*,double* x,double* y){*x=0;*y=0;}
int glfwGetInputMode(GLFWwindow*,int){return mode;}
void glfwSetInputMode(GLFWwindow*,int,int m){mode=m;}
int glfwGetWindowAttrib(GLFWwindow*,int){return GLFW_TRUE;}
int glfwGetKey(GLFWwindow*,int){return GLFW_RELEASE;}
int glfwGetMouseButton(GLFWwindow*,int){return GLFW_RELEASE;}
}
int main(){
 namespace Q=ServiceQueues;namespace C=CasinoInteriorStairs;
 using Room=Phase2::RoomPokerTables;using R=ExchangeResult;using D=ExchangeDirection;
 const std::array<bool,4> connected{true,true,true,true};
 const std::array<std::uint32_t,4> gens{1,1,1,1};
 const auto zero=Room::Clock::time_point{};
 GLFWwindow win;Caldera::Engine::Engine engine;LocalWallet wallet;
 unsigned opens=0,calls=0,denied=0,delayed=0;
 for(bool mixed:{false,true})for(unsigned peer:{0u,1u}){
  Room host(2);Room::SeatMap claims{};
  if(mixed){const PokerTableLayout layout{1,{-33.5f,0,-14.85f}};
   assert(host.enableMixed(layout)&&host.claimMixedNpc(MixedPoker::Identity::npc(101,1),2,layout.seat(2).anchor));
   claims[2]=Room::Seat{1,0};
  }else{claims[2]=Room::Seat{0,0};claims[3]=Room::Seat{0,1};}
  host.sync(connected,claims,gens);host.updateAutoStart(zero,44);
  assert(host.updateAutoStart(zero+std::chrono::seconds(15),44));
  assert(host.active(mixed?1:0)&&!host.activeTable(peer));
  CashierMenu menu(engine);
  auto state=[&]{return *host.cashierState(peer);};
  auto replica=state();
  std::optional<CashierWire::State> receipt;
  for(unsigned t=0;t<7;++t){
   bool reserve=t>=5;
   auto feet=reserve?Q::reserve.at(1.8f,0,A::reserveTellers[t-5]):Q::main.at(1.8f,0,Q::cashTellers[t]);
   auto e=feet+glm::vec3(0,C::eyeHeight,0);
   auto target=reserve?Q::reserve.at(Q::reserveFront,1.27f,A::reserveTellers[t-5]):Q::main.at(Q::mainFront,1.27f,Q::cashTellers[t]);
   auto fwd=glm::normalize(target-e);
   auto site=A::reachable(true,e), aim=A::aim(true,e,fwd,e);assert(site&&site==aim);
   Net::Pose pose{};pose.x=feet.x;pose.z=feet.z;pose.y=feet.y;pose.scene=Net::PoseScene::Interior;pose.active=true;
   bool deny=false;
   auto exchange=[&](CashierRequest r)->CashierBalances{
    ++calls;
    auto wire=A::toWire(r,reserve);assert(wire&&wire->lots==5000);
    auto actual=CashierWire::decodeRequest(CashierWire::encodeRequest(*wire));assert(actual&&*actual==*wire);
    const auto s=peer?A::peerSite(true,pose):site;
    auto result=host.submitCashier(peer,*actual,A::permits(s,*actual)&&!deny);
    auto v=state();assert(v.receipt.sequence==r.sequence);
    if(peer){
      receipt=CashierWire::decodeState(CashierWire::encodeState(v));assert(receipt&&receipt->recipient==peer);
      return {std::nullopt,replica.money,replica.chips}; // same as real guest callback, wait host
    }
    replica=v;return {result,v.money,v.chips};
   };
   CashierMenu::TestInput input;
   auto tick=[&](bool open=false,bool reached=true,bool aimed=true){
    return menu.tick(&win,reached&&site.has_value(),aimed&&aim.has_value(),open,replica.money,replica.chips,
      A::displayRules(wallet.cashierRules(),reserve),exchange,&input,false,reserve);
   };
   auto click=[&](unsigned id){
    auto rect=InventoryControlsLayout::fit(HudViewport(&win),CashierMenu::actionRect(id));
    input.x=rect.x+rect.w*.5;input.y=rect.y+rect.h*.5;input.pointerDown=true;
    tick();tick();input.pointerDown=false;tick();
   };
   auto ack=[&](R expected){
    if(peer){assert(menu.pending()&&receipt&&receipt->receipt.result==expected);
      menu.acceptReceipt(receipt->receipt.sequence+1,expected);assert(menu.pending());
      replica=*receipt;menu.acceptReceipt(receipt->receipt.sequence,expected);assert(!menu.pending());receipt.reset();++delayed;
    }else assert(!menu.pending()&&state().receipt.result==expected);
    tick();
   };
   mode=GLFW_CURSOR_DISABLED;
   assert(!menu.active());auto before=state();assert(before.money==5000&&before.chips==1000);
   assert(tick(true)&&menu.active()&&state()==before);++opens;tick();
   click(CashierMenu::Buy);click(CashierMenu::Max);
   assert(menu.selectedLots()==(reserve?50:5000)&&state()==before);
   // One genuine bad request: a guest's accepted host pose is still
   // outside while local camera is at teller; host must deny with no debit.
   if(peer)pose.scene=Net::PoseScene::Exterior;else deny=true;
   click(CashierMenu::Confirm);assert(state().money==5000&&state().chips==1000);
   ack(R::Unavailable);++denied;pose.scene=Net::PoseScene::Interior;deny=false;
   click(CashierMenu::Confirm);
   assert(state().money==0&&state().chips==6000);
   if(peer)assert(replica.money==5000&&replica.chips==1000);
   ack(R::Applied);
   click(CashierMenu::Sell);click(CashierMenu::Max);
   // Sell exactly 5000, not all 6000. Real typed input path.
   input.erase=true;tick();input.erase=false;tick();
   for(int d:{5,0,0,0}){input.digits[d]=true;tick();input.digits[d]=false;tick();}
   assert(menu.selectedLots()==(reserve?50:5000));
   click(CashierMenu::Confirm);
   assert(state().money==5000&&state().chips==1000);ack(R::Applied);
   input.escape=true;tick();assert(!menu.active());input.escape=false;tick();tick();
   assert(!menu.active()&&mode==GLFW_CURSOR_DISABLED);
  }
 }
 assert(opens==28&&calls==84&&denied==28&&delayed==42);
 std::cout<<"PASS actual 1525x967 modal: "<<opens<<" opens, "<<calls<<" confirmation callbacks, "<<denied<<" denied without debit, "<<delayed<<" delayed recipient receipts, all 5 Main +2 Reserve, exact 5000 buys/sells while unrelated human or mixed NPC+human poker active, release fence\n";
}
