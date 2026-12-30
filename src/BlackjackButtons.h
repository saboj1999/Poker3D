#pragma once
#include "BlackjackStake.h"
#include <array>
#include <optional>
#include <string>
#include <algorithm>
#include <cstdint>
#ifdef POKER3D_SCREEN_HUD
#include "NeutralHud.h"
#include "RouletteSelectorLayout.h"
#endif
namespace Poker3D::BlackjackButtons {
enum class Action : unsigned { Deal, Lower, Raise, Max, Hit, Stand, Double, Split, Preset10,Preset50,Preset100,Preset200,Preset300,Preset400,Preset500,Preset1000,Count };
inline constexpr int presetAmount(Action a){auto i=unsigned(a);return i>=unsigned(Action::Preset10)&&i<unsigned(Action::Count)?BlackjackStake::presets[i-unsigned(Action::Preset10)]:0;}
inline std::string fallbackBetText(bool ok,int stake,std::string blocked){return ok?" | D: Deal "+std::to_string(stake)+" | Up/Dn: value, End: max":" | "+blocked;}
struct State {
 bool playing{},betting{}; unsigned legal{}; int stake{},cap{}; std::uint64_t beat{};
 bool enabled(Action a)const{
  if(playing){auto i=unsigned(a);return i>=unsigned(Action::Hit)&&i<unsigned(Action::Preset10)&&(legal&(1u<<(i-unsigned(Action::Hit))));}
  if(!betting)return false;const int amount=presetAmount(a);if(amount)return amount<=cap;
  switch(a){case Action::Deal:return BlackjackStake::preset(stake)&&stake<=cap;case Action::Lower:case Action::Raise:case Action::Max:return cap>=BlackjackStake::defaultBet;default:return false;}
 }
 bool matches(Action a,const State& previous)const{return enabled(a)&&previous.enabled(a)&&playing==previous.playing&&betting==previous.betting&&beat==previous.beat&&((a!=Action::Deal&&a!=Action::Max)||(stake==previous.stake&&cap==previous.cap));}
};
class KeyboardFence {
 bool waiting_{};
public:
 bool update(bool active,bool allNeutral){if(!active){waiting_=true;return false;} if(waiting_){if(allNeutral)waiting_=false;return false;}return true;}
};
class Pointer {
 bool wasDown_{},wasPointer_{};
public:
 bool update(bool rawDown,bool pointer,bool focused) {
  bool edge=rawDown&&!wasDown_&&pointer&&wasPointer_&&focused;
  wasDown_=rawDown;wasPointer_=pointer&&focused;return edge;
 }
};
#ifdef POKER3D_SCREEN_HUD
using Box=HudStyleLayout::Box;
struct Button{Action action{};Box box{},labelBox{},iconBox{};std::string label;bool enabled{},selected{},compactLabel{};int amount{};};
struct Layout {
 std::array<Button,9> buttons{};
 unsigned count{};bool visible{},hint{};Box hintBox{};std::string hintText;
 static Layout make(const State& state,int w,int h,bool deco,Box exclude={},bool chipArt=true){
  Layout result;if(w<=0||h<=0||(!state.playing&&!state.betting))return result;
  result.visible=true;result.count=state.playing?4:9;
  const bool compact=w<900 || float(w)/h<1.2f;
  const unsigned cols=state.playing?(compact?2:4):(compact?3:9),rows=(result.count+cols-1)/cols;
  const float gap=std::max(4.f,std::min(10.f,w*.012f));
  float longest=0.f;
  for(unsigned i=0;i<result.count;++i){
   auto& b=result.buttons[i];
   if(state.playing){constexpr std::array a{Action::Hit,Action::Stand,Action::Double,Action::Split};constexpr std::array l{"H Hit","S Stand","D Double","P Split"};b.action=a[i];b.label=l[i];}
   else if(i<BlackjackStake::presets.size()){b.action=static_cast<Action>(unsigned(Action::Preset10)+i);b.amount=presetAmount(b.action);b.label=std::to_string(b.amount);b.selected=state.stake==b.amount;}
   else{b.action=Action::Deal;b.label="D Deal";}
   b.enabled=state.enabled(b.action);if(!b.enabled){if(!state.playing&&b.action==Action::Deal)b.label="Deal off";else b.label+=state.playing?" (off)":" off";}
   longest=std::max(longest,HudStyleLayout::textWidth(b.label,deco));
  }
  result.hint=state.betting;result.hintText=state.stake?"Bet total: "+std::to_string(state.stake)+" | Up/Dn value | End max":"No affordable preset | Minimum 10";
  const bool compactChips=state.betting&&chipArt&&compact;
  const float fullLabelH=HudStyleLayout::glyphHeight+44.f,labelH=compactChips?24.f:fullLabelH;
  const float iconH=state.betting&&chipArt?44.f:0.f;
  const float designW=std::max(state.betting?88.f:0.f,longest+48.f),designH=state.playing?HudStyleLayout::glyphHeight+32.f:labelH+iconH;
  const float want=std::max(.80f,HudViewport::scale(w,h)*1.15f);
  const float maxGroupH=h*(state.betting?(compact?.36f:.22f):.19f);
  const float scale=std::min({want,(w*(state.betting?.90f:.88f)-(cols-1)*gap)/(cols*designW),(maxGroupH-(rows-1)*gap)/(rows*designH)});
  if(scale<=0){result.visible=false;return result;}
  float bw=designW*scale,bh=designH*scale;const float groupW=cols*bw+(cols-1)*gap,groupH=rows*bh+(rows-1)*gap;
  float x=(w-groupW)*.5f,y=h*.79f-groupH;
  const float hintH=fullLabelH*scale,top=y-(result.hint?hintH+gap:0.f);
  if(exclude.w>0&&exclude.h>0&&x<exclude.x+exclude.w+gap&&x+groupW>exclude.x-gap&&top<exclude.y+exclude.h+gap&&y+groupH>exclude.y-gap){
   const float right=exclude.x+exclude.w+gap;if(right+groupW<w-gap)x=right;else y=exclude.y-gap-groupH;
  }
  if(result.hint){const float hw=std::min(groupW,(HudStyleLayout::textWidth(result.hintText,deco)+48.f)*scale);const float hs=std::min(scale,hw/(HudStyleLayout::textWidth(result.hintText,deco)+48.f));result.hintBox={x+(groupW-hw)*.5f,y-gap-fullLabelH*hs,hw,fullLabelH*hs,hs};}
  for(unsigned i=0;i<result.count;++i){
   auto& b=result.buttons[i];const float bx=x+(i%cols)*(bw+gap),by=y+(i/cols)*(bh+gap);
   b.box={bx,by,bw,bh,scale};b.labelBox=b.box;
   if(b.amount&&chipArt){b.compactLabel=compactChips;b.iconBox={bx+(bw-44.f*scale)*.5f,by,44.f*scale,iconH*scale,scale};b.labelBox={bx,by+iconH*scale,bw,labelH*scale,scale};}
   else if(state.betting&&chipArt){const float dh=std::min(bh,fullLabelH*scale);b.labelBox={bx,by+(bh-dh)*.5f,bw,dh,scale};b.box=b.labelBox;}
  }
  return result;
 }
 std::optional<Action> hit(float x,float y)const{
  if(visible)for(unsigned i=0;i<count;++i){const auto& b=buttons[i];if(b.enabled&&b.box.contains(x,y))return b.action;}
  return {};
 }
};
inline void draw(NeutralHud& hud,const Layout& layout,int w,int h){
 using Tone=NeutralHud::Tone;
 for(unsigned i=0;i<layout.buttons.size();++i){auto key="bj.button."+std::to_string(i);if(layout.visible&&i<layout.count&&!layout.buttons[i].compactLabel){const auto& b=layout.buttons[i];hud.setRuleBox(key,b.label,b.labelBox,b.enabled?(b.selected?Tone::Emphasis:Tone::Normal):Tone::Muted,true);}else hud.remove(key);}
 if(layout.hint)hud.setRuleBox("bj.button.hint",layout.hintText,layout.hintBox,Tone::Muted,true);else hud.remove("bj.button.hint");
 hud.draw(w,h,layout.visible);
}
#ifdef POKER3D_SCREEN_SPRITES
class PresetArt {
 Caldera::Engine::Engine& engine_;std::array<std::uint32_t,5> chips_{};std::uint32_t glyphs_=INVALID_ID;
 static std::string id(unsigned i,unsigned j){return "bj.preset.icon."+std::to_string(i)+"."+std::to_string(j);}
 static std::string labelId(unsigned i,unsigned j){return "bj.preset.label."+std::to_string(i)+"."+std::to_string(j);}
public:
 explicit PresetArt(Caldera::Engine::Engine& e):engine_(e){glyphs_=engine_.addTexture(DecoHudArt::glyphAtlas);for(unsigned i=0;i<chips_.size();++i)chips_[i]=engine_.addTexture(RouletteSelector::icons[std::array<unsigned,5>{2,4,5,6,7}[i]]);}
 bool ready()const{return glyphs_!=INVALID_ID&&std::all_of(chips_.begin(),chips_.end(),[](auto id){return id!=INVALID_ID;});}
 void draw(const Layout& l){
  for(unsigned i=0;i<BlackjackStake::presets.size();++i){for(unsigned j=0;j<4;++j)engine_.screenSprites().remove(id(i,j));for(unsigned j=0;j<12;++j)engine_.screenSprites().remove(labelId(i,j));}
  if(!l.visible||!ready())return;
  for(unsigned i=0;i<l.count;++i){
   const auto& b=l.buttons[i];if(!b.amount||b.iconBox.w<=0)continue;
   const unsigned texture=b.amount==10?0:b.amount==50?1:b.amount==500?3:b.amount==1000?4:2;
   const unsigned count=b.amount>=200&&b.amount<=400?unsigned(b.amount/100):1;
   const float size=b.iconBox.h*(count>1?.74f:.94f),step=(b.iconBox.h-size)/std::max(1u,count-1);
   for(unsigned j=0;j<count;++j){const float shift=step*j;engine_.screenSprites().set(id(i,j),{chips_[texture],HudAnchor::TopLeft,b.iconBox.x+(b.iconBox.w-size)*.5f-shift*.20f,b.iconBox.y+shift,size,size,0,0,1,1});}
   if(b.compactLabel){
    const auto label=b.selected?b.label+" *":b.label;float width=0;for(unsigned char c:label)width+=DecoHudArt::advance(c);
    const float s=std::min(b.labelBox.scale,b.labelBox.w/std::max(1.f,width));const float glyph=16.f*s;
    float x=b.labelBox.x+(b.labelBox.w-width*s)*.5f;const float y=b.labelBox.y+(b.labelBox.h-glyph)*.5f+DecoHudArt::opticalY*s;
    unsigned j=0;for(unsigned char c:label){if(c!=' '){const auto uv=DecoHudArt::inkGlyph(c,b.enabled?(b.selected?2u:0u):1u);engine_.screenSprites().set(labelId(i,j++),{glyphs_,HudAnchor::TopLeft,x,y,DecoHudArt::inkWidth(c)*s,glyph,uv.u,uv.v,uv.u1,uv.v1});}x+=DecoHudArt::advance(c)*s;}
   }
  }
 }
};
#endif
#endif
}
