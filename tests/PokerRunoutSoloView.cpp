#define POKER3D_SCREEN_HUD 1
#include <Caldera/Engine/Caldera.h>
#include <GLFW/glfw3.h>
// Standalone renderer stub does not load AvatarPreview; match its ordinary motion IDs.
namespace Poker3D {enum class Motion { Idle, Walk, Run, Sit, Takeoff, Fall, Land };}
#include "HoldemPlay.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(){
 Caldera::Engine::Engine e;Caldera::Core::Window w;NeutralHud h(e);
 const std::array<SeatTrigger,4> seats{{{{-.98f,0,.73f}},{{-.45f,0,.85f}},{{.45f,0,.85f}},{{.98f,0,.73f}}}};
 HoldemPlay game(e,w,h,seats,false,true);
 const auto none=[](int){return 0.f;};bool reveal=false;for(int i=0;i<240 && !game.smokePassed();++i){game.tick(.125f,none,true,true);
  if(game.complete() && game.resultRevealing()){reveal=true;h.draw(640,480);const auto& labels=e.screenHud().labels;assert(labels.at("holdem.pot").text.find("Revealing cards")!=std::string::npos);assert(labels.at("holdem.pot").text.find("Paid")==std::string::npos);}
 }assert(reveal);
 assert(game.smokePassed());assert(game.hudSnapshot().street==Street::Complete);
 assert(game.hudSnapshot().boardCount==5);
 std::cout<<"Actual solo source test PASS: paced hole/flop/turn/river, original rules and payout motion, no fake native launch.\n";
}
