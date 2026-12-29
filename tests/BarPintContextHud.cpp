#include "BarPintHud.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::BarPint;
struct Hint{const char* key;const char* text;float y;HudAnchor anchor=HudAnchor::Center;};
constexpr std::array hints{
 Hint{"casino.door","E: Outside",100},Hint{"craps.prompt","E: Play Bubble Craps | Rules at table",130},
 Hint{"pinball.prompt","E: Play Midnight Express (free)",130},Hint{"slots.prompt","E: Play slots",130},
 Hint{"chess.prompt","E: Chess (White)",142},Hint{"casino.cards.prompt","E: Blackjack",125},
 Hint{"roulette.enter","E: Sit at roulette 1",112},Hint{"baccarat.prompt","E: Sit at baccarat",58},
 Hint{"blackjack.prompt","E: Blackjack",55},Hint{"room.cashier","E: Cashier",-105,HudAnchor::BottomLeft},
 Hint{"room.prize","E: Prize booth",-105,HudAnchor::BottomLeft},Hint{"room.jukebox","E: Jukebox / Lobby",-105,HudAnchor::BottomLeft},
 Hint{"recovery.hint","E: BROKE? LOST?",-145,HudAnchor::BottomLeft},Hint{"inventory.pickup","E: Pick up bouncy_ball",75},
 Hint{"room.cat-pet","E: Pet Gunther",55}};
int main(int argc,char** argv){Caldera::Engine::Engine e;NeutralHud hud(e);unsigned passive=0,active=0,restored=0,nonaction=0;
 auto shown=[&](std::string_view k){for(const auto& [key,s]:e.s.sprites)if(key.starts_with(k)&&key.size()>k.size()&&key[k.size()]=='.')return true;return false;};
 for(auto dims:{std::pair{320,240},std::pair{640,480},std::pair{800,600},std::pair{1280,720},std::pair{1920,1080},std::pair{2560,1080},std::pair{720,1280},std::pair{1292,515}}){
  GLFWwindow win{dims.first,dims.second};HudViewport vp(&win);auto draw=[&]{hud.draw(vp.width,vp.height,true);};
  auto report=[&](const char* stage,std::string_view key){if(argc<2||dims!=std::pair{1280,720})return;float l=1e9f,t=1e9f,r=-1e9f,b=-1e9f;for(auto&[k,v]:e.s.sprites)if(k.starts_with(key)&&k.size()>key.size()&&k[key.size()]=='.'){l=std::min(l,v.x);t=std::min(t,v.y);r=std::max(r,v.x+v.w);b=std::max(b,v.y+v.h);}std::cout<<stage<<" "<<key<<" "<<l<<" "<<t<<" "<<r<<" "<<b<<"\n";};
  for(auto h:hints){
   for(auto pint:{"Empty pint   |   WH IPA tap or return","F  Drink   |   Return at counter"}){
    drawPrompt(hud,pint,vp);draw();assert(shown("bar.pint"));if(std::string_view(h.key)=="pinball.prompt"&&std::string_view(pint).starts_with("Empty"))report("carry","bar.pint");
    // Later eligible E hint is published only after the pint label, as in main.
    hud.set(h.key,h.text,h.anchor,0,h.y);draw();assert(shown(h.key)&&!shown("bar.pint"));++passive;if(std::string_view(h.key)=="pinball.prompt"&&std::string_view(pint).starts_with("Empty"))report("near-pinball",h.key);
    hud.remove(h.key);draw();assert(!shown(h.key)&&shown("bar.pint"));++restored;if(std::string_view(h.key)=="pinball.prompt"&&std::string_view(pint).starts_with("Empty"))report("restored","bar.pint");
    // Same action hint on the preceding frame: a fresh pint E target wins.
    hud.set(h.key,h.text,h.anchor,0,h.y);draw();assert(shown(h.key));
    for(auto action:{"E  Pick up pint","E  Fill at WH IPA","E  Return pint","F  Drink   |   Return at counter"}){
     drawPrompt(hud,action,vp,true);draw();assert(!shown(h.key)&&shown("bar.pint"));++active;
    }
    // Removing pint restores other prompt in same frame without a set() rerun.
    drawPrompt(hud,"",vp);draw();assert(shown(h.key)&&!shown("bar.pint"));++restored;
    hud.remove(h.key);draw();assert(!shown(h.key));
   }
  }
  // Non-action status and arbitrary unrelated E text never cause deferral.
  drawPrompt(hud,"Empty pint   |   WH IPA tap or return",vp);hud.set("inventory.pickup","Picked up",HudAnchor::Center,0,75);draw();assert(shown("bar.pint")&&shown("inventory.pickup"));++nonaction;
  hud.remove("inventory.pickup");hud.set("other.label","E: unrelated",HudAnchor::TopLeft,0,15);draw();assert(shown("bar.pint")&&shown("other.label"));++nonaction;
  hud.remove("other.label");drawPrompt(hud,"",vp);draw();assert(e.s.sprites.empty());
 }
 std::cout<<passive<<" passive carry deferrals, "<<active<<" pint E priority states, "<<restored<<" immediate restorations, "<<nonaction<<" unrelated/non-action preservation cases, zero concurrent actionable overlap PASS\n";
}
