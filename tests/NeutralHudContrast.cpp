// Headless texture-failure injection, using the installed retained HUD channels.
// No engine/window, textures, audio or gameplay are initialized.
#include <Caldera/Engine/ScreenSprites.h>
#include <cstdint>
#include <cstdlib>
#include <iostream>
inline constexpr unsigned INVALID_ID=~0u;
namespace Caldera::Engine {
class Engine {
    ScreenHud hud_;
    ScreenSprites sprites_;
public:
    bool neutral=true,inventory=true;
    unsigned addTexture(const std::string& name) {
        if(name=="hud-deco-atlas-v004.png"||name=="hud-deco-glyphs-v004.png")return INVALID_ID;
        if(name=="hud-neutral-atlas.png") return neutral?10:INVALID_ID;
        if(name=="hud-inventory-atlas.png") return inventory?20:INVALID_ID;
        return 30;
    }
    ScreenHud& screenHud() {return hud_;}
    ScreenSprites& screenSprites() {return sprites_;}
};
}
#include "../src/NeutralHud.h"
using namespace Poker3D;
using Caldera::Engine::HudAnchor;
using Caldera::Engine::HudSprite;
using T=NeutralHud::Tone;
static void check(bool ok,const char* label) {
    if(!ok) {std::cerr<<label<<"\n";std::exit(1);}
}
static std::vector<HudSprite> sprites(Caldera::Engine::Engine& e,int w,int h) {
    std::vector<HudSprite> out;
    e.screenSprites().submit(float(w),float(h),[&](const auto& s,float x,float y) {
        check(x>=0 && y>=0 && x+s.width<=w+.02f && y+s.height<=h+.02f,"clipped sprite");
        check(s.u0>=0 && s.v0>=0 && s.u1<=1 && s.v1<=1,"invalid UV");
        out.push_back(s);
    });
    check(out.size()<1024,"sprite budget");
    return out;
}
#ifdef POKER3D_SCREEN_SPRITES
static void label(const char* key,const char* text,T tone,bool inventory,int w,int h) {
    Caldera::Engine::Engine e;
    e.inventory=inventory;
    NeutralHud hud(e);
    hud.set(key,text,HudAnchor::Center,0,0,tone);
    hud.draw(w,h);
    auto out=sprites(e,w,h);
    const bool accent=tone==T::Emphasis || tone==T::Warning;
    const size_t backing=inventory?10:accent?2:1;
    size_t letters=0;
    for(char c:std::string(text)) if(c!=' ' && c!='\n') ++letters;
    check(out.size()==backing+letters,"exact backing/glyph budget");
    if(inventory) {
        check(out.front().textureId==20,"opaque inventory inset retained");
        const int cell=tone==T::Emphasis?2:tone==T::Warning?1:0;
        for(size_t i=1;i<backing;++i) {
            check(out[i].textureId==20,"panel before glyphs");
            check(out[i].u0>=cell*.1f && out[i].u1<=(cell+1)*.1f,"box-only accent");
        }
    } else if(accent) {
        check(out[1].u0<out[0].u0,"dark inner fallback panel");
        check(out[1].width<out[0].width && out[1].height<out[0].height,"fallback box border");
    }
    for(size_t i=backing;i<out.size();++i) {
        check(out[i].textureId==10,"neutral glyph texture");
        const float band=tone==T::Muted?.25f:0.f;
        check(out[i].v0>=band && out[i].v1<band+.25f,"light letters, no dark outlined glyph band");
    }
    hud.draw(w,h);
    auto retained=sprites(e,w,h);
    check(retained.size()==out.size(),"retained label duplicated");
    for(size_t i=0;i<out.size();++i)
        check(retained[i].u0==out[i].u0 && retained[i].v0==out[i].v0,"retained UV changed");
    hud.draw(w,h,false);
    check(sprites(e,w,h).empty(),"modal suppression");
    hud.draw(w,h);
    check(sprites(e,w,h).size()==out.size(),"modal restore");
    hud.set(key,text,HudAnchor::Center,0,0,T::Normal);
    hud.draw(w,h);
    check(sprites(e,w,h).size()==(inventory?10:1)+letters,"focus transition stale sprites");
    hud.remove(key);
    check(sprites(e,w,h).empty(),"remove cleanup");
}
static void coverage(bool inventory) {
    Caldera::Engine::Engine e;
    e.inventory=inventory;
    double now=0;
    NeutralHud hud(e,[&]{return now;});
    hud.setPassive("turn","YOUR TURN",HudAnchor::TopLeft,24,24,"hand1",true,T::Emphasis);
    hud.draw(1920,1080);
    const auto required=sprites(e,1920,1080).size();
    now=100;
    hud.draw(1920,1080);
    check(sprites(e,1920,1080).size()==required,"active turn faded");
    hud.setPassive("countdown","Bets close in 10s",HudAnchor::BottomLeft,24,-24,"round1",true,T::Warning);
    hud.draw(1920,1080);
    now=200;
    hud.setPassive("countdown","Bets close in 2s",HudAnchor::BottomLeft,24,-24,"round1",true,T::Warning);
    hud.draw(1920,1080);
    check(sprites(e,1920,1080).size()>required,"required countdown disappeared");
    hud.remove("countdown");
    hud.remove("turn");
    now=0;
    hud.setPassive("passive","A",HudAnchor::TopLeft,24,24,"round1",false,T::Emphasis);
    hud.draw(1920,1080);
    const auto full=sprites(e,1920,1080).size();
    now=4.5;
    hud.draw(1920,1080);
    const auto partial=sprites(e,1920,1080);
    check(partial.size()==full*2,"two-of-four coverage changed");
    for(const auto& s:partial) if(s.textureId==10 && s.width<20)
        check(s.v1<.25f,"partial coverage selected dark glyph band");
    now=6;
    hud.draw(1920,1080);
    check(sprites(e,1920,1080).empty(),"passive expiry");
}
#endif
static void textFallback(bool missingAtlas) {
    Caldera::Engine::Engine e;
    e.neutral=!missingAtlas;
    NeutralHud hud(e);
    hud.set("warning","YOUR TURN. RETURN TO YOUR SEAT.",HudAnchor::Center,0,0,T::Warning);
    hud.set("close","Close",HudAnchor::Center,0,50,T::Emphasis);
    hud.draw(1920,1080);
    std::vector<std::string> labels;
    e.screenHud().submit(1920,1080,[&](const auto& t){labels.emplace_back(t.text);});
    check(labels.size()==2 && labels[0]=="YOUR TURN. RETURN TO YOUR SEAT." && labels[1]=="Close",
          "fallback lost genuine warning/control label");
    check(sprites(e,1920,1080).empty(),"text fallback emitted sprites");
    hud.remove("warning");
    hud.set("close","",HudAnchor::Center,0,50);
    size_t n=0;
    e.screenHud().submit(1920,1080,[&](const auto&){++n;});
    check(n==0,"text fallback removal");
}
int main() {
#ifdef POKER3D_SCREEN_SPRITES
    for(bool inventory:{true,false}) {
        for(auto [w,h]:{std::pair{960,540},std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160}}) {
            label("inventory.title","Backpack",T::Emphasis,inventory,w,h);
            label("inventory.close","Close",T::Emphasis,inventory,w,h);
            label("inventory.tip","Rubber Duck",T::Emphasis,inventory,w,h);
            label("jukebox.title","Jukebox",T::Emphasis,inventory,w,h);
            label("jukebox.row.0","Stop playback",T::Emphasis,inventory,w,h);
            label("turn","YOUR TURN",T::Emphasis,inventory,w,h);
            label("away","YOUR TURN. RETURN TO YOUR SEAT.",T::Warning,inventory,w,h);
            label("countdown","Bets close in 2s",T::Warning,inventory,w,h);
            label("normal","C Call / F Fold",T::Normal,inventory,w,h);
            label("muted","Hold H: Your cards",T::Muted,inventory,w,h);
        }
        coverage(inventory);
    }
    textFallback(true);
#else
    textFallback(false);
    textFallback(true);
#endif
    std::cout<<"Neutral HUD contrast: inventory/jukebox/turn/countdown, retained/focus/modal, coverage/budget and fallbacks PASS\n";
}
