#pragma once
#include "NeutralHud.h"
#include <array>
#include <optional>

namespace Poker3D::RouletteHud {
struct Rect { float x{},y{},w{},h{}; };
struct Layout {
    float s{};
    Rect status,wallet,controls,detail;
    static Layout make(int w,int h,float barWidth=900.f) {
        const float s=std::max(0.f,std::min(h/900.f,w/1100.f));
        return {s,{28*s,44*s,300*s,114*s},{w-312*s,44*s,284*s,132*s},
            {(w-barWidth*s)*.5f,h-152*s,barWidth*s,60*s},
            {(w-270*s)*.5f,h-190*s,270*s,28*s}};
    }
};
struct Action { std::string_view key,label;float keyWidth{},width{}; };
struct Actions { std::array<Action,5> entries{};unsigned count{};float width{}; };
constexpr Actions actions(bool menu,bool wheel,bool inventory,bool result,bool online) {
    if(inventory) return {};
    Actions a{};
    a.width=52.f;
    const auto add=[&](Action v) {a.entries[a.count++]=v;a.width+=v.width;};
    if(menu && !wheel) {
        a.width+=128.f;
        add({"Up/Down","Value",86,172});add({"Click","Add",62,131});
        add({"Backspace","Undo",112,202});add({"B / Esc","Exit",78,157});
    } else if(menu) add({"B / Esc","Exit",78,154});
    else {
        add({"B",wheel?"Watch wheel":"Play roulette",36,186});
        add({"E","Stand",30,110});
    }
    if(result && !online) add({"N","Next",30,92});
    return a;
}
struct State {
    std::string phase,detail;
    unsigned stake{},chip{};
    bool menu{},wheel{},inventory{},result{},online{};
    std::array<std::optional<long long>,3> balances{};
    bool operator==(const State&) const = default;
};
inline std::string currency(std::optional<long long> value) {
    if(!value) return "--";
    auto out=std::to_string(*value);
    const size_t start=out[0]=='-'?1:0;
    for(size_t i=out.size();i>start+3;) {i-=3;out.insert(i,1,',');}
    return out;
}
#ifdef POKER3D_SCREEN_HUD
class View {
    Caldera::Engine::Engine& engine_;
#ifdef POKER3D_SCREEN_SPRITES
    std::uint32_t atlas_{INVALID_ID},glyphs_{INVALID_ID},skin_{INVALID_ID};
    unsigned count_{};
    int w_{},h_{};
    State last_{};
    static std::string id(unsigned i) { return "roulette.refined."+std::to_string(i); }
    void emit(std::uint32_t tex,Rect r,InventoryTileUv uv) {
        engine_.screenSprites().set(id(count_++),{tex,HudAnchor::TopLeft,r.x,r.y,r.w,r.h,uv.u,uv.v,uv.u1,uv.v1});
    }
    void panel(Rect r,float s,unsigned tile=0) {
        // Same charcoal surfaces and restrained corner treatment as inventory.
        const float x=(tile%4)*64.f,y=(tile/4)*64.f;
        const float edge=std::min({16.f*s,r.w*.5f,r.h*.5f});
        const float xs[]{r.x,r.x+edge,r.x+r.w-edge,r.x+r.w};
        const float ys[]{r.y,r.y+edge,r.y+r.h-edge,r.y+r.h};
        const float u[]{(x+.5f)/256.f,(x+20.5f)/256.f,(x+43.5f)/256.f,(x+63.5f)/256.f};
        const float v[]{(y+.5f)/128.f,(y+20.5f)/128.f,(y+43.5f)/128.f,(y+63.5f)/128.f};
        for(unsigned j=0;j<3;++j) for(unsigned i=0;i<3;++i)
            if(xs[i+1]>xs[i] && ys[j+1]>ys[j])
                emit(skin_,{xs[i],ys[j],xs[i+1]-xs[i],ys[j+1]-ys[j]},{u[i],v[j],u[i+1],v[j+1]});
    }
    static float textWidth(std::string_view str,float size) {
        return HudStyleLayout::textWidth(str,true)*size/16.f;
    }
    void text(std::string_view str,float x,float cy,float size,unsigned tone,float maxWidth,bool right=false) {
        if(str.empty())return;
        const float width=textWidth(str,size);
        if(width>maxWidth) size*=maxWidth/width;
        if(right) x-=textWidth(str,size);
        const float s=size/16.f;
        for(unsigned char c:str) {
            if(c!=' ') emit(glyphs_,{x,cy-size*.5f+DecoHudArt::opticalY*s,
                DecoHudArt::inkWidth(c)*s,size},DecoHudArt::inkGlyph(c,tone));
            x+=DecoHudArt::advance(c)*s;
        }
    }
#endif
public:
    explicit View(Caldera::Engine::Engine& engine):engine_(engine) {
#ifdef POKER3D_SCREEN_SPRITES
        atlas_=engine_.addTexture(DecoHudArt::atlas);
        glyphs_=engine_.addTexture(DecoHudArt::glyphAtlas);
        skin_=engine_.addTexture("hud-inventory-reference.png");
#endif
    }
    void clear() {
#ifdef POKER3D_SCREEN_SPRITES
        for(unsigned i=0;i<count_;++i)engine_.screenSprites().remove(id(i));
        count_=0;
#endif
    }
    bool draw(const HudViewport& vp,const State& v) {
#ifdef POKER3D_SCREEN_SPRITES
        if(!vp.valid() || atlas_==INVALID_ID || glyphs_==INVALID_ID || skin_==INVALID_ID) {clear();return false;}
        if(v.inventory) {clear();return true;}
        if(count_ && vp.width==w_ && vp.height==h_ && last_==v)return true;
        w_=vp.width;h_=vp.height;last_=v;
        const auto before=count_;count_=0;
        const auto a=actions(v.menu,v.wheel,v.inventory,v.result,v.online);
        const auto l=Layout::make(w_,h_,a.width);
        const float s=l.s;
        panel(l.status,s);
        text("AMERICAN ROULETTE",l.status.x+23*s,l.status.y+25*s,15*s,1,252*s);
        text("On felt "+currency(v.stake),l.status.x+23*s,l.status.y+55*s,25*s,0,252*s);
        text(v.phase,l.status.x+23*s,l.status.y+87*s,15*s,2,252*s);
        panel(l.wallet,s);
        using Tile=DecoHudArt::Tile;
        constexpr std::array icon{Tile::Cash,Tile::Chips,Tile::Ticket};
        constexpr std::array label{"Money","Chips","Tickets"};
        for(unsigned i=0;i<label.size();++i) {
            const float y=l.wallet.y+(29.f+36.f*static_cast<float>(i))*s;
            emit(atlas_,{l.wallet.x+20*s,y-9*s,18*s,18*s},DecoHudArt::uv(icon[i]));
            text(label[i],l.wallet.x+50*s,y,17*s,1,94*s);
            text(currency(v.balances[i]),l.wallet.x+l.wallet.w-22*s,y,20*s,i==1?2u:0u,86*s,true);
        }
        if(a.count) {
            panel(l.controls,s);
            const float cy=l.controls.y+l.controls.h*.5f;
            auto x=l.controls.x+26*s;
            if(v.menu && !v.wheel) {
                text("Chip "+currency(v.chip),x,cy,20*s,2,104*s);
                x+=128*s;
                if(!v.detail.empty()) {
                    panel(l.detail,s);
                    text(v.detail,l.detail.x+16*s,l.detail.y+14*s,15*s,0,238*s);
                }
            }
            for(unsigned i=0;i<a.count;++i) {
                const auto& item=a.entries[i];
                panel({x,cy-14*s,item.keyWidth*s,28*s},s,1);
                const auto center=x+item.keyWidth*s*.5f;
                text(item.key,center-std::min(textWidth(item.key,14*s),(item.keyWidth-16.f)*s)*.5f,cy,14*s,2,(item.keyWidth-16.f)*s);
                text(item.label,x+(item.keyWidth+15)*s,cy,16*s,0,(item.width-item.keyWidth-24.f)*s);
                x+=item.width*s;
            }
        }
        for(unsigned i=count_;i<before;++i)engine_.screenSprites().remove(id(i));
        return true;
#else
        (void)vp;(void)v;return false;
#endif
    }
};
#endif
}
