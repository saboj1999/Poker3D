#pragma once
#include "InventorySkin.h"
#include "HudViewport.h"
#include <Caldera/Engine/InteractionMenu.h>
#include <array>
#include <string>

namespace Poker3D::StationV010 {
struct Rect {
    float x{},y{},w{},h{};
    bool contains(HudViewport::Point p) const {
        return w>0.f && h>0.f && p.x>=x && p.x<x+w && p.y>=y && p.y<y+h;
    }
};
inline float scale(const HudViewport& v) {return 1.2f*HudViewport::scale(v.width,v.height);}
inline Rect fit(const HudViewport& v,Rect r) {
    const auto s=scale(v);
    return {v.width*.5f+r.x*s,v.height*.5f+r.y*s,r.w*s,r.h*s};
}
enum class Cell {Panel,Shadow,Card,Selection,Button,Hover,Gold,Disabled,Line,Dot};
enum class Tone {Ivory,Muted,Gold,Dark};
enum class Align {Left,Center,Right};

class Skin {
    using Menu=Caldera::Engine::InteractionMenu;
    Caldera::Engine::Engine& engine_;
    std::string prefix_;
    std::uint32_t panels_,glyphs_,dark_,prizes_,deco_;
    unsigned count_=0,previous_=0;
    bool wasDown_=false;
    std::optional<Menu::ActionId> pressed_;
    const HudViewport* view_=nullptr;
    void draw(std::uint32_t texture,Rect r,InventoryTileUv uv) {
        if(texture==INVALID_ID || !view_ || !view_->valid() || r.w<=0.f || r.h<=0.f) return;
        r=fit(*view_,r);
        engine_.screenSprites().set(prefix_+std::to_string(count_++),{
            texture,Caldera::Engine::HudAnchor::TopLeft,r.x,r.y,r.w,r.h,uv.u,uv.v,uv.u1,uv.v1});
    }
    static InventoryTileUv sample(unsigned cell,float x,float y,float x1,float y1) {
        return {(float(cell)*48.f+x+.25f)/480.f,(y+.25f)/48.f,
                (float(cell)*48.f+x1-.25f)/480.f,(y1-.25f)/48.f};
    }
public:
    explicit Skin(Caldera::Engine::Engine& e,std::string prefix):engine_(e),prefix_(std::move(prefix)),
        panels_(e.addTexture("hud-stations-v010.png")),glyphs_(e.addTexture(DecoHudArt::glyphAtlas)),
        dark_(e.addTexture("hud-station-dark-glyphs-v010.png")),prizes_(e.addTexture(PrizeIconArt::texture.data())),
        deco_(e.addTexture(DecoHudArt::atlas)) {}
    void begin(const HudViewport& v) {view_=&v;count_=0;}
    void end() {
        for(unsigned i=count_;i<previous_;++i) engine_.screenSprites().remove(prefix_+std::to_string(i));
        previous_=count_;view_=nullptr;
    }
    void track(const Menu::Input& input,const Menu::Panel* panel,bool cancel) {
        if(cancel||!panel||!input.pointerDown) pressed_.reset();
        else if(!wasDown_) {
            pressed_.reset();
            for(const auto& action:panel->actions)
                if(action.enabled&&input.hovered==action.id) pressed_=action.id;
        }
        wasDown_=input.pointerDown;
    }
    bool pressed(Menu::ActionId id) const {return pressed_==id;}
    void box(Rect r,Cell cell) {
        if(panels_==INVALID_ID) {
            DecoHudArt::slice(DecoHudArt::Tile::Panel,r.x,r.y,r.w,r.h,1.f,
                [&](float x,float y,float w,float h,float u,float v,float u1,float v1) {
                    draw(deco_,{x,y,w,h},{u,v,u1,v1});
                });
            return;
        }
        const auto n=static_cast<unsigned>(cell);
        const float b=std::min({r.w*.5f,r.h*.5f,cell==Cell::Panel?13.f:10.f});
        constexpr std::array<float,4> uv{0.f,16.f,32.f,48.f};
        const std::array<float,4> x{r.x,r.x+b,r.x+r.w-b,r.x+r.w},y{r.y,r.y+b,r.y+r.h-b,r.y+r.h};
        for(unsigned j=0;j<3;++j) for(unsigned i=0;i<3;++i)
            draw(panels_,{x[i],y[j],x[i+1]-x[i],y[j+1]-y[j]},sample(n,uv[i],uv[j],uv[i+1],uv[j+1]));
    }
    void solid(Rect r,Cell cell) {draw(panels_,r,sample(static_cast<unsigned>(cell),20.f,20.f,28.f,28.f));}
    void label(Rect r,std::string_view str,Tone tone=Tone::Ivory,float size=1.f,Align a=Align::Left) {
        float advance=0.f;
        for(const unsigned char c:str) advance+=DecoHudArt::advance(c);
        const float ink=std::max(1.f,advance-2.f);
        size=std::min(size,r.w/ink);
        if(r.h<=0.f || size<=0.f) return;
        float x=r.x+(a==Align::Right?r.w-ink*size:a==Align::Center?(r.w-ink*size)*.5f:0.f);
        const float y=r.y+(r.h-16.f*size)*.5f+DecoHudArt::opticalY*size;
        const bool dark=tone==Tone::Dark&&dark_!=INVALID_ID;
        for(const unsigned char c:str) {
            if(c!=' ') {
                auto uv=DecoHudArt::inkGlyph(c,tone==Tone::Muted?1u:tone==Tone::Gold?2u:0u);
                if(dark) {uv.v*=4.f;uv.v1*=4.f;}
                draw(dark?dark_:glyphs_,{x,y,DecoHudArt::inkWidth(c)*size,16.f*size},uv);
            }
            x+=DecoHudArt::advance(c)*size;
        }
    }
    void button(Rect r,std::string_view text,bool enabled,bool hot=false,bool primary=false) {
        box(r,!enabled?Cell::Disabled:primary?Cell::Gold:hot?Cell::Hover:Cell::Button);
        label({r.x+10.f,r.y,r.w-20.f,r.h},text,!enabled?Tone::Muted:primary?Tone::Dark:Tone::Ivory,1.1f,Align::Center);
    }
    void texture(Rect r,std::uint32_t id) {draw(id,r,{0.f,0.f,1.f,1.f});}
    void icon(Rect r,std::string_view sku) {
        const auto i=PrizeIconArt::cell(sku);
        if(i>=0 && prizes_!=INVALID_ID) draw(prizes_,r,PrizeIconArt::uv(i));
        else if(sku=="rubber-duck") draw(deco_,r,DecoHudArt::uv(DecoHudArt::Tile::Duck));
        else {box({r.x+8.f,r.y+8.f,r.w-16.f,r.h-16.f},Cell::Button);label(r,"?",Tone::Muted,1.6f,Align::Center);}
    }
    void mark(Rect r) {
        // Authored line rendered in two joined segments at reference size.
        for(unsigned i=0;i<4;++i) solid({r.x+float(i),r.y+6.f+float(i),2.4f,2.4f},Cell::Gold);
        for(unsigned i=0;i<9;++i) solid({r.x+3.f+float(i),r.y+9.f-float(i),2.4f,2.4f},Cell::Gold);
    }
    void arrow(Rect r,bool right) {
        draw(deco_,r,DecoHudArt::uv(right?DecoHudArt::Tile::Right:DecoHudArt::Tile::Left));
    }
    void slider(Rect r,unsigned pct,bool hot) {
        const auto x=r.x+r.w*float(pct)/100.f,y=r.y+r.h*.5f;
        solid({r.x,y-2.5f,r.w,5.f},hot?Cell::Hover:Cell::Line);
        solid({r.x,y-2.5f,x-r.x,5.f},Cell::Gold);
        draw(panels_,{x-9.f,y-9.f,18.f,18.f},sample(static_cast<unsigned>(Cell::Dot),0.f,0.f,48.f,48.f));
    }
};
}
