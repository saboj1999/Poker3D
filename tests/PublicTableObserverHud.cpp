#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "PublicTableObserverHud.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace O=PublicTableObserver;
int main(int argc,char**){
    Caldera::Engine::Engine e;
    NeutralHud hud(e);
    Phase2::HostTable host;
    assert(host.sync({true,true,true,false},{0,1,-1,-1})&&host.start(0,42));
    assert(host.sync({true,true,true,false},{0,-1,-1,-1}));
    auto state=O::poker(host.snapshot(2),{0,-1,-1,-1}).value();
    O::Nearby near{"Poker 2",state,2.f};
    unsigned checks=0,shown=0,hidden=0;
    for(auto [w,h]:{std::pair{1920,1080},std::pair{1875,1053},std::pair{1292,515},std::pair{1280,720},std::pair{720,960},std::pair{640,400},std::pair{3840,2160},std::pair{400,240}}){
        for(bool deco:{false,true})for(bool map:{false,true}){
            auto layout=O::rows(near,w,h,deco,map);
            if(!layout){++hidden;continue;}
            ++shown;
            float last=-1;
            for(const auto& row:*layout){
                if(row.text.empty())continue;
                const auto b=row.box;
                assert(b.scale>=.75f&&b.x>=4&&b.y>=4&&b.x+b.w<=w-4&&b.y+b.h<=h*.5f&&b.y>=last);
                last=b.y+b.h;
                if(map)assert(!PlayerMapV004::intersects({b.x,b.y,b.w,b.h},PlayerMapV004::miniBounds(w,h)));
                ++checks;
            }
        }
        bool actual=O::draw(hud,near,w,h,true);hud.draw(w,h,true,true);
        assert(actual==bool(O::rows(near,w,h,hud.usesDecoTypography(),true)));
        assert(actual==!e.s.sprites.empty());
        for(const auto& [key,sp]:e.s.sprites){
            assert(sp.x>=0&&sp.y>=0&&sp.x+sp.w<=w+.001f&&sp.y+sp.h<=h+.001f);
            if(sp.tex==e.textures.at(DecoHudArt::glyphAtlas))assert(sp.h>=12.f-.001f);
            ++checks;
        }
        O::clear(hud);assert(e.s.sprites.empty());++checks;
    }
    if(argc>1){
        assert(O::draw(hud,near,1292,515,true));hud.draw(1292,515,true,true);
        for(const auto& [name,id]:e.textures)std::cout<<"texture\t"<<id<<"\t"<<name<<'\n';
        for(const auto& [key,sp]:e.s.sprites)std::cout<<key<<'\t'<<sp.tex<<'\t'<<sp.x<<'\t'<<sp.y<<'\t'<<sp.w<<'\t'<<sp.h<<'\t'<<sp.u<<'\t'<<sp.v<<'\t'<<sp.u1<<'\t'<<sp.v1<<'\n';
        return 0;
    }
    std::cout<<"Actual NeutralHud sprite stub: "<<shown<<" fitted layouts, "<<hidden<<" small/overlap safely hidden, "<<checks<<" bounds/glyph/clear checks PASS.\n";
}
