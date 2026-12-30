#pragma once
#include "ArcadeScoreUi.h"
#ifdef POKER3D_SCREEN_HUD
#include "NeutralHud.h"
namespace Poker3D::ArcadeHighScores {
inline HudStyleLayout::Box scoreBox(std::string_view text,int w,int h,bool deco){if(w<=0||h<=0||text.empty())return{};auto b=HudStyleLayout::box(text,HudAnchor::Center,0,0,w,h,0,deco);if(b.scale<=0)return{};float dw=b.w/b.scale,dh=b.h/b.scale;float s=std::min({std::max(b.scale,2.20f),float(w)*.90f/dw,float(h)*.88f/dh});return {(w-dw*s)*.5f,(h-dh*s)*.5f,dw*s,dh*s,s};}
inline void drawScorePanel(NeutralHud& hud,ScorePanel const& p,int w,int h){if(!p.capture){hud.remove("pinball.highscores");return;}auto box=scoreBox(p.text,w,h,hud.usesDecoTypography());hud.setRuleBox("pinball.highscores",p.text,box,NeutralHud::Tone::Normal);}
}
#endif
