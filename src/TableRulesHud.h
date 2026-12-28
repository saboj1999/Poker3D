#pragma once
#include "TableRules.h"
#ifdef POKER3D_SCREEN_HUD
#include "NeutralHud.h"
namespace Poker3D::TableRules {
using Box=HudStyleLayout::Box;
struct Layout{
 Box open{},body{},prev{},next{},close{};
 std::string bodyText;
 std::array<std::string,4> labels{"RULES [F7] | Hold Alt: cursor","Prev [Left]","Next [Right]","Close [Esc]"};
 static Layout make(int w,int h,bool deco,Game g,unsigned page){
  Layout x; if(w<=0||h<=0)return x;
  const auto& p=pages(g);page=std::min(page,unsigned(p.size()-1));
  x.bodyText=std::string(label(g))+" | BEGINNER RULES "+std::to_string(page+1)+"/"+std::to_string(p.size())+"\n"+std::string(p[page])+(g==Game::Craps?"\nRead only. No roll or bet while reading.":"\nGame continues while you read. No actions here.");
  auto measure=[&](std::string_view str,float maximum,float hmax,float wanted){
   float width=0.f,longest=0.f;unsigned count=1;
   for(char c:str)if(c=='\n'){longest=std::max(longest,width);width=0;count++;}else width+=HudStyleLayout::advance(c,deco);
   const float dw=std::max(longest,width)+2*24.f,dh=HudStyleLayout::glyphHeight+2*22.f+(count-1)*HudStyleLayout::lineAdvance;
   const float s=std::min({wanted,maximum/dw,hmax/dh});return Box{0,0,dw*s,dh*s,s};
  };
  const float wanted=std::max(.90f,HudViewport::scale(w,h)*1.25f);
  if(g==Game::Craps)x.labels[0]="RULES [F7 / R] | Hold Alt";
  x.open=measure(x.labels[0],w*.58f,h*.16f,wanted*.85f);
  x.open.x=(w-x.open.w)*.5f;x.open.y=h*.14f;
  // Avoid existing center-top Leave/roulette result labels even at portrait
  // or letterboxed scales where their anchored y is not a percentage.
  const auto topStatus=HudStyleLayout::box("Leave after hand",HudAnchor::Center,0,-470,w,h,0,deco);
  if(x.open.y<topStatus.y+topStatus.h+6 && x.open.y+x.open.h>topStatus.y-6)
    x.open.y=topStatus.y+topStatus.h+8;
  // Poker's completed award overlay occupies the upper center and may span
  // many rows. Use the empty left flank of its bottom utility strip instead;
  // the entire result remains visible even for all ten awards.
  if(g==Game::Craps){
   // Standing status and selection are left-anchored. Use central clearance.
   x.open.x=std::min(float(w)-x.open.w-6.f,(w-x.open.w)*.5f+w*.055f);
  }
  if(g==Game::Poker){
   x.labels[0]="Rules [F7] / Hold Alt";
   const auto row=PokerStripLayout::scale(w,h);
   if(g==Game::Craps)x.labels[0]="RULES [F7 / R] | Hold Alt";
  x.open=measure(x.labels[0],w*.21f,PokerStripLayout::rowHeight*row,row);
   x.open.x=12.f*row;
   x.open.y=float(h)-PokerStripLayout::utilityInset*row-x.open.h;
  }

  if(g==Game::Blackjack){
   // Larger compact Blackjack controls need a separate left row, rather
   // than competing for the same horizontal slot as gameplay actions.
   x.labels[0]="F7 Rules | Hold Alt";
   const auto row=BlackjackStripLayout::scale(w,h);
   x.open=measure(x.labels[0],w*.24f,PokerStripLayout::rowHeight*row,row);
   x.open.x=12.f*row;
   x.open.y=float(h)-(PokerStripLayout::actionInset+PokerStripLayout::rowHeight+12.f)*row-x.open.h;
  }
  x.body=measure(x.bodyText,w*.94f,h*(g==Game::Craps?.53f:.57f),wanted*1.25f);
  x.body.x=(w-x.body.w)*.5f;x.body.y=(h-x.body.h)*.42f;
  x.prev=measure(x.labels[1],w*.27f,h*.13f,wanted);
  x.next=measure(x.labels[2],w*.27f,h*.13f,wanted);
  x.close=measure(x.labels[3],w*.34f,h*.13f,wanted);
  const float gap=std::min(18.f,w*.025f), total=x.prev.w+x.next.w+x.close.w+2*gap;
  const float y=std::min(h*.86f-std::max({x.prev.h,x.next.h,x.close.h}),x.body.y+x.body.h+gap);
  x.prev.x=(w-total)*.5f;x.prev.y=y;
  x.next.x=x.prev.x+x.prev.w+gap;x.next.y=y;
  x.close.x=x.next.x+x.next.w+gap;x.close.y=y;
  return x;
 }
};
inline void draw(NeutralHud& hud,const Controller& c,const HudViewport& vp,bool visible){
 const auto clear=[&]{for(const char* k:{"rules.open","rules.body","rules.prev","rules.next","rules.close"})hud.remove(k);};
 if(!visible||!c.seat()||!vp.valid()){clear();hud.draw(vp.width,vp.height,false);return;}
 auto l=Layout::make(vp.width,vp.height,hud.usesDecoTypography(),c.seat()->game,c.page());
 using Tone=NeutralHud::Tone;
 if(c.open()){
  hud.remove("rules.open");hud.setRuleBox("rules.body",std::move(l.bodyText),l.body,Tone::Normal);
  hud.setRuleBox("rules.prev",l.labels[1],l.prev,Tone::Normal);
  hud.setRuleBox("rules.next",l.labels[2],l.next,Tone::Normal);
  hud.setRuleBox("rules.close",l.labels[3],l.close,Tone::Normal);
 }else{
  for(const char* k:{"rules.body","rules.prev","rules.next","rules.close"})hud.remove(k);
  hud.setRuleBox("rules.open",l.labels[0],l.open,Tone::Normal);
 }
 hud.draw(vp.width,vp.height,true);
}
}
#endif
