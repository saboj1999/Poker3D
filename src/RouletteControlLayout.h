#pragma once
#include "DecoHudArt.h"
#include <algorithm>
#include <array>
#include <string_view>
#include <cmath>
namespace Poker3D::RouletteHud {
// Exact atlas advances prevent nominal font size from silently shrinking
// inside keycaps. Compact legends remain ASCII for the shipped glyph atlas.
inline constexpr float controlPadding=22.f, selectedWidth=132.f, capHeight=32.f,keyGap=4.f;
inline constexpr float keyFont=14.f,labelFont=16.f,minKeyPixels=12.f;
constexpr float textUnits(std::string_view text,float size) {
    float w=0.f;for(unsigned char c:text) w+=DecoHudArt::advance(c)*size/16.f;return w;
}
enum class Control { None, SizeUp, SizeDown, MaxChip, Undo, Relax, Leave, Next, Focus };
struct ControlHit {bool consumed{};Control action=Control::None;};
struct Action {
    Control primary{},secondary{};
    std::string_view key,key2,label;
    float keyWidth{},key2Width{},width{},gap{},trailing{};
    constexpr float keysWidth() const {return keyWidth+(key2.empty()?0.f:keyGap+key2Width);}
    constexpr float labelStart() const {return keysWidth()+gap;}
    constexpr float labelWidth() const {return width-labelStart()-trailing;}
};
struct Actions {
    std::array<Action,6> entries{};
    unsigned count{};
    float width{},padding{},selected{};
    bool compact{};
};
constexpr Actions actions(bool menu,bool wheel,bool inventory,bool result,bool online,bool compact=false,bool betsOpen=true,bool pending=false,bool canChoose=true) {
    if(inventory)return {};
    Actions a{};a.compact=compact;a.padding=compact?10.f:controlPadding;
    // Compact already displays the selected physical chip in the adjacent selector.
    a.selected=compact?0.f:selectedWidth;a.width=2*a.padding;
    const auto cap=[](std::string_view k){return k.empty()?0.f:std::max(28.f,textUnits(k,keyFont)+10.f);};
    const auto add=[&](Control primary,Control secondary,std::string_view k,std::string_view k2,std::string_view label) {
        Action v{primary,secondary,k,k2,label,cap(k),cap(k2),0.f,compact?8.f:10.f,compact?8.f:12.f};
        v.width=v.labelStart()+textUnits(label,labelFont)+v.trailing+1.f;
        a.entries[a.count++]=v;a.width+=v.width;
    };
    if(menu) {
        if(!wheel && betsOpen && !result && !pending) {
            if(canChoose) {
                a.width+=a.selected;
                add(Control::SizeUp,Control::SizeDown,"UP",compact?"DN":"DOWN",compact?"Size":"Chip size");
                add(Control::None,Control::None,"LMB","","Add");
            } else a.selected=0.f;
            add(Control::Undo,Control::None,compact?"BKSP":"BACKSPACE","","Undo");
            // Not a max wager: the highest affordable existing denomination.
            if(canChoose)add(Control::MaxChip,Control::None,"","","Max chip");
        } else a.selected=0.f;
        add(Control::Relax,Control::None,"B","ESC",compact?"Back":"Seat view");
        add(Control::Leave,Control::None,"E","","Leave");
    } else {
        a.selected=0.f;
        add(Control::Focus,Control::None,"B","",wheel?(compact?"Watch":"Watch wheel"):(compact?"Play":"Focus"));
        add(Control::Leave,Control::None,"E","","Leave");
    }
    if(result&&!online&&menu)add(Control::Next,Control::None,"N","",compact?"Next":"Next round");
    return a;
}
struct ControlDisplay {
    Actions a;
    float scale{},x{},y{},w{},h{};
};
inline ControlDisplay controlDisplay(int w,int h,bool menu,bool wheel,bool inventory,bool result,bool online,bool betsOpen=true,bool pending=false,bool canChoose=true) {
    const auto sceneScale=std::max(0.f,std::min(h/900.f,w/1100.f));
    // At supported 640x480+ choose the abbreviated row and scale it
    // independently from the felt selector. Keep y anchored to the
    // original scene-scale safe area instead of growing up over the felt.
    auto a=actions(menu,wheel,inventory,result,online,sceneScale<.95f,betsOpen,pending,canChoose);
    if(!a.count || w<=0 || h<=0)return {a};
    const float panelUnits=a.compact?52.f:60.f;
    const float y=h-152.f*sceneScale;
    const float minScale=minKeyPixels/keyFont;
    const float wanted=std::max(sceneScale,minScale);
    const float scale=std::max(0.f,std::min({wanted,(w-8.f)/a.width,(h-y-4.f)/panelUnits}));
    return {a,scale,(w-a.width*scale)*.5f,y,a.width*scale,panelUnits*scale};
}

// Pointer rectangles come from the exact rendered strip. Blank padding,
// passive LMB instruction and labels consume clicks; never fall through to felt.
inline ControlHit controlHit(const ControlDisplay& row,float x,float y) {
    if(!std::isfinite(x)||!std::isfinite(y)||row.scale<=0.f||
       x<row.x||x>=row.x+row.w||y<row.y||y>=row.y+row.h)return {};
    const float q=(x-row.x)/row.scale;
    const float dy=std::abs(y-(row.y+row.h*.5f))/row.scale;
    float at=row.a.padding+row.a.selected;
    for(unsigned i=0;i<row.a.count;++i) {
        const auto& item=row.a.entries[i];
        if(q>=at&&q<at+item.width) {
            if(item.secondary!=Control::None) {
                if(dy>=capHeight*.5f)return {true,Control::None};
                if(q<at+item.keyWidth)return {true,item.primary};
                if(q>=at+item.keyWidth+keyGap&&q<at+item.keysWidth())return {true,item.secondary};
                return {true,Control::None};
            }
            return {true,(dy<20.f&&q<at+item.width-4.f)?item.primary:Control::None};
        }
        at+=item.width;
    }
    return {true,Control::None};
}
}
