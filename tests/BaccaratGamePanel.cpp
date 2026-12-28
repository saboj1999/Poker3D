// Actual BaccaratGame panel and pointer logic in existing lightweight SDK adapter.
// The fixture submits real source sprites, not a native renderer.
#include <Caldera/Engine/Caldera.h>
#include "NeutralHud.h"
#include "BaccaratGame.h"
#include <cassert>
#include <iostream>
#include <cmath>
using namespace Poker3D;
struct GLFWwindow {};
namespace {int w=1920,h=1080,lw=1920,lh=1080,button=GLFW_RELEASE,key=0;double mx=0,my=0;}
extern "C" {
void glfwGetFramebufferSize(GLFWwindow*,int*a,int*b){*a=w;*b=h;}
void glfwGetWindowSize(GLFWwindow*,int*a,int*b){*a=lw;*b=lh;}
void glfwGetCursorPos(GLFWwindow*,double*a,double*b){*a=mx;*b=my;}
int glfwGetMouseButton(GLFWwindow*,int){return button;}
int glfwGetKey(GLFWwindow*,int k){return k==key?GLFW_PRESS:GLFW_RELEASE;}
}
struct Camera {glm::vec3 position{},forward{},right{},up{};float yaw{},pitch{},fov{};};
int main(){
 namespace P=BaccaratPresentation;namespace V=PlayView;
 unsigned rendered=0,picked=0;
 for(auto sz:{std::pair{1920,1080},std::pair{1280,720},std::pair{1440,1080},std::pair{960,960},std::pair{720,1280},std::pair{640,480}})
 for(int seat=0;seat<4;++seat){
  w=sz.first;h=sz.second;lw=w/2;lh=h/2;
  GLFWwindow window;Caldera::Engine::Engine engine;NeutralHud hud(engine);
  // Smoke flag fixes only the test timeline and shoe; panel paths unchanged.
  BaccaratGame game(engine,hud,{},true,CardDecks::Deck::Legacy);
  int cash=1000;auto wallet=[&](std::int64_t v){cash+=int(v);return cash>=0;};
  Camera cam;cam.fov=game.focus(cam,float(w)/h);game.enter(seat,&window,0);cam.fov=game.focus(cam,float(w)/h);
  auto panel=[&](){assert(!game.panel(&window,cam,0,cash,wallet,{},true,true,true));++rendered;
    for(const auto&[name,s]:engine.screenSprites().sprites){assert(s.x>=-.05&&s.y>=-.05&&s.x+s.w<=w+.05&&s.y+s.h<=h+.05);}};
  panel();key=GLFW_KEY_RIGHT;panel();key=0;panel(); // 40
  for(unsigned i=0;i<3;++i){
    const auto p=P::bets[seat][i];const auto ndc=V::project(V::basis(cam),p,cam.fov,float(w)/h);
    mx=(ndc.x+1)*lw*.5;my=(1-ndc.y)*lh*.5;
    button=GLFW_PRESS;panel();button=GLFW_RELEASE;panel();
    assert(game.table().stakes()[i]==40);++picked;
  }
  assert(cash==880);
  // Suspended pointer cannot generate a synthetic click on release.
  button=GLFW_PRESS;game.suspendPanel(&window);button=GLFW_RELEASE;panel();assert(cash==880);
  game.leave(&window);
 }
 // A status received before the current frame's visual update must not
 // expose the result based on a settled, empty previous visual.
 {struct Row{unsigned size{};std::array<std::uint8_t,3> value{};};
  struct State{std::uint64_t round=1,revision=1;std::array<Row,2> baccarat{};std::array<unsigned,3> ownStakes{},ownReturns{};};
  Caldera::Engine::Engine e;NeutralHud hud(e);BaccaratGame v(e,hud,{},true);
  State s;v.observeOnlineCards(s,false,1);assert(v.cardsReady()&&!v.onlineResultReady(1));
  s.revision++;s.baccarat={Row{3,{1,2,3}},Row{3,{4,5,6}}};v.observeOnlineCards(s,true,1);assert(!v.onlineResultReady(1));
  for(unsigned i=0;i<80;++i)v.tickCards(.05f);
  assert(v.onlineResultReady(1)&&!v.onlineResultReady(2));
  v.clearCards();assert(!v.onlineResultReady(1));
 }
 std::cout<<rendered<<" actual source panel draws, "<<picked<<" physical click wager picks through real adapter and HiDPI, focus and held release fixtures PASS\n";
}
