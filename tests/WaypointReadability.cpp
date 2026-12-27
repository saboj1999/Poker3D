#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "NeutralHud.h"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
using namespace Poker3D;
int main(int argc,char** argv){
    Caldera::Engine::Engine e;NeutralHud hud(e);
    const auto dump=argc>1;
    auto glyph=e.textures.at(DecoHudArt::glyphAtlas);
    auto label=[&](std::string text,float x,float y,float scale,unsigned coverage,int w,int h){
        hud.setWaypoint("way.fixture",text,{x,y,scale,coverage},NeutralHud::Tone::Normal);
        hud.draw(w,h,true,true);
        if(dump){
            for(const auto& [key,sp]:e.s.sprites)std::cout<<key<<'\t'<<sp.tex<<'\t'<<sp.x<<'\t'<<sp.y<<'\t'<<sp.w<<'\t'<<sp.h<<'\t'<<sp.u<<'\t'<<sp.v<<'\t'<<sp.u1<<'\t'<<sp.v1<<'\n';
            return;
        }
        unsigned count=0;
        for(const auto& [key,sp]:e.s.sprites){
            assert(sp.x>=3.99f&&sp.y>=3.99f&&sp.x+sp.w<=w-3.99f&&sp.y+sp.h<=h-3.99f);
            assert(sp.w>0&&sp.h>0&&sp.u>=0&&sp.v>=0&&sp.u1<=1&&sp.v1<=1&&sp.u1>sp.u&&sp.v1>sp.v);
            if(sp.tex==glyph){
                ++count;assert(sp.h>=11.99f);
                // Full UV rows, never one quarter of a glyph.
                bool full=false;for(unsigned char c:text){
                    auto uv=DecoHudArt::inkGlyph(c,0);
                    full|=std::abs(uv.u-sp.u)<1e-6f&&std::abs(uv.u1-sp.u1)<1e-6f&&std::abs(uv.v-sp.v)<1e-6f&&std::abs(uv.v1-sp.v1)<1e-6f;
                }assert(full);
            }
        }
        const auto expected=static_cast<unsigned>(std::count_if(text.begin(),text.end(),[](char c){return c!=' ';}));
        assert(e.s.sprites.empty() || count==expected);
    };
    if(dump){
        label("Blackjack 2",-.716f,.37f,.75f,2,1292,515);
        hud.remove("way.fixture");label("Roulette 1",.718f,.43f,1.f,4,1292,515);
        return 0;
    }
    for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{1292,515},std::pair{720,960},std::pair{3840,2160}}){
        for(unsigned coverage=1;coverage<=4;++coverage){
            label("Blackjack 2 | ACTIVE",-.50f,.30f,.66f,coverage,w,h);
            assert(!e.s.sprites.empty());
            hud.remove("way.fixture");
            label("Roulette 1",.50f,-.30f,1.f,4,w,h);
            assert(!e.s.sprites.empty());hud.remove("way.fixture");
        }
    }
    label("Blackjack 2 | ACTIVE",0,0,.66f,1,140,84);assert(e.s.sprites.empty());
    label("Blackjack 2",0,0,.75f,2,1920,1080);assert(!e.s.sprites.empty());
    hud.draw(1920,1080,true,false);assert(e.s.sprites.empty());
    hud.draw(1920,1080,true,true);assert(!e.s.sprites.empty());
    hud.draw(1920,1080,false,false);assert(e.s.sprites.empty());
    hud.remove("way.fixture");label("Blackjack 2",0,0,.75f,0,1920,1080);assert(e.s.sprites.empty());
    std::cout<<"Waypoints: whole glyph/UV rows, >=12 physical px, 5 viewports x4 coverages, clean near/far, tiny hide, F9/seated/modal hide PASS\n";
}
