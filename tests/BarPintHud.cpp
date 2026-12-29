#include "BarPintHud.h"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace Poker3D;
using namespace Poker3D::BarPint;
struct Rect {
    float left=1e9f,top=1e9f,right=-1e9f,bottom=-1e9f;
    void add(const Caldera::Engine::Sprite& s){left=std::min(left,s.x);top=std::min(top,s.y);right=std::max(right,s.x+s.w);bottom=std::max(bottom,s.y+s.h);}
    bool intersects(Rect other)const{return std::min(right,other.right)>std::max(left,other.left)+.02f&&std::min(bottom,other.bottom)>std::max(top,other.top)+.02f;}
};
int main(int argc,char**argv){
    Caldera::Engine::Engine e;
    NeutralHud hud(e);
    unsigned count=0;float minGlyph=1e9f;
    constexpr std::array msgs{"E  Pick up pint","E  Return pint","Empty pint   |   WH IPA tap or return","E  Fill at WH IPA","F  Drink   |   Return at counter","E  Return pint"};
    for(auto dims:{std::pair{320,240},std::pair{640,480},std::pair{800,600},std::pair{1280,720},std::pair{1920,1080},std::pair{2560,1080},std::pair{720,1280},std::pair{1292,515}}){
        GLFWwindow win{dims.first,dims.second};HudViewport vp(&win);
        for(unsigned i=0;i<msgs.size();++i){
            // Seat escrow would overlap at historical anchor but is only shown
            // when seated; bar interaction is standing-only (source witness).
            drawPrompt(hud,msgs[i],vp);hud.draw(vp.width,vp.height,true);
            unsigned glyphs=0;
            const bool deco=e.textures.contains(DecoHudArt::glyphAtlas);
            const auto glyphTex=e.textures.at(deco?DecoHudArt::glyphAtlas:"hud-neutral-atlas.png");
            Rect box;
            for(auto& [k,s]:e.s.sprites){
                if(k.starts_with("bar.pint")&&s.tex!=glyphTex)box.add(s);
            }
            assert(box.right>box.left&&box.bottom>box.top);
            assert(std::abs((box.top+box.bottom)*.5f-vp.height*.66f)<1.f);
            for(auto& [k,s]:e.s.sprites){
                if(k.find("bar.pint")==std::string::npos)continue;
                assert(s.x>=-.01&&s.y>=-.01&&s.x+s.w<=vp.width+.01&&s.y+s.h<=vp.height+.01);
                if(s.tex==glyphTex){
                    ++glyphs;minGlyph=std::min(minGlyph,s.h);assert(s.h>=12.f);
                    assert(s.x>=box.left+5.f&&s.y>=box.top+5.f&&s.x+s.w<=box.right-5.f&&s.y+s.h<=box.bottom-5.f);
                }
            }
            assert(glyphs>0);++count;
            if(argc>1&&dims.first==640){std::ofstream out(std::string(argv[1])+"/pint-"+std::to_string(i)+".tsv");
                for(auto& [k,s]:e.s.sprites){std::string tex;for(auto&[name,id]:e.textures)if(id==s.tex)tex=name;
                    out<<k<<'\t'<<tex<<'\t'<<s.x<<'\t'<<s.y<<'\t'<<s.w<<'\t'<<s.h<<'\t'<<s.u<<'\t'<<s.v<<'\t'<<s.u1<<'\t'<<s.v1<<'\n';}}
        }
        drawPrompt(hud,"",vp);hud.draw(vp.width,vp.height,true);assert(e.s.sprites.empty());
    }
    std::cout<<count<<" actual source sprite prompt states, 8 viewports, min glyph "<<minGlyph<<"px, selected V006 anchor, full cleanup PASS\n";
}