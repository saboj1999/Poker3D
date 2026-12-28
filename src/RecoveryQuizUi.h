#pragma once
#include "RecoveryQuizWire.h"
#include "HudViewport.h"
namespace Poker3D::RecoveryQuiz {
// Does not own any game clock, stake, or wallet. The active local modal only
// emits bounded command edges, and preserves real physical release through exit.
struct Input {bool permitted{},focused{},open{},close{},gift{},pointerNormal{},neutral{},click{};std::array<bool,4> keys{};int hit=-1;Tick now{};};
class Controller {
 bool open_{},fence_{},savedCaptured_{},wasOpen_{},wasClose_{},wasGift_{},wasClick_{};std::array<bool,4> held_{};
 std::optional<Wire::OwnView> own_;bool waiting_{};Tick now_{},receivedAt_{};
public:
 struct Result{bool consume{};std::optional<bool> capture;std::optional<Wire::Intent> intent;};
 bool open()const{return open_;}bool capture()const{return open_||fence_;}bool waiting()const{return waiting_;} bool savedCaptured()const{return savedCaptured_;}
 View view()const{auto v=own_?own_->view():View{};const auto elapsed=now_>=receivedAt_?now_-receivedAt_:0;if(own_&&v.phase!=Phase::Completed)v.remainingCooldown=unsigned(elapsed>=v.remainingCooldown?0:v.remainingCooldown-elapsed);return v;}
 void receive(Wire::OwnView state,Tick now=0){if(open_){own_=std::move(state);waiting_=false;receivedAt_=std::max(now,now_);}}
 void reset(){open_=false;fence_=true;own_.reset();waiting_=false;}
 Result update(Input i){now_=std::max(now_,i.now);Result r;const bool enter=i.open&&!wasOpen_,close=i.close&&!wasClose_,gift=i.gift&&!wasGift_,click=i.click&&!wasClick_;wasOpen_=i.open;wasClose_=i.close;wasGift_=i.gift;wasClick_=i.click;std::array<bool,4> edge{};for(unsigned k=0;k<4;++k){edge[k]=i.keys[k]&&!held_[k];held_[k]=i.keys[k];}
  if(open_&&(!i.focused||!i.permitted||close||(click&&i.hit==5)||enter)){r.intent=Wire::Intent{Wire::Action::Cancel};r.capture=savedCaptured_;reset();}
  else if(!open_&&!fence_&&i.focused&&i.permitted&&enter){open_=true;savedCaptured_=!i.pointerNormal;r.capture=false;r.intent=Wire::Intent{Wire::Action::Open};own_.reset();waiting_=true;}
  else if(open_&&!waiting_&&own_){const auto v=view();const auto source=own_->state;const bool elapsedReady=(source.phase==Phase::Ready||source.phase==Phase::Expired)&&source.remainingCooldown&&v.remainingCooldown==0;const bool elapsedQuestion=source.phase==Phase::Question&&source.remainingCooldown>cooldown-timeout&&v.remainingCooldown<=cooldown-timeout;if(elapsedReady||elapsedQuestion)r.intent=Wire::Intent{Wire::Action::Open};else if(v.phase==Phase::Ready){if(v.giftAvailable&&(gift||(click&&i.hit==4)))r.intent=Wire::Intent{Wire::Action::Gift};else if(!v.remainingCooldown)for(unsigned k=0;k<3;++k)if(edge[k]||(click&&i.hit==int(k))){r.intent=Wire::Intent{Wire::Action::Start,k};break;}}else if(v.phase==Phase::Question){for(unsigned k=0;k<4;++k)if(edge[k]||(click&&i.hit==int(k))){r.intent=Wire::Intent{Wire::Action::Answer,k,v.question,v.token};break;}}if(r.intent)waiting_=true;}
  r.consume=capture();if(fence_&&i.focused&&i.neutral&&!r.capture)fence_=false;return r;
 }
};
}
#ifdef POKER3D_SCREEN_HUD
#include "NeutralHud.h"
namespace Poker3D::RecoveryQuiz {
using Box=HudStyleLayout::Box;
struct Layout{Box body{};std::array<Box,6> boxes{};std::array<std::string,6> labels{};std::string text;bool visible{};};
inline Layout layout(int w,int h,bool deco,View v,bool waiting){Layout l;if(w<=0||h<=0)return l;l.visible=true;const bool question=v.phase==Phase::Question;
 l.text="WHITE HOUSE | SECOND CHANCE\n";if(waiting)l.text+="Checking with the room...";else if(question){l.text+="Question "+std::to_string(v.question)+" / "+std::to_string(v.count)+" | "+std::to_string(v.correct)+" correct | "+std::to_string(v.remainingCooldown>cooldown-timeout?v.remainingCooldown-(cooldown-timeout):0)+"s left\n"+std::string(v.prompt.text);for(unsigned i=0;i<4;++i)l.labels[i]=std::to_string(i+1)+"  "+std::string(v.prompt.choices[i]);}
 else if(v.phase==Phase::Completed&&!v.count)l.text+="WELCOME BACK\nOne-time gift received: "+std::to_string(v.reward)+" cash.\nClose and return for the quiz while eligible.";
 else if(v.phase==Phase::Completed)l.text+="QUIZ COMPLETE\n"+std::to_string(v.correct)+" of "+std::to_string(v.count)+" correct\nCash earned: "+std::to_string(v.reward)+"\nReturn later if your balance is below 1,000.";
 else if(v.phase==Phase::Ready){l.text+="Money + chips below 1,000. All games settled.\nNo wager. 20 / 30 / 40 cash per correct.\n5 min quiz / 10 min cooldown.";if(v.remainingCooldown)l.text+="\nNext quiz in "+std::to_string(v.remainingCooldown)+" seconds.";else {l.labels[0]="1  Easy | 5 questions | max 100";l.labels[1]="2  Medium | 10 questions | max 300";l.labels[2]="3  Hard | 15 questions | max 600";}if(v.giftAvailable)l.labels[4]="G  One-time gift: 100 cash";}
 else if(v.phase==Phase::Expired)l.text+="Attempt ended. No quiz reward credited.\nNext quiz in "+std::to_string(v.remainingCooldown)+" seconds.";
 else l.text+="Unavailable right now.\nTotal money and chips must be below 1,000.\nLeave all games and settle any held stakes.";
 l.labels[5]="Esc  Close";
 auto fit=[&](std::string_view text,float maximum,float hmax,float want){float width=0,longest=0;unsigned lines=1;for(char c:text)if(c=='\n'){longest=std::max(width,longest);width=0;++lines;}else width+=HudStyleLayout::advance(c,deco);const float dw=std::max(width,longest)+48,dh=HudStyleLayout::glyphHeight+44+(lines-1)*HudStyleLayout::lineAdvance;const float f=std::min({want,maximum/dw,hmax/dh});return Box{0,0,dw*f,dh*f,f};};
 const float want=std::max(.80f,HudViewport::scale(w,h)*1.3f);l.body=fit(l.text,w*.92f,h*.33f,want*1.26f);l.body.x=(w-l.body.w)*.5f;l.body.y=h*.11f;float y=l.body.y+l.body.h+h*.017f;unsigned nr=0;for(auto&s:l.labels)if(!s.empty())++nr;float maxH=std::min(h*.105f,(h*.91f-y)/std::max(1u,nr)-h*.012f);for(unsigned i=0;i<l.labels.size();++i){if(l.labels[i].empty())continue;l.boxes[i]=fit(l.labels[i],w*.85f,maxH,want);l.boxes[i].x=(w-l.boxes[i].w)*.5f;l.boxes[i].y=y;y+=l.boxes[i].h+h*.012f;}float uniform=0;for(unsigned i=0;i<5;++i)if(!l.labels[i].empty())uniform=std::max(uniform,l.boxes[i].w);for(unsigned i=0;i<5;++i)if(!l.labels[i].empty()){l.boxes[i].w=uniform;l.boxes[i].x=(w-uniform)*.5f;}return l;}
inline void draw(NeutralHud& hud,const Controller& c,const HudViewport& vp,bool show){for(unsigned i=0;i<6;++i)hud.remove("recovery."+std::to_string(i));hud.remove("recovery.body");if(!show||!c.open()||!vp.valid()){hud.draw(vp.width,vp.height,false);return;}auto l=layout(vp.width,vp.height,hud.usesDecoTypography(),c.view(),c.waiting());hud.setRuleBox("recovery.body",l.text,l.body,NeutralHud::Tone::Normal);for(unsigned i=0;i<6;++i)if(!l.labels[i].empty())hud.setRuleBox("recovery."+std::to_string(i),l.labels[i],l.boxes[i],i==4?NeutralHud::Tone::Emphasis:NeutralHud::Tone::Normal);hud.draw(vp.width,vp.height,true);}
}
#endif
