#define POKER3D_SCREEN_SPRITES 1
#include "PauseV010.h"
#include "TitleV010.h"
#include <cassert>
#include <initializer_list>
#include <iostream>
#include <type_traits>
int main() {
    using namespace Poker3D::PauseV010;
    using P=std::pair<int,int>;
    static_assert(std::is_constructible_v<View,Caldera::Engine::Engine&>);
    static_assert(order(true)==std::array<unsigned,4>{resume,invite,leave,Poker3D::PauseV010::exit});
    static_assert(order(false)==std::array<unsigned,4>{resume,leave,Poker3D::PauseV010::exit,noRow});
    assert(!Layout::make(0,1080,true).hit(0,0));
    const auto baseline=Layout::make(1920,1080,true);
    assert(baseline.panel.x==50.f && baseline.panel.y==217.f &&
           baseline.panel.w==504.f && baseline.panel.h==703.f);
    assert(baseline.notice.y==947.f && baseline.button[invite].y==586.f);
    const auto guest=Layout::make(1920,1080,false);
    assert(guest.panel.y==217.f && guest.panel.h==605.f && guest.button[leave].y==586.f);
    assert(guest.hit(302,619)==leave && baseline.hit(302,619)==invite);
    for(const auto [w,h]:{P{640,480},P{1280,720},P{1920,1080},P{3840,2160},P{720,1280},P{2560,1080}}) {
        const float titleScale=Poker3D::HudViewport::scale(w,h);
        const float titleX=(w-1920.f*titleScale)*.5f;
        const float titleY=(h-1080.f*titleScale)*.5f;
        for(unsigned row=0;row<4;++row) {
            const float x=titleX+370.f*titleScale;
            const float y=titleY+(407.f+94.f*row)*titleScale;
            assert(Poker3D::TitleV010::hit(row,w,h,x,y));
            assert(!Poker3D::TitleV010::hit(row,w,h,x,y+44.f*titleScale));
        }
        for(const bool host:{false,true}) {
            const auto l=Layout::make(w,h,host);
            assert(l.panel.x>=0.f && l.notice.y>=l.panel.y+l.panel.h);
            assert(l.notice.x+l.notice.w<=w && l.notice.y+l.notice.h<=h);
            assert(!l.hit(l.settings.x+l.settings.w*.5f,l.settings.y+l.settings.h*.5f));
            auto n=0u;
            for(const auto id:order(host)) {
                if(id==noRow) continue;
                const auto r=l.button[id];
                assert(r.x>=l.panel.x && r.x+r.w<=l.panel.x+l.panel.w);
                assert(r.y>=l.panel.y && r.y+r.h<=l.panel.y+l.panel.h);
                assert(l.hit(r.x+r.w*.5f,r.y+r.h*.5f)==id);
                assert(!l.hit(r.x+r.w*.5f,r.y+r.h+4*l.scale));
                ++n;
            }
            assert(n==(host?4u:3u));
            assert(!l.hit(l.notice.x+10,l.notice.y+10));
        }
    }
    std::cout<<"Pause v010 layout: host, guest, status, pointer and responsive bounds PASS.\n";
}
