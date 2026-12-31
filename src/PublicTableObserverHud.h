#pragma once
#include "PublicTableObserver.h"
#include "NeutralHud.h"
#include "PlayerMapV004.h"
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
namespace Poker3D::PublicTableObserver {
inline constexpr std::array<const char*,3> keys{"observer.title","observer.seats","observer.summary"};
inline void clear(NeutralHud& hud){for(const auto* k:keys)hud.remove(k);}
struct HudRow {std::string text; HudStyleLayout::Box box{}; NeutralHud::Tone tone{};};
inline std::optional<std::array<HudRow,3>> rows(const Nearby& n,int width,int height,bool deco,bool mini){
    using Tone=NeutralHud::Tone;
    if(width<640||height<360)return {};
    std::array<HudRow,3> out{{{caption(n),{},Tone::Emphasis},{seatLine(n.view),{},Tone::Normal},{n.view.summary,{},Tone::Muted}}};
    float maxText=0;
    for(const auto& r:out)maxText=std::max(maxText,HudStyleLayout::textWidth(r.text,deco));
    const float scale=std::min(std::max(.75f,HudViewport::scale(width,height)),(width-20.f)/(maxText+48.f));
    if(scale<.75f)return {}; // 12 physical px minimum; no clipped unreadable observer text
    const float centerY=height*.5f;
    const float firstY=centerY-164.f*scale;
    const auto miniBox=mini?PlayerMapV004::miniBounds(width,height):PlayerMapV004::Rect{};
    for(unsigned i=0;i<out.size();++i){
        auto& r=out[i];if(r.text.empty())continue;
        const float w=(HudStyleLayout::textWidth(r.text,deco)+48.f)*scale;
        r.box={(width-w)*.5f,firstY+float(i)*52.f*scale,w,48.f*scale,scale};
        const auto b=r.box;
        if(b.y<4.f||b.x<4.f||b.x+b.w>width-4.f||b.y+b.h>centerY||
           PlayerMapV004::intersects({b.x,b.y,b.w,b.h},miniBox))return {};
    }
    return out;
}
inline bool draw(NeutralHud& hud,const Nearby& n,int w,int h,bool mini){
    const auto layout=rows(n,w,h,hud.usesDecoTypography(),mini);
    if(!layout){clear(hud);return false;}
    for(unsigned i=0;i<keys.size();++i){
        const auto& r=(*layout)[i];
        if(r.text.empty())hud.remove(keys[i]);
        else hud.setRuleBox(keys[i],r.text,r.box,r.tone);
    }
    return true;
}
}
#endif
