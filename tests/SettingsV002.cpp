#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PokerMenus.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::SettingsV002;
static bool visible(Caldera::Engine::Engine& e){
    for(const auto& [k,s]:e.screenSprites().sprites)if(k.starts_with("zz.settings.v002."))return true;
    return false;
}
static void bounds(Caldera::Engine::Engine& e,int w,int h) {
    for(const auto& [k,s]:e.screenSprites().sprites)if(k.starts_with("zz.settings.v002.")){
        assert(s.w>0&&s.h>0&&std::isfinite(s.x)&&std::isfinite(s.y));
        assert(s.x>=0&&s.y>=0&&s.x+s.w<=w+.01f&&s.y+s.h<=h+.01f);
    }
}
static Rect at(GLFWwindow& w,Focus focus){return Layout::make(w.w,w.h).fit(Layout::bounds(focus));}
int main(){
    Model m;m.open({{75,true,"First"},{55,false,"Second"}});
    assert(!m.dirty()&&m.gain().volume==75&&m.gain().muted);
    m.select(Focus::Next);m.focusOnly(Focus::Volume);m.sliderArrow(1);
    assert(m.draft()[1].volume==60&&m.draft()[0].volume==75&&m.dirty());
    assert(m.back()==Result::None&&m.modal());
    assert(m.select(Focus::Volume)==Result::None&&m.draft()[1].volume==60);
    assert(m.back()==Result::None&&!m.modal());
    assert(m.select(Focus::Apply)==Result::Apply&&!m.dirty());
    m.select(Focus::Reset);assert(m.draft()==Snapshot({{100,false,"First"},{100,false,"Second"}})&&m.dirty());
    m.back();assert(m.select(Focus::Discard)==Result::Back&&m.draft()[1].volume==60&&!m.dirty());

    Snapshot stations(16);for(unsigned i=0;i<stations.size();++i)stations[i].name=std::to_string(i);m.open(stations);m.select(Focus::Previous);assert(m.station()==15);m.select(Focus::Next);assert(m.station()==0);m.open({{100,false,"Only"}});assert(!m.enabled(Focus::Next)&&m.count()==1);
    Caldera::Engine::Engine engine; PokerMenus menus(engine); GLFWwindow win;
    const Snapshot initial{{100,false,"First"},{100,false,"Second"}};Snapshot real=initial;unsigned applyCount=0;menus.bindSettings([&]{return real;},[&](auto draft){real=draft;++applyCount;});
    auto tick=[&](bool steam=true,bool pending=false){return menus.tick(&win,steam,pending).action;};
    auto tap=[&](int k,bool steam=true){win.key[k]=1;auto a=tick(steam);win.key[k]=0;tick(steam);return a;};
    auto click=[&](Rect r){win.x=(r.x+r.w*.5f)*win.lw/win.w;win.y=(r.y+r.h*.5f)*win.lh/win.h;win.mouse=1;auto a=tick();win.mouse=0;tick();return a;};
    auto clickFocus=[&](Focus f){return click(at(win,f));};
    menus.openTitle();tick();tap(GLFW_KEY_DOWN);tap(GLFW_KEY_DOWN);tap(GLFW_KEY_ENTER);
    assert(visible(engine)&&menus.active()&&applyCount==0);
    assert(clickFocus(Focus::Volume)==MenuAction::None);
    clickFocus(Focus::Mute);clickFocus(Focus::Next);clickFocus(Focus::Volume);
    assert(real==initial&&applyCount==0);
    clickFocus(Focus::Apply);assert(applyCount==1&&real[0].muted&&real[0].volume<100&&real[1].volume<100&&!real[1].muted);
    auto saved=real;
    clickFocus(Focus::Reset);assert(real==saved);
    clickFocus(Focus::Back);assert(visible(engine));
    clickFocus(Focus::Cancel);assert(visible(engine)&&real==saved);
    clickFocus(Focus::Back);clickFocus(Focus::Discard);assert(!visible(engine)&&menus.active()&&real==saved);
    tap(GLFW_KEY_ENTER);assert(visible(engine));
    // Test viewport-dependent hit geometry and draw bounds across supported sizes.
    for(const auto [w,h]:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160},std::pair{720,1280},std::pair{2560,1080}}){
        win.w=w;win.h=h;win.lw=w;win.lh=h;tick();
        for(auto cat:{Focus::Display,Focus::Audio,Focus::Controls,Focus::Accessibility}) {
            clickFocus(cat);bounds(engine,w,h);
            assert(visible(engine));
        }
        clickFocus(Focus::Audio);clickFocus(Focus::Back);assert(!visible(engine));tap(GLFW_KEY_ENTER);assert(visible(engine));
    }
    tap(GLFW_KEY_ESCAPE);assert(!visible(engine)&&menus.active());assert(tap(GLFW_KEY_ESCAPE)==MenuAction::None); // Preserve Jake title Escape behavior.
    menus.openPause(false);tick();tap(GLFW_KEY_DOWN);tap(GLFW_KEY_ENTER);assert(visible(engine));
    tap(GLFW_KEY_ESCAPE);assert(!visible(engine)&&menus.active());assert(tap(GLFW_KEY_ESCAPE)==MenuAction::Resume);
    menus.openPause(true);tick();tap(GLFW_KEY_DOWN);tap(GLFW_KEY_ENTER);assert(visible(engine));tap(GLFW_KEY_ESCAPE);
    tap(GLFW_KEY_DOWN);assert(tap(GLFW_KEY_ENTER)==MenuAction::Invite);
    menus.openTitle();tick(false);tap(GLFW_KEY_ENTER,false);assert(visible(engine));tap(GLFW_KEY_ESCAPE,false);
    menus.close();assert(!visible(engine));
    // Missing exact skin or unbound adapter keeps Settings disabled.
    Caldera::Engine::Engine missing;missing.missing=DecoHudArt::atlas;PokerMenus blocked(missing);
    blocked.bindSettings([&]{return real;},[&](auto){++applyCount;});
    blocked.openTitle();blocked.tick(&win,false);
    win.key[GLFW_KEY_ENTER]=1;assert(blocked.tick(&win,false).action==MenuAction::Exit);win.key[GLFW_KEY_ENTER]=0;
    assert(!visible(missing));
    assert(applyCount==1);
    std::cout<<"PASS actual Settings state + PokerMenus routing, 6 viewports x4 pages, local gain staging, title/pause disabled/fallback and modal routing; rendered with test-only CPU stub, no native SDK.\n";
}
