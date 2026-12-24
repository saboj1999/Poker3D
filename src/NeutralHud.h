#pragma once
#include "HudViewport.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#ifdef POKER3D_SCREEN_HUD
#include <Caldera/Engine/ScreenHud.h>
#endif
#ifdef POKER3D_SCREEN_SPRITES
#include <Caldera/Engine/ScreenSprites.h>
#endif

namespace Poker3D {
#ifdef POKER3D_SCREEN_HUD
using Caldera::Engine::HudAnchor;

// Coordinates are in 1080p design pixels relative to an anchor. Text cells,
// padding, and offsets scale together; small/narrow windows use tighter cells.
namespace HudStyleLayout {
inline constexpr float glyphWidth=10.f, glyphHeight=16.f;
inline constexpr float letterAdvance=14.f, spaceAdvance=12.f, lineAdvance=24.f;
inline constexpr float padX=14.f, padY=10.f;
constexpr float advance(char c) { return c==' ' ? spaceAdvance : letterAdvance; }
struct Box {
    float x,y,w,h,scale;
    bool contains(float px,float py) const { return px>=x && px<x+w && py>=y && py<y+h; }
};
inline Box box(std::string_view text,HudAnchor anchor,float dx,float dy,int width,int height,float prefixWidth=0.f) {
    const float viewportScale=HudViewport::scale(width,height);
    float lineWidth=0.f,longest=0.f;
    size_t rows=1;
    for(char c:text) {
        if(c=='\n') { longest=std::max(longest,lineWidth); lineWidth=0.f; ++rows; }
        else lineWidth+=advance(c);
    }
    const float contentWidth=2*padX+prefixWidth+std::max(longest,lineWidth);
    const float contentHeight=2*padY+glyphHeight+lineAdvance*(rows-1);
    const float scale=std::min({viewportScale,width/contentWidth,height/contentHeight});
    const float w=contentWidth*scale,h=contentHeight*scale;
    float x=dx*scale,y=dy*scale;
    if(anchor==HudAnchor::TopRight || anchor==HudAnchor::BottomRight) x+=width-w;
    if(anchor==HudAnchor::BottomLeft || anchor==HudAnchor::BottomRight) y+=height-h;
    if(anchor==HudAnchor::Center) { x+=(width-w)*.5f; y+=(height-h)*.5f; }
    return {std::clamp(x,0.f,std::max(0.f,width-w)),std::clamp(y,0.f,std::max(0.f,height-h)),w,h,scale};
}
}
#endif

// Display only: every caller still owns input and legality. All colors and
// glyphs live in a small first-party atlas; no system font ships in the game.
class NeutralHud {
public:
    enum class Tone { Normal, Muted, Emphasis, Warning };
    enum class Icon { None, Money, Chips, Tickets };
    static constexpr float iconPrefix=30.f;
    explicit NeutralHud(Caldera::Engine::Engine& engine):engine_(engine) {
#ifdef POKER3D_SCREEN_SPRITES
        atlas_=engine_.addTexture("hud-neutral-atlas.png");
#endif
    }
#ifdef POKER3D_SCREEN_HUD
    void set(std::string key,std::string text,HudAnchor anchor,float x,float y,Tone tone=Tone::Normal,Icon icon=Icon::None) {
        if(text.empty()) { remove(key); return; }
#ifdef POKER3D_SCREEN_SPRITES
        if(atlas_!=INVALID_ID) {
            for(auto& line:lines_) if(line.key==key) {
                if(line.text==text && line.anchor==anchor && line.x==x && line.y==y && line.tone==tone && line.icon==icon) return;
                line.text=std::move(text); line.anchor=anchor; line.x=x; line.y=y; line.tone=tone; line.icon=icon;
                dirty_=true; return;
            }
            lines_.push_back({std::move(key),std::move(text),anchor,x,y,tone,icon,0});
            dirty_=true; return;
        }
#endif
        engine_.screenHud().set(std::move(key),{std::move(text),anchor,x,y});
    }
    void remove(std::string_view key) {
#ifdef POKER3D_SCREEN_SPRITES
        for(auto i=lines_.begin();i!=lines_.end();++i) if(i->key==key) {
            eraseSprites(*i); lines_.erase(i); return;
        }
#endif
        engine_.screenHud().remove(key);
    }
#endif
    void draw(int width,int height,bool visible=true) {
#ifdef POKER3D_SCREEN_SPRITES
        if(atlas_==INVALID_ID || width<=0 || height<=0) return;
        if(!dirty_ && width_==width && height_==height && visible_==visible) return;
        width_=width; height_=height; visible_=visible; dirty_=false;
        using namespace HudStyleLayout;
        for(auto& line:lines_) {
            // Reinsert each label as one ordered unit: panel before its glyphs.
            eraseSprites(line);
            if(!visible) continue;
            const auto prefix=line.icon==Icon::None?0.f:iconPrefix;
            const auto b=HudStyleLayout::box(line.text,line.anchor,line.x,line.y,width,height,prefix);
            const unsigned tone=static_cast<unsigned>(line.tone);
            stamp(line,96+tone,b.x,b.y,b.w,b.h);
            const auto y0=b.y+padY*b.scale;
            const auto x0=b.x+padX*b.scale;
            if(line.icon!=Icon::None) drawIcon(line,x0,y0,b.scale);
            float x=x0+prefix*b.scale,y=y0;
            for(uint8_t c:line.text) {
                if(c=='\n') { x=x0+prefix*b.scale; y+=lineAdvance*b.scale; continue; }
                if(c!=' ') {
                    if(c=='|') c='/';
                    if(c>='a' && c<='z') c-=32;
                    if(c<32 || c>95) c='?';
                    stamp(line,c-32,x,y,glyphWidth*b.scale,glyphHeight*b.scale,tone);
                }
                x+=advance(static_cast<char>(c))*b.scale;
            }
        }
#else
        (void)width; (void)height; (void)visible;
#endif
    }
private:
    Caldera::Engine::Engine& engine_;
#ifdef POKER3D_SCREEN_SPRITES
    struct Line { std::string key,text; HudAnchor anchor; float x,y; Tone tone; Icon icon; size_t count; };
    std::vector<Line> lines_;
    uint32_t atlas_=INVALID_ID;
    uint32_t cashIcon_=INVALID_ID,chipsIcon_=INVALID_ID;
    bool triedCash_=false,triedChips_=false;
    int width_=0,height_=0;
    bool dirty_=true,visible_=true;
    static std::string spriteKey(const Line& line,size_t i) { return line.key+".styled."+std::to_string(i); }
    void eraseSprites(Line& line) {
        for(size_t i=0;i<line.count;++i) engine_.screenSprites().remove(spriteKey(line,i));
        line.count=0;
    }
    void drawIcon(Line& line,float x,float y,float s) {
        if(line.icon==Icon::Tickets) {
            // A tiny ticket stub uses the existing atlas palette; no extra asset.
            // The three bars leave the familiar punched edges at the middle.
            stamp(line,98,x,y+1*s,22*s,4*s);
            stamp(line,98,x+2*s,y+5*s,18*s,6*s);
            stamp(line,98,x,y+11*s,22*s,4*s);
            stamp(line,'#'-32,x+7*s,y+3*s,8*s,10*s,2);
            return;
        }
        const bool cash=line.icon==Icon::Money;
        auto& texture=cash?cashIcon_:chipsIcon_;
        auto& tried=cash?triedCash_:triedChips_;
        if(!tried) {tried=true;texture=engine_.addTexture(cash?"hud-cash.png":"hud-chips.png");}
        if(texture!=INVALID_ID)
            engine_.screenSprites().set(spriteKey(line,line.count++),
                  {texture,HudAnchor::TopLeft,x,y-3*s,22*s,22*s,0.f,0.f,1.f,1.f});
    }
    void stamp(Line& line,unsigned cell,float x,float y,float w,float h,unsigned tone=0) {
        const bool panel=cell>=96;
        const unsigned col=cell%16,row=cell/16;
        const float u=(col*12.f+(panel?5.5f:1.f))/192.f;
        const float v=(row*18.f+(panel?8.5f:1.f))/504.f+tone*.25f;
        const float du=(panel?1.f:10.f)/192.f,dv=(panel?1.f:15.f)/504.f;
        engine_.screenSprites().set(spriteKey(line,line.count++),{atlas_,HudAnchor::TopLeft,x,y,w,h,u,v,u+du,v+dv});
    }
#endif
};
}
