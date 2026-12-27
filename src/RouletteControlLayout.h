#pragma once
#include "DecoHudArt.h"
#include <algorithm>
#include <array>
#include <string_view>
namespace Poker3D::RouletteHud {
// Exact atlas advances prevent nominal font size from silently shrinking
// inside keycaps. Compact legends remain ASCII for the shipped glyph atlas.
inline constexpr float controlPadding=22.f, selectedWidth=132.f, capHeight=32.f,keyGap=4.f;
inline constexpr float keyFont=14.f,labelFont=16.f,minKeyPixels=12.f;
constexpr float textUnits(std::string_view text,float size) {
    float w=0.f;for(unsigned char c:text) w+=DecoHudArt::advance(c)*size/16.f;return w;
}
struct Action {
    std::string_view key,key2,label;
    float keyWidth{},key2Width{},width{},gap{},trailing{};
    constexpr float keysWidth() const {return keyWidth+(key2.empty()?0.f:keyGap+key2Width);}
    constexpr float labelStart() const {return keysWidth()+gap;}
    constexpr float labelWidth() const {return width-labelStart()-trailing;}
};
struct Actions {
    std::array<Action,5> entries{};
    unsigned count{};
    float width{},padding{},selected{};
    bool compact{};
};
constexpr Actions actions(bool menu,bool wheel,bool inventory,bool result,bool online,bool compact=false) {
    if(inventory)return {};
    Actions a{};a.compact=compact;a.padding=compact?10.f:controlPadding;
    a.selected=compact?96.f:selectedWidth;a.width=2*a.padding;
    const auto cap=[](std::string_view k){return k.empty()?0.f:std::max(28.f,textUnits(k,keyFont)+10.f);};
    const auto add=[&](std::string_view k,std::string_view k2,std::string_view label) {
        Action v{k,k2,label,cap(k),cap(k2),0.f,compact?8.f:10.f,compact?8.f:12.f};
        v.width=v.labelStart()+textUnits(label,labelFont)+v.trailing+1.f;
        a.entries[a.count++]=v;a.width+=v.width;
    };
    if(menu&&!wheel) {
        a.width+=a.selected;
        add("UP",compact?"DN":"DOWN","Value");
        add("LMB","","Add");
        add(compact?"BKSP":"BACKSPACE","","Undo");
        add("B","ESC","Relax");
    } else if(menu)add("B","ESC","Relax");
    else {
        add("B","",wheel?(compact?"Watch":"Watch wheel"):(compact?"Play":"Play roulette"));
        add("E","","Stand");
    }
    if(result&&!online)add("N","","Next");
    return a;
}
struct ControlDisplay {
    Actions a;
    float scale{},x{},y{},w{},h{};
};
inline ControlDisplay controlDisplay(int w,int h,bool menu,bool wheel,bool inventory,bool result,bool online) {
    const auto sceneScale=std::max(0.f,std::min(h/900.f,w/1100.f));
    // At supported 640x480+ choose the abbreviated row and scale it
    // independently from the felt selector. Keep y anchored to the
    // original scene-scale safe area instead of growing up over the felt.
    auto a=actions(menu,wheel,inventory,result,online,sceneScale<.95f);
    if(!a.count || w<=0 || h<=0)return {a};
    const float panelUnits=a.compact?52.f:60.f;
    const float y=h-152.f*sceneScale;
    const float minScale=minKeyPixels/keyFont;
    const float wanted=std::max(sceneScale,minScale);
    const float scale=std::max(0.f,std::min({wanted,(w-8.f)/a.width,(h-y-4.f)/panelUnits}));
    return {a,scale,(w-a.width*scale)*.5f,y,a.width*scale,panelUnits*scale};
}
}
