#include <Caldera/Engine/Caldera.h>
#include "../src/RouletteHud.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main() {
    Caldera::Engine::Engine engine;
    double now=0;
    NeutralHud hud(engine,[&]{return now;});
    auto update=[&](bool menu,bool wheel,bool inventory,bool result,bool online,bool required) {
        RouletteHud::update(hud,result?"Returned 36 chips / +1 tickets / N: Next":"Bets close: 15s",
            "...",123,"same-event",required,menu,wheel,inventory,result,online,10000,"Straight 00: 10000 chips");
    };
    auto count=[&](int w,int h) {
        hud.draw(w,h);
        unsigned n=0;
        engine.screenSprites().submit(float(w),float(h),[&](const auto& s,float x,float y) {
            assert(x>=0 && y>=0 && x+s.width<=w+.01f && y+s.height<=h+.01f);
            assert(s.u0>=0 && s.v0>=0 && s.u1<=1 && s.v1<=1);
            ++n;
        });
        assert(n<1024);
        return n;
    };
    for(auto [w,h]:{std::pair{640,480},std::pair{1280,720},std::pair{1320,850},
                    std::pair{1920,1080},std::pair{3840,2160},std::pair{720,1280}}) {
        update(true,false,false,false,false,true);
        const auto betting=count(w,h);
        assert(betting>150 && count(w,h)==betting);
        // I: Inventory remains in the unchanged persistent inventory hotbar.
        // A fifth roulette betting cell would duplicate it.
        assert(!engine.screenSprites().remove("roulette.control.4.styled.0"));
        update(true,false,true,false,false,true);
        assert(count(w,h)<betting); // inventory owns the one inventory prompt
        update(true,true,false,false,false,true);
        assert(count(w,h)<betting);
        assert(!engine.screenSprites().remove("roulette.control.1.styled.0"));
        update(false,false,false,true,false,false);
        const auto local=count(w,h);
        update(false,false,false,true,true,false);
        assert(count(w,h)<local); // no online next-round action
        update(false,true,false,false,false,false);
        count(w,h);
        RouletteHud::clear(hud);
        assert(count(w,h)==0);
    }
    now=0;
    update(true,false,false,false,false,false);
    const auto full=count(1920,1080);
    now=6;
    const auto expired=count(1920,1080);
    assert(expired>100 && expired<full); // controls never fade with passive badges
    update(true,false,false,false,false,true);
    assert(count(1920,1080)==full);
    // A result's passive status can expire; its existing N action must not.
    update(true,false,false,true,false,false);
    count(1920,1080);
    now=12;
    count(1920,1080);
    assert(engine.screenSprites().remove("roulette.control.4.styled.0"));
    update(true,true,false,true,false,false);
    count(1920,1080);
    assert(engine.screenSprites().remove("roulette.control.1.styled.0"));
    update(true,true,false,true,true,false);
    count(1920,1080);
    assert(!engine.screenSprites().remove("roulette.control.1.styled.0"));
    hud.draw(1920,1080,false);
    unsigned hidden=0;
    engine.screenSprites().submit(1920,1080,[&](const auto&,float,float){++hidden;});
    assert(hidden==0);
    RouletteHud::clear(hud);
    assert(count(1920,1080)==0);
    std::cout<<"PASS roulette boxes: real adapter, atlas/UV/bounds, resize/portrait, retained budget, controls, modal, online/result, fade/reveal, teardown\n";
}
