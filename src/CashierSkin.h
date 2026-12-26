#pragma once
#include "InventoryControls.h"

namespace Poker3D {
// The cashier's approved layout uses quiet fills and a filled gold primary
// action, independent of the decorative inventory slot frames.
class CashierSkin {
    using Rect=InventoryControlsLayout::Rect;
    Caldera::Engine::Engine& engine_;
    InventoryControls legacy_;
    std::uint32_t atlas_;
    const HudViewport* viewport_=nullptr;
    std::size_t count_=0,old_=0;
public:
    enum Shape { Panel, Balance, Field, Secondary, Primary, Hover, Pressed,
                 Disabled, Rule, Gold, Rail, Thumb, Dim };
    enum Ink { Cream, Muted, GoldInk, Green, Dark, Bold, BoldGold, BoldGreen, BoldDark };
    enum Align { Left, Center, Right };
    explicit CashierSkin(Caldera::Engine::Engine& e) :
        engine_(e),legacy_(e,"cashier.legacy."),atlas_(e.addTexture("hud-cashier-approved.png")) {}
    void track(const Caldera::Engine::InteractionMenu::Input& input,
               const Caldera::Engine::InteractionMenu::Panel* panel,bool cancel) {
        legacy_.track(input,panel,cancel);
    }
    bool pressed(Caldera::Engine::InteractionMenu::ActionId id) const {return legacy_.pressed(id);}
    void begin(const HudViewport& vp) {
        viewport_=&vp;
        for(std::size_t i=0;i<old_;++i) engine_.screenSprites().remove(key(i));
        count_=0;
        if(!ready()) legacy_.begin(vp);
    }
    void end() {old_=count_;if(!ready()) legacy_.end();}
    void shade() {
        if(!ready() || !viewport_->valid()) return;
        const float x=float(viewport_->width),y=float(viewport_->height);
        const float s=HudViewport::scale(viewport_->width,viewport_->height);
        rect({-x/(2*s),-y/(2*s),x/s,y/s},Dim,false);
    }
    void rect(Rect r,Shape shape,bool rounded=true) {
        if(!ready()) {
            if(shape!=Dim) legacy_.box(r,shape==Primary||shape==Hover||shape==Gold?1:0);
            return;
        }
        const float x=2.f+36.f*float(shape),y=2.f;
        if(!rounded || shape>=Rule) {
            if(shape==Thumb) draw(r,x+.5f,y+.5f,x+31.5f,y+31.5f);
            else draw(r,x+15.f,y+15.f,x+17.f,y+17.f);
            return;
        }
        const float border=std::min({shape==Panel?18.f:12.f,r.w*.5f,r.h*.5f});
        const float xs[]{r.x,r.x+border,r.x+r.w-border,r.x+r.w};
        const float ys[]{r.y,r.y+border,r.y+r.h-border,r.y+r.h};
        const float us[]{x+.5f,x+12.f,x+20.f,x+31.5f};
        const float vs[]{y+.5f,y+12.f,y+20.f,y+31.5f};
        for(int j=0;j<3;++j) for(int i=0;i<3;++i)
            draw({xs[i],ys[j],xs[i+1]-xs[i],ys[j+1]-ys[j]},us[i],vs[j],us[i+1],vs[j+1]);
    }
    void label(Rect r,std::string_view text,Ink ink=Cream,float size=1.f,Align align=Left) {
        if(!ready()) {
            unsigned tone=ink==Muted?1:ink==GoldInk||ink==BoldGold?2:0;
            legacy_.label(r,text,tone,size,align==Center);
            return;
        }
        if(text.empty()) return;
        float w=0.f;
        for(unsigned char c:text) w+=DecoHudArt::advance(c);
        if(text.back()!=' ') w-=2.f;
        size=std::min(size,r.w/std::max(w,1.f));
        float x=r.x+(align==Right?r.w-w*size:align==Center?(r.w-w*size)*.5f:0.f);
        const float y=r.y+(r.h-16.f*size)*.5f+DecoHudArt::opticalY*size;
        for(unsigned char c:text) {
            if(c!=' ') {
                const auto uv=DecoHudArt::inkGlyph(c,0);
                const float shift=64.f+240.f*float(ink);
                draw({x,y,DecoHudArt::inkWidth(c)*size,16.f*size},
                     uv.u*512.f,uv.v*960.f+shift,uv.u1*512.f,uv.v1*960.f+shift);
            }
            x+=DecoHudArt::advance(c)*size;
        }
    }
    void slider(Rect r,float fraction) {
        if(!ready()) {legacy_.slider(r,fraction);return;}
        const float y=r.y+r.h*.5f,x=r.x+r.w*std::clamp(fraction,0.f,1.f);
        rect({r.x,y-2.5f,r.w,5.f},Rail,false);
        rect({r.x,y-2.5f,x-r.x,5.f},Gold,false);
        rect({x-11.f,y-11.f,22.f,22.f},Thumb,false);
    }
private:
    bool ready() const {return atlas_!=INVALID_ID;}
    static std::string key(std::size_t i){return "cashier.approved."+std::to_string(i);}
    void draw(Rect r,float x,float y,float x1,float y1) {
        if(r.w<=0.f||r.h<=0.f) return;
        r=InventoryControlsLayout::fit(*viewport_,r);
        engine_.screenSprites().set(key(count_++),
            {atlas_,HudAnchor::TopLeft,r.x,r.y,r.w,r.h,x/512.f,y/2304.f,x1/512.f,y1/2304.f});
    }
};
}
