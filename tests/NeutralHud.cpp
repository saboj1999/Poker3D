#include "../src/NeutralHud.h"
#include <cstdlib>
#include <iostream>
using namespace Poker3D;
using Caldera::Engine::HudAnchor;
using Caldera::Engine::HudSprite;
static void check(bool ok,const char* label) {
    if(!ok) { std::cerr<<label<<"\n"; std::exit(1); }
}
int main() {
    Caldera::Engine::Engine engine;
    NeutralHud h(engine);
    using T=NeutralHud::Tone;
    auto draw=[&](int w,int k,bool shown=true) {
        size_t count=0;
        h.draw(w,k,shown);
        engine.screenSprites().submit(static_cast<float>(w),static_cast<float>(k),[&](const HudSprite& sprite,float x,float y) {
            check(x>=0 && y>=0 && x+sprite.width<=w && y+sprite.height<=k,"sprite clipped");
            ++count;
        });
        return count;
    };
    h.set("turn","YOUR TURN",HudAnchor::Center,0,-400,T::Emphasis);
    h.set("pot","POT: 120",HudAnchor::TopLeft,24,24);
    h.set("status","TURN  P1 (YOU)",HudAnchor::TopLeft,24,62,T::Muted);
    h.set("money","MONEY: $5000",HudAnchor::TopRight,-24,106);
    h.set("chips","CHIPS: 965",HudAnchor::TopRight,-24,144);
    h.set("actions","C CALL 120   F FOLD   R RAISE TO 255\nUP/DOWN: AMOUNT   A ALL-IN",HudAnchor::BottomLeft,24,-64);
    h.set("views","HOLD H: YOUR CARDS   HOLD K: COMMUNITY CARDS",HudAnchor::BottomRight,-24,-24,T::Muted);
    h.set("warning","WAITING FOR A SEAT...",HudAnchor::BottomLeft,24,-24);
    for(auto [w,k]: {std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160}}) {
        const auto count=draw(w,k);
        check(count>90 && count<1024,"sprite budget or empty draw");
        check(draw(w,k)==count,"stable retained draw");
        check(draw(w,k,false)==0,"modal HUD suppressed");
        check(draw(w,k)==count,"modal HUD restored");
        const auto actions=HudStyleLayout::box("C CALL 120   F FOLD   R RAISE TO 255\nUP/DOWN: AMOUNT   A ALL-IN",HudAnchor::BottomLeft,24,-64,w,k);
        const auto views=HudStyleLayout::box("HOLD H: YOUR CARDS   HOLD K: COMMUNITY CARDS",HudAnchor::BottomRight,-24,-24,w,k);
        check(actions.y+actions.h<views.y && actions.x+actions.w<=w/2 && views.x>=w/2,"action/card zones overlap");
    }
    const auto before=draw(1920,1080);
    h.remove("actions");
    h.set("views","",HudAnchor::BottomRight,-24,-24);
    h.set("turn","YOUR TURN. RETURN TO YOUR SEAT.",HudAnchor::Center,0,-410,T::Warning);
    check(draw(1920,1080)<before,"away state removed actions/views");
    std::cout<<"Neutral HUD 720p, 1080p, 2160p: layout, clipping, modal and away states passed.\n";
}
