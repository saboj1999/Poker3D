#pragma once
#include "BarPintInteraction.h"
#include "NeutralHud.h"
#if defined(POKER3D_SCREEN_HUD) && defined(POKER3D_SCREEN_SPRITES)
namespace Poker3D::BarPint {
inline void drawPrompt(NeutralHud& hud,std::string_view text,const HudViewport& vp,bool ownsE=false) {
    if(text.empty()||!vp.valid()){hud.remove("bar.pint");return;}
    using namespace HudStyleLayout;
    // V006 is restored verbatim at normal sizes. Only an actual narrow
    // neutral-atlas fallback would otherwise lower glyphs below 12px.
    if(!hud.usesDecoTypography() && 48.f+textWidth(text,false)>(vp.width-8.f)/.75f){
        if(text=="Empty pint   |   WH IPA tap or return")text="Empty pint | Tap/return";
        else if(text=="F  Drink   |   Return at counter")text="F Drink | Return";
    }
    // NeutralHud explicit boxes use 24px horizontal / 22px vertical
    // text insets, rather than its ordinary label padding.
    const float dw=48.f+textWidth(text,hud.usesDecoTypography()),dh=44.f+glyphHeight+2.f;
    // Walking interaction, below the ordinary center targeting prompts. A
    // small viewport preserves legibility when the label fits; no huge strip.
    const float scale=std::min({1.0f,std::max(.80f,HudViewport::scale(vp.width,vp.height)),(vp.width-8.f)/dw,(vp.height-8.f)/dh});
    if(scale<=0){hud.remove("bar.pint");return;}
    const float w=dw*scale,h=dh*scale;
    const Box box{(vp.width-w)*.5f,std::clamp(vp.height*.66f-h*.5f,4.f,std::max(4.f,vp.height-h-4.f)),w,h,scale};
    hud.setRuleBox("bar.pint",std::string(text),box,NeutralHud::Tone::Normal);
    hud.setContextualPriority("bar.pint",ownsE,{"casino.door","craps.prompt","pinball.prompt","slots.prompt",
        "chess.prompt","casino.cards.prompt","roulette.enter","baccarat.prompt","blackjack.prompt",
        "room.cashier","room.prize","room.jukebox","recovery.hint","inventory.pickup","room.cat-pet"});
}
}
#endif
