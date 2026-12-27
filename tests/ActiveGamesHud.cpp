#include "../src/ActiveGamesHud.h"
#include "../src/TableHudFade.h"
#include <cassert>
#include <iostream>
using Poker3D::ActiveGamesHud;
int main() {
    ActiveGamesHud hud;
    using H=ActiveGamesHud;
    hud.live(H::Chess,4,"Your move when you return");
    hud.live(H::Roulette1,8,"Spinning (50 chips)");
    hud.live(H::Roulette2,0,"Spectator");
    assert(hud.text(H::Chess,2)=="Your move when you return");
    assert(hud.text(H::Roulette1,2)=="Spinning (50 chips)");
    assert(hud.text(H::Roulette2,2).empty());
    hud.finish(H::Roulette1,8,"100 chips returned",3);
    hud.finish(H::Roulette1,8,"Duplicate",7);
    hud.finish(H::Roulette1,7,"Late packet",9);
    hud.live(H::Roulette1,9,"Bet accepted (5 chips)");
    assert(hud.text(H::Roulette1,12.9)=="100 chips returned");
    assert(hud.display(H::Roulette1,12.9)=="Bet accepted (5 chips)\nLast: 100 chips returned");
    hud.live(H::Roulette1,8,"Stale");assert(hud.display(H::Roulette1,12.9).starts_with("Bet accepted"));
    assert(hud.text(H::Roulette1,13)=="Bet accepted (5 chips)");
    assert(hud.text(H::Chess,13)=="Your move when you return");
    hud.finish(H::Chess,4,"White wins",14);
    hud.live(H::Chess,0,{});
    assert(hud.text(H::Chess,23.9)=="White wins");
    assert(hud.text(H::Chess,24).empty());
    assert(hud.text(H::Roulette1,24)=="Bet accepted (5 chips)");
    Poker3D::TableHudFade fade;
    fade.observe("8",3);
    fade.observe("8",11);
    assert(fade.coverage(12,false,H::resultSeconds)==1.f);
    assert(fade.coverage(12.5,false,H::resultSeconds)==.5f);
    assert(fade.coverage(13,false,H::resultSeconds)==0.f);
    hud={};
    assert(hud.text(H::Roulette1,0).empty());
    std::cout<<"Active Games: concurrent away entries, duplicate/stale result fence, 10s result fade, surviving live entry PASS\n";
}
