#include <Caldera/Engine/Caldera.h>
#include "../src/PokerTableHud.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main() {
    TableHudFade state;
    state.observe("hand1/flop/actor2",0);
    assert(state.coverage(4)==1);
    assert(state.coverage(4.5)==.5f);
    state.observe("hand1/flop/actor2",4.5);
    assert(state.coverage(5)==0); // per-frame refresh is not an event
    assert(state.coverage(100,true)==1);
    state.observe("hand2/flop/actor2",100);
    assert(state.coverage(100)==1); // identical text, different hand

    Caldera::Engine::Engine engine;
    double now=0;
    NeutralHud hud(engine,[&]{return now;});
    int width=1920,height=1080;
    auto count=[&] {
        hud.draw(width,height);
        unsigned n=0;
        engine.screenSprites().submit(float(width),float(height),[&](const auto& sprite,float x,float y){
            assert(x>=0 && y>=0 && x+sprite.width<=width+.01f && y+sprite.height<=height+.01f);
            ++n;
        });
        assert(n<1024);
        return n;
    };
    hud.set("wallet","Money 500",HudAnchor::TopRight,-24,24);
    const auto wallet=count();
    setPokerTableStatus(hud,"online",true,false,15,"Pre-flop Turn P2",false,"1");
    const auto revealed=count();
    assert(revealed>wallet);
    now=4.5;
    setPokerTableStatus(hud,"online",true,false,15,"Pre-flop Turn P2",false,"1");
    assert(count()>wallet); // partial coverage still submits
    for(const auto size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160}}) {
        width=size.first;height=size.second;
        assert(count()>wallet); // resize retains fade phase and bounded UV geometry
    }
    width=1920;height=1080;
    now=6;
    setPokerTableStatus(hud,"online",true,false,15,"Pre-flop Turn P2",false,"1");
    assert(count()==wallet); // adapter's identical refresh does not reveal
    setPokerTableStatus(hud,"online",true,false,15,"Pre-flop Turn P2",true,"1");
    assert(count()>wallet); // current actor's turn always readable, local or remote
    hud.set("online.actions","C Check / F Fold",HudAnchor::BottomLeft,24,-72);
    const auto required=count();
    now=100;
    assert(count()==required); // active controls unaffected
    hud.remove("online.actions");
    setPokerTableStatus(hud,"online",true,true,15,"P1 wins 15",false,"1");
    assert(count()>wallet);
    now=106;
    assert(count()==wallet); // results reveal then fade
    setPokerTableStatus(hud,"online",false,false,0,"");
    setPokerTableStatus(hud,"online",true,true,15,"P1 wins 15",false,"1");
    assert(count()>wallet); // stand clears fade history, reseat reveals
    setPokerTableStatus(hud,"online",false,false,0,"");
    assert(count()==wallet);
    // Roulette countdown text is deliberately excluded from its semantic token.
    hud.setPassive("roulette.status","Bets close in 10s",HudAnchor::TopLeft,22,22,"table0/round1/betting",true);
    now=200;
    hud.setPassive("roulette.status","Bets close in 2s",HudAnchor::TopLeft,22,22,"table0/round1/betting",true);
    assert(count()>wallet);
    hud.remove("roulette.status");
    hud.setPassive("roulette.status","Wheel spinning",HudAnchor::TopLeft,22,22,"table0/round1/spinning");
    now=206;
    hud.setPassive("roulette.status","Wheel spinning",HudAnchor::TopLeft,22,22,"table0/round1/spinning");
    assert(count()==wallet);
    hud.setPassive("roulette.status","Wheel spinning",HudAnchor::TopLeft,22,22,"table1/round1/spinning");
    assert(count()>wallet); // table switch is a semantic event
    now=212;
    hud.setPassive("roulette.status","Different timer text",HudAnchor::TopLeft,22,22,"table1/round1/spinning");
    assert(count()==wallet); // formatted text is not the reveal trigger
    hud.remove("roulette.status");
    setPokerTableStatus(hud,"holdem",true,false,15,"Pre-flop Turn P2",true,"3");
    hud.set("holdem.views","Hold H: Your cards",HudAnchor::BottomRight,-24,-24);
    assert(count()>wallet);
    clearPokerTableHud(hud,"holdem");
    assert(count()==wallet); // roulette early-render switch clears stale poker labels
    std::cout<<"Table HUD fade policy and actual HUD/poker adapter: PASS\n";
}
