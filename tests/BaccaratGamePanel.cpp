// Actual BaccaratGame panel and pointer logic in existing lightweight SDK adapter.
// The fixture submits real source sprites, not a native renderer.
#include <Caldera/Engine/Caldera.h>
#include "NeutralHud.h"
#include "BaccaratGame.h"
#include "GameplayReleaseFence.h"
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
  // Exact main caller contract: every blocked frame suspends raw GLFW
  // panel. A real focused neutral sample re-arms the first fresh action.
  GameplayReleaseFence gate;
  auto guarded=[&](bool focus,bool pause){
    const bool ready=gate.sample(true,focus,pause,[&]{
      return key==0&&button==GLFW_RELEASE;
    });
    if(ready)panel();
    else game.suspendPanel(&window,gate.rearmed()&&focus&&!pause);
  };
  int before=cash;
  key=0;button=GLFW_RELEASE;guarded(true,false);
  // Focus loss while 1 held, synthetic all-up while unfocused, then
  // regain still holding 1. Neither that key nor mouse may debit.
  key=GLFW_KEY_1;guarded(false,false);
  key=0;guarded(false,false);
  key=GLFW_KEY_1;button=GLFW_PRESS;guarded(true,false);
  key=0;button=GLFW_PRESS;guarded(true,false);
  assert(cash==before);
  button=GLFW_RELEASE;guarded(true,false);assert(cash==before);
  key=GLFW_KEY_1;guarded(true,false);assert(cash==before-40);
  key=0;guarded(true,false);before=cash;
  // Resume with mouse held on actual projected bet; release is not click.
  button=GLFW_PRESS;guarded(true,true);guarded(true,false);
  button=GLFW_RELEASE;guarded(true,false);assert(cash==before);
  button=GLFW_PRESS;guarded(true,false);button=GLFW_RELEASE;guarded(true,false);
  assert(cash==before-40);
  game.leave(&window);
 }
 // A status received before the current frame's visual update must not
 // expose the result based on a settled, empty previous visual.
 {struct Row{unsigned size{};std::array<std::uint8_t,3> value{};};
  struct State{std::uint64_t round=1,revision=1;std::array<Row,2> baccarat{};std::array<unsigned,3> ownStakes{},ownReturns{};};
  Caldera::Engine::Engine e;NeutralHud hud(e);BaccaratGame v(e,hud,{},true);
  State s;v.observeOnlineCards(s,false,1);assert(v.cardsReady()&&!v.onlineResultReady(1));
  s.revision++; s.ownStakes[1]=40; v.observeOnlineCards(s,false,1);
  for(unsigned i=0;i<15;++i)v.tickCards(.05f);
  constexpr unsigned bankerSlot=2*Baccarat::ChipMotion::stackCapacity;
  const auto held=v.chipSample(bankerSlot);
  assert(held.visible);
  s.revision++;s.baccarat={Row{3,{1,2,3}},Row{3,{4,5,6}}};s.ownReturns[1]=78;
  v.observeOnlineCards(s,true,1);assert(!v.onlineResultReady(1));
  const auto settled=s;
  for(unsigned i=0;i<72;++i){
    if(i==12) v.observeOnlineCards(s,true,-1); // repeated while standing
    if(i==24){++s.revision;v.observeOnlineCards(s,true,1);}
    if(i==48){auto stale=settled;--stale.revision;v.observeOnlineCards(stale,false,1);}
    v.tickCards(.05f);
    assert(!v.onlineResultReady(1));
    assert(v.chipSample(bankerSlot).visible&&v.chipSample(bankerSlot).pose==held.pose);
  }
  for(unsigned i=0;i<8;++i)v.tickCards(.05f);
  assert(v.onlineResultReady(1)&&!v.onlineResultReady(2));
  for(unsigned i=0;i<32;++i)v.tickCards(.05f);
  assert(!v.chipSample(bankerSlot).visible);
  ++s.revision;v.observeOnlineCards(s,true,1);v.tickCards(.05f);
  assert(!v.chipSample(bankerSlot).visible); // no duplicate return
  s.round++;s.revision++;s.ownReturns={};s.baccarat={};
  v.observeOnlineCards(s,false,2);for(unsigned i=0;i<15;++i)v.tickCards(.05f);
  assert(v.chipSample(bankerSlot).visible&&!v.onlineResultReady(2));
  s.revision++;s.baccarat={Row{3,{1,2,3}},Row{3,{4,5,6}}};
  v.observeOnlineCards(s,true,2);v.tickCards(.05f);
  assert(v.chipSample(bankerSlot).visible);
  // A skipped animation cannot leak a prior payout into a later round.
  s.round++;s.revision++;s.ownStakes={};s.baccarat={};v.observeOnlineCards(s,false,2);
  assert(!v.chipSample(bankerSlot).visible&&!v.onlineResultReady(3));
  v.clearCards();assert(!v.onlineResultReady(1));
 }
 {
  // Real solo authority settles immediately, while exactly one visible payout
  // remains on the felt until the card animation completes.
  Caldera::Engine::Engine e;NeutralHud hud(e);BaccaratGame game(e,hud,{},true);
  GLFWwindow window;Camera cam;int cash=1000,credits=0;
  auto wallet=[&](std::int64_t delta){cash+=int(delta);if(delta>0)++credits;return true;};
  game.enter(0,&window,0);cam.fov=game.focus(cam,float(w)/h);
  Baccarat::Shoe shoe(0xBACCAu);const auto winner=shoe.next().winner;
  const auto choice=Baccarat::idx(winner);
  assert(!game.panel(&window,cam,0,cash,wallet,choice,true,true,true));
  assert(cash==980);for(unsigned i=0;i<15;++i)game.tickCards(.05f);
  const auto slot=choice*Baccarat::ChipMotion::stackCapacity;
  const auto held=game.chipSample(slot);assert(held.visible);
  game.advance(15000,wallet);assert(game.table().paid()&&credits==1&&cash==980+game.table().returned());
  assert(game.resultPresentationPending());
  for(unsigned i=0;i<45;++i){
    if(i==10)game.leave(&window);
    if(i==20)game.enter(1,&window,16000);
    game.advance(15000+i*50,wallet);game.tickCards(.05f);
    assert(game.resultPresentationPending()&&game.chipSample(slot).visible&&game.chipSample(slot).pose==held.pose);
  }
  for(unsigned i=0;i<40;++i)game.tickCards(.05f);
  assert(!game.resultPresentationPending());
  for(unsigned i=0;i<32;++i)game.tickCards(.05f);
  assert(!game.chipSample(slot).visible&&credits==1);
  game.advance(27000,wallet);assert(!game.table().open()&&credits==1);
  // The first settled visual sample starts the full current readable dwell.
  game.advance(27000+CasualTiming::readableResultMs-1,wallet);assert(!game.table().open()&&credits==1);
  game.advance(27000+CasualTiming::readableResultMs,wallet);assert(game.table().open()&&credits==1);

 }
 std::cout<<rendered<<" actual source panel draws, "<<picked<<" physical click wager picks through real adapter and HiDPI, focus and held release fixtures PASS\n";
}
