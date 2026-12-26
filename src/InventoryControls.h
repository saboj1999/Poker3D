#pragma once
#include "InventorySkin.h"
#include <Caldera/Engine/InteractionMenu.h>

namespace Poker3D {
// All positions are design pixels about the framebuffer centre. Never derive
// hit targets from labels: these same rectangles are submitted to ScreenSprites.
struct InventoryControlsLayout {
    struct Rect {
        float x,y,w,h;
        bool contains(HudViewport::Point p) const {
            return w>0 && h>0 && p.x>=x && p.x<x+w && p.y>=y && p.y<y+h;
        }
    };
    static Rect fit(const HudViewport& vp,Rect r) {
        const float s=HudViewport::scale(vp.width,vp.height);
        return {vp.width*.5f+r.x*s,vp.height*.5f+r.y*s,r.w*s,r.h*s};
    }
    static Rect cashier(std::size_t i) {return {-360.f,-60.f+76.f*float(i),720.f,60.f};}
    static Rect tile(std::size_t i) {return {-450.f+306.f*float(i%3),-170.f+176.f*float(i/3),288.f,160.f};}
    static Rect buy() {return {-450.f,208.f,650.f,60.f};}
    static Rect close() {return {220.f,208.f,230.f,60.f};}
    static Rect prizePrevious() {return {-450.f,326.f,220.f,44.f};}
    static Rect prizeNext() {return {230.f,326.f,220.f,44.f};}
};

class InventoryControls {
    using Rect=InventoryControlsLayout::Rect;
    Caldera::Engine::Engine& engine_;
    std::string prefix_;
    uint32_t tiles_,text_,prizeIcons_,deco_,decoGlyphs_;
    bool isDeco() const {return deco_!=INVALID_ID && decoGlyphs_!=INVALID_ID;}
    using Deco=DecoHudArt::Tile;
    void tile(Rect r,Deco tile) {
        const auto u=DecoHudArt::uv(tile);
        stamp(deco_,r,u.u,u.v,u.u1,u.v1);
    }
    void pane(Rect r,Deco tile) {
        DecoHudArt::slice(tile,r.x,r.y,r.w,r.h,1.f,
            [&](float x,float y,float w,float h,float u,float v,float u1,float v1) {
                stamp(deco_,{x,y,w,h},u,v,u1,v1);
            });
    }
    std::size_t count_=0,old_=0;
    bool wasDown_=false;
    std::optional<Caldera::Engine::InteractionMenu::ActionId> pressed_;
    HudViewport const* vp_=nullptr;
    void stamp(uint32_t atlas,Rect r,float u,float v,float u1,float v1) {
        if(atlas==INVALID_ID) return;
        r=InventoryControlsLayout::fit(*vp_,r);
        engine_.screenSprites().set(prefix_+std::to_string(count_++),
            {atlas,HudAnchor::TopLeft,r.x,r.y,r.w,r.h,u,v,u1,v1});
    }
public:
    struct State {bool enabled=true,focus=false,hover=false,pressed=false,pending=false;};
    InventoryControls(Caldera::Engine::Engine& e,std::string prefix):engine_(e),prefix_(std::move(prefix)),
        tiles_(e.addTexture("hud-inventory-atlas.png")),text_(e.addTexture("hud-neutral-atlas.png")),prizeIcons_(e.addTexture(PrizeIconArt::texture.data())),
        deco_(e.addTexture(DecoHudArt::atlas)),decoGlyphs_(e.addTexture(DecoHudArt::glyphAtlas)) {}
    void track(const Caldera::Engine::InteractionMenu::Input& input,
               const Caldera::Engine::InteractionMenu::Panel* panel,bool cancel) {
        if(cancel||!panel||!input.pointerDown) pressed_.reset();
        else if(!wasDown_) {
            pressed_.reset();
            for(const auto& a:panel->actions)
                if(a.enabled&&input.hovered==a.id) pressed_=a.id;
        }
        wasDown_=input.pointerDown;
    }
    bool pressed(Caldera::Engine::InteractionMenu::ActionId id) const {return pressed_==id;}
    void begin(const HudViewport& vp) {
        // Reinsert in painter order: background, controls, then their labels.
        for(std::size_t i=0;i<old_;++i) engine_.screenSprites().remove(prefix_+std::to_string(i));
        old_=count_=0;vp_=&vp;
    }
    void end() {old_=count_;}
    void box(Rect r,int cell=0) {
        if(isDeco()){pane(r,cell==1?Deco::BtnFocus:cell==2?Deco::BtnHover:Deco::Panel);return;}
        inventoryNineSlice(r.x,r.y,r.w,r.h,10.f,cell,
            [&](float x,float y,float w,float h,float u,float v,float u1,float v1) {
                stamp(tiles_,{x,y,w,h},u,v,u1,v1);
            });
    }
    void label(Rect r,std::string_view text,unsigned tone=0,float size=1.f,bool centered=false) {
        const bool deco=isDeco();
        const float width=HudStyleLayout::textWidth(text,deco);
        const float fit=std::max(0.f,r.w-24.f);
        if(fit<=0.f || size<=0.f) return;
        size=std::min(size,fit/std::max(1.f,width));
        // The measured advance includes the final nominal tracking; remove
        // it when centering so the actual ink, not a blank margin, is centered.
        const float trailing=deco&&!text.empty()&&text.back()!=' '?2.f:0.f;
        float x=r.x+(centered?(r.w-(width-trailing)*size)*.5f:12.f);
        const float y=r.y+(r.h-16.f*size)*.5f;
        for(unsigned char c:text) {
            if(c!=' ') {
                if(deco) {
                    const auto u=DecoHudArt::inkGlyph(c,tone);
                    stamp(decoGlyphs_,{x,y+DecoHudArt::opticalY*size,DecoHudArt::inkWidth(c)*size,16.f*size},u.u,u.v,u.u1,u.v1);
                } else {
                    if(c=='|') c='/';
                    if(c>='a'&&c<='z') c-=32;
                    if(c<32||c>95) c='?';
                    const unsigned cell=c-32;
                    const float u=(cell%16*12.f+1.f)/192.f;
                    const float v=(cell/16*18.f+1.f)/504.f+(tone>1?0:tone)*.25f;
                    stamp(text_,{x,y,10.f*size,16.f*size},u,v,u+10.f/192.f,v+15.f/504.f);
                }
            }
            x+=HudStyleLayout::advance(char(c),deco)*size;
        }
    }
    void action(Rect r,std::string_view title,State state) {
        if(isDeco()) pane(r,!state.enabled?Deco::BtnDisabled:state.pressed?Deco::BtnPressed:
                          state.focus?Deco::BtnFocus:state.hover?Deco::BtnHover:Deco::BtnNormal);
        else {
            box(r);
            if(state.enabled && (state.focus||state.hover||state.pressed)) box(r,state.pressed||state.focus?1:2);
        }
        const auto prefix=state.pending?"... ":isDeco()?"":!state.enabled?"- ":state.focus?"> ":"";
        label(r,std::string(prefix)+std::string(title),state.enabled?state.focus||state.hover?2:0:1,1.f,true);
    }
    void badge(Rect r,std::string_view title) {box(r);label(r,title);}
    void chevron(Rect r,bool right) {
        if(isDeco()){tile(r,right?Deco::Right:Deco::Left);return;}
        // Solid atlas texel, not a font glyph (the shared font omits < and >).
        for(int row=0;row<7;++row) {
            const float dx=float(row<=3?row:6-row)*2.f;
            stamp(text_,{r.x+(right?dx:6.f-dx),r.y+row*2.f,3.f,2.f},
                  29.5f/192.f,116.5f/504.f,30.5f/192.f,117.5f/504.f);
        }
    }
    void icon(Rect r,std::string_view sku) {
        const int art=PrizeIconArt::cell(sku);
        const bool prize=art>=0&&prizeIcons_!=INVALID_ID;
        if(!prize && isDeco()){tile(r,sku=="rubber-duck"?Deco::Duck:Deco::Cube);return;}
        const auto uv=prize?PrizeIconArt::uv(art):inventoryTileUv(sku=="rubber-duck"?4:3);
        stamp(prize?prizeIcons_:tiles_,r,uv.u,uv.v,uv.u1,uv.v1);
    }
    void slider(Rect track,float fraction) {
        fraction=std::clamp(fraction,0.f,1.f);
        const float x=track.x+track.w*fraction,y=track.y+track.h*.5f;
        // Track/fill art has transparent vertical padding; nine-slicing a
        // 24px rail erases its center. Use opaque atlas texels for permanent
        // contrast, and reserve the full authored tile for the thumb.
        const auto solid=[&](Rect r,float px,float py) {
            if(r.w<=0) return;
            // ScreenSprites rejects degenerate UV rectangles. These 5x5
            // atlas interiors were checked uniform and opaque.
            if(isDeco()) stamp(deco_,r,(px-1.f)/2048.f,(py-1.f)/2048.f,
                                      (px+1.f)/2048.f,(py+1.f)/2048.f);
            else if(px==196.5f) box(r);
            else stamp(text_,r,29.5f/192.f,116.5f/504.f,30.5f/192.f,117.5f/504.f);
        };
        solid({track.x,y-6.f,track.w,12.f},588.5f,1852.5f);
        solid({track.x+2.f,y-4.f,track.w-4.f,8.f},196.5f,1852.5f);
        solid({track.x,y-3.f,track.w*fraction,6.f},588.5f,1852.5f);
        if(isDeco()) tile({x-18.f,y-18.f,36.f,36.f},Deco::Thumb);
        else solid({x-5.f,y-15.f,10.f,30.f},588.5f,1852.5f);
    }
    void tickets(Rect r) {
        if(isDeco()){const float d=std::min({26.f,r.w,r.h});tile({r.x,r.y+(r.h-d)*.5f,d,d},Deco::Ticket);return;}
        const float y=r.y+(r.h-16.f)*.5f;
        const auto bar=[&](Rect b) {stamp(text_,b,29.5f/192.f,116.5f/504.f,30.5f/192.f,117.5f/504.f);};
        bar({r.x+4.f,y,22.f,4.f});
        bar({r.x+6.f,y+4.f,18.f,8.f});
        bar({r.x+4.f,y+12.f,22.f,4.f});
        stamp(text_,{r.x+11.f,y+3.f,8.f,10.f},37.f/192.f,1.f/504.f+.5f,47.f/192.f,16.f/504.f+.5f);
    }
};
}
