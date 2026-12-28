#pragma once
#include "NeutralHud.h"
#include "RouletteSelectorLayout.h"
#include "RouletteControlLayout.h"
#include "RouletteOutcomeLayout.h"
#include <array>
#include <optional>

namespace Poker3D::RouletteHud {
struct Rect { float x{},y{},w{},h{}; };
struct Layout {
    float s{};
    Rect status,wallet,controls;
    static Layout make(int w,int h,float barWidth=900.f) {
        const float s=std::max(0.f,std::min(h/900.f,w/1100.f));
        return {s,{28*s,44*s,300*s,114*s},{w-312*s,44*s,284*s,132*s},
            {(w-barWidth*s)*.5f,h-152*s,barWidth*s,60*s}};
    }
};
struct State {
    std::string phase,detail;
    unsigned stake{},chip{};
    bool menu{},wheel{},inventory{},result{},online{};
    std::array<std::optional<long long>,3> balances{};
    bool betsOpen{},pending{};
    std::optional<unsigned> spendable;
    RouletteOutcome::Last lastResult{};
    unsigned lastPocket=RouletteRound::noPocket,viewer{},publicTable{};
    std::uint64_t controlRound{};unsigned controlTable{};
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
    std::array<std::uint32_t,9> chips_{};
    unsigned count_{};
    bool public_{};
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
    void centeredText(std::string_view str,float cx,float cy,float size,unsigned tone,float maxWidth) {
        const auto width=std::min(textWidth(str,size),maxWidth);
        text(str,cx-width*.5f,cy,size,tone,maxWidth);
    }
    void keycap(std::string_view key,float x,float cy,float width,float s) {
        if(key.empty())return;
        // A second darker lower edge reads as a physical key; the glyph
        // group itself is centered within the top face, not the shadow.
        panel({x,cy-capHeight*.5f*s+2*s,width*s,capHeight*s},s,0);
        panel({x,cy-capHeight*.5f*s,width*s,capHeight*s},s,1);
        centeredText(key,x+width*.5f*s,cy,keyFont*s,2,(width-10.f)*s);
    }
    void drawOutcome(const State& v) {
        // Keep the last *settled* result visible while the next round opens.
        // Exact net/returned columns use the authoritative host aggregate,
        // never the bounded physical chip sprites.
        const bool compact=std::min(h_/900.f,w_/1100.f)<.95f;
        const auto rows=resultRows(v.lastResult,v.viewer,compact);
        const auto resultPanel=OutcomeLayout::make(w_,h_,rows.count);
        if(resultPanel.s>0) {
            const float rs=resultPanel.s,x=resultPanel.x,y=resultPanel.y;
            panel({x,y,resultPanel.w,resultPanel.h},rs);
            centeredText((v.publicTable?"R"+std::to_string(v.publicTable)+" / ":"")+"LAST RESULT: "+RouletteOutcome::pocketText(v.lastPocket),
                x+resultPanel.w*.5f,y+15*rs,16*rs,2,306*rs);
            if(!rows.count)centeredText(v.lastPocket>37?"Awaiting first settlement":v.lastResult.round?"No winning bets":"Player results unavailable",
                x+resultPanel.w*.5f,y+35*rs,13*rs,1,306*rs);
            else {
                text(rows.winners?"WINNERS":"NO WINNERS",x+12*rs,y+35*rs,12*rs,1,105*rs);
                text("NET",x+218*rs,y+35*rs,12*rs,1,92*rs,true);
                text("RETURNED",x+318*rs,y+35*rs,12*rs,1,94*rs,true);
                for(unsigned i=0;i<rows.count;++i) {
                    const auto& row=rows.rows[i];
                    const float ry=y+(55+20*i)*rs;
                    if(i==rows.winners && rows.winners) {
                        // Subtle separation for the viewer-only loss/no-bet row.
                        panel({x+12*rs,ry-11*rs,306*rs,1*rs},rs,1);
                    }
                    text(row.player,x+12*rs,ry,14*rs,i<rows.winners?0u:1u,105*rs);
                    text(row.net,x+218*rs,ry,14*rs,row.hasBet&&v.lastResult.players[row.peer].net()>0?2u:0u,92*rs,true);
                    text(row.returned,x+318*rs,ry,14*rs,0,94*rs,true);
                }
            }
        }
    }
#endif
public:
    explicit View(Caldera::Engine::Engine& engine,bool loadSelectorArt=true):engine_(engine) {
#ifdef POKER3D_SCREEN_SPRITES
        atlas_=engine_.addTexture(DecoHudArt::atlas);
        glyphs_=engine_.addTexture(DecoHudArt::glyphAtlas);
        skin_=engine_.addTexture("hud-inventory-reference.png");
        chips_.fill(INVALID_ID);
        if(loadSelectorArt) for(unsigned i=0;i<chips_.size();++i) chips_[i]=engine_.addTexture(RouletteSelector::icons[i]);
#endif
    }
    void clear() {
#ifdef POKER3D_SCREEN_SPRITES
        for(unsigned i=0;i<count_;++i)engine_.screenSprites().remove(id(i));
        count_=0;public_=false;
#endif
    }
    void clearPublic() {
#ifdef POKER3D_SCREEN_SPRITES
        if(public_)clear();
#endif
    }
    bool drawPublic(const HudViewport& vp,const RouletteOutcome::Last& last,unsigned pocket,unsigned table) {
#ifdef POKER3D_SCREEN_SPRITES
        if(!vp.valid() || !selectorReady() || pocket>37){clearPublic();return false;}
        State v{};v.lastResult=last;v.lastPocket=pocket;v.viewer=RouletteRound::SeatCount;v.publicTable=table;
        if(public_&&count_&&vp.width==w_&&vp.height==h_&&last_==v)return true;
        w_=vp.width;h_=vp.height;last_=v;
        const auto before=count_;count_=0;public_=true;
        drawOutcome(v);
        for(unsigned i=count_;i<before;++i)engine_.screenSprites().remove(id(i));
        return true;
#else
        (void)vp;(void)last;(void)pocket;(void)table;return false;
#endif
    }
    bool selectorReady() const {
#ifdef POKER3D_SCREEN_SPRITES
        return glyphs_!=INVALID_ID && skin_!=INVALID_ID && atlas_!=INVALID_ID;
#else
        return false;
#endif
    }
    ControlHit pickControl(const HudViewport& vp,float x,float y,unsigned table,std::uint64_t round) const {
#ifdef POKER3D_SCREEN_SPRITES
        if(!vp.valid()||!count_||public_||!last_.menu||last_.inventory||
           w_!=vp.width||h_!=vp.height)return {};
        auto hit=controlHit(controlDisplay(w_,h_,last_.menu,last_.wheel,last_.inventory,last_.result,
            last_.online,last_.betsOpen,last_.pending,RouletteSelector::affordable(0,last_.spendable)),x,y);
        if(last_.controlTable!=table||last_.controlRound!=round)hit.action=Control::None;
        return hit;
#else
        (void)vp;(void)x;(void)y;(void)table;(void)round;return {};
#endif
    }
    bool draw(const HudViewport& vp,const State& v) {
#ifdef POKER3D_SCREEN_SPRITES
        if(!vp.valid() || atlas_==INVALID_ID || glyphs_==INVALID_ID || skin_==INVALID_ID) {clear();return false;}
        if(v.inventory) {clear();return true;}
        if(!public_ && count_ && vp.width==w_ && vp.height==h_ && last_==v)return true;
        w_=vp.width;h_=vp.height;last_=v;public_=false;
        const auto before=count_;count_=0;
        const auto controls=controlDisplay(w_,h_,v.menu,v.wheel,v.inventory,v.result,v.online,v.betsOpen,v.pending,RouletteSelector::affordable(0,v.spendable));
        const auto& a=controls.a;
        const auto l=Layout::make(w_,h_);
        const float s=l.s;
        panel(l.status,s);
        text(v.detail.empty()?"AMERICAN ROULETTE":v.detail,l.status.x+23*s,l.status.y+25*s,15*s,1,252*s);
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
        drawOutcome(v);
        if(a.count && controls.scale>0.f) {
            const float cs=controls.scale;
            panel({controls.x,controls.y,controls.w,controls.h},cs);
            const float cy=controls.y+controls.h*.5f;
            auto x=controls.x+a.padding*cs;
            if(a.selected>0.f) {
                auto value=currency(v.chip);
                if(a.compact && v.chip>=1000 && v.chip%1000==0) value=std::to_string(v.chip/1000)+"K";
                text("Chip "+value,x,cy,18*cs,2,(a.selected-10.f)*cs);
                x+=a.selected*cs;
            }
            for(unsigned i=0;i<a.count;++i) {
                const auto& item=a.entries[i];
                if(v.menu && item.primary!=Control::None)
                    panel({x,cy-20*cs,(item.width-4)*cs,40*cs},cs);
                keycap(item.key,x,cy,item.keyWidth,cs);
                keycap(item.key2,x+(item.keyWidth+keyGap)*cs,cy,item.key2Width,cs);
                text(item.label,x+item.labelStart()*cs,cy,labelFont*cs,0,item.labelWidth()*cs);
                x+=item.width*cs;
            }
        }
        if(v.menu && !v.wheel) {
            const auto selector=RouletteSelector::Layout::make(w_,h_);
            panel({selector.band.x,selector.band.y,selector.band.w,selector.band.h},s);
            for(unsigned i=0;i<selector.cells.size();++i) {
                const auto c=selector.cells[i];
                const auto status=RouletteSelector::status(i,v.betsOpen,v.pending,v.spendable);
                const bool selected=RouletteRound::chipAmounts[i]==v.chip;
                panel({c.x,c.y,c.w,c.h},s,selected?1u:0u);
                const auto label=RouletteSelector::labels[i];
                const auto art=RouletteSelector::cellArt(c,s,status);
                if(chips_[i]!=INVALID_ID)
                    emit(chips_[i],{c.x+(c.w-art.iconSize)*.5f,c.y+art.iconTop,art.iconSize,art.iconSize},{0,0,1,1});
                centeredText(label,c.x+c.w*.5f,c.y+art.labelY,art.labelSize,status.empty()?(selected?2u:0u):1u,c.w-4.f);
                if(!status.empty()) centeredText(art.caption,c.x+c.w*.5f,c.y+art.statusY,art.statusSize,1,c.w-4.f);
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
