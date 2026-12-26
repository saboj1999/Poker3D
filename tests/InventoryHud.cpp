#include <Caldera/Engine/Caldera.h>
#include "../src/PlayerVitalsHud.h"
#include "../src/PokerTableHud.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main() {
    Caldera::Engine::Engine engine;
    double now=0;
    NeutralHud hud(engine,[&]{return now;});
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
    hud.set("single","A",HudAnchor::TopLeft,24,24);
    for(auto [w,h]:{std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160}}) {
        assert(count(w,h)==11); // opaque inset, nine actual patches + one glyph
        assert(count(w,h)==11); // retained, no duplicates
        hud.draw(w,h,false);
        unsigned hidden=0;
        engine.screenSprites().submit(float(w),float(h),[&](const auto&,float,float){++hidden;});
        assert(hidden==0);
    }
    hud.remove("single");
    hud.setPassive("passive","A",HudAnchor::TopLeft,24,24,"round1");
    assert(count(1920,1080)==11);
    now=4.5;
    assert(count(1920,1080)==22); // same inherited two-of-four coverage per patch
    now=6;
    assert(count(1920,1080)==0);
    hud.setPassive("passive","A",HudAnchor::TopLeft,24,24,"round1",true);
    assert(count(1920,1080)==11);
    hud.remove("passive");
    PlayerVitals vitals;
    PlayerVitalsHud vh(engine);
    for(auto [w,h]:{std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160}}) {
        vh.draw(w,h,vitals,true);
        unsigned n=0;
        engine.screenSprites().submit(float(w),float(h),[&](const auto& s,float x,float y) {
            assert(x>=0 && y>=0 && x+s.width<=w+.01f && y+s.height<=h+.01f);
            ++n;
        });
        assert(n>=30 && n<64);
    }
    vh.clear();
    assert(count(1920,1080)==0);
    std::cout<<"Inventory HUD: nine-slice, UV/bounds, retained/modal cleanup, resize, budget, fade and vitals PASS\n";
}
