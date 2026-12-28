#pragma once
#include "RecoveryQuizWire.h"
#include "HudViewport.h"
namespace Poker3D::RecoveryQuiz {
// Does not own any game clock, stake, or wallet. The active local modal only
// emits bounded command edges, and preserves real physical release through exit.
struct Input {bool permitted{},focused{},open{},close{},gift{},pointerNormal{},neutral{},click{};std::array<bool,4> keys{};int hit=-1;Tick now{};bool mayEnter=false;};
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
  else if(!open_&&!fence_&&i.focused&&i.permitted&&i.mayEnter&&enter){open_=true;savedCaptured_=!i.pointerNormal;r.capture=false;r.intent=Wire::Intent{Wire::Action::Open};own_.reset();waiting_=true;}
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
inline std::string clockText(unsigned sec){return std::to_string(sec/60)+":"+(sec%60<10?"0":"")+std::to_string(sec%60);}
inline std::string wrapQuestion(std::string_view text,unsigned maxChars){std::string out;unsigned count=0;while(!text.empty()){const auto pos=text.find(' ');const auto word=text.substr(0,pos);if(count&&count+1+word.size()>maxChars){out+='\n';count=0;}if(count){out+=' ';++count;}out+=word;count+=unsigned(word.size());if(pos==std::string_view::npos)break;text.remove_prefix(pos+1);}return out;}
inline Layout layout(int w,int h,bool deco,View v,bool waiting){
 Layout l;if(w<=0||h<=0)return l;l.visible=true;const bool question=!waiting&&v.phase==Phase::Question;
 const bool twoColumns=question&&w>=1000&&float(w)/h>=1.3f;
 const float content=std::min(w*.92f,std::max(w*.59f,h*.96f));
 l.text="WHITE HOUSE / BROKE? LOST?\n";
 if(waiting)l.text+="Checking with the room...";
 else if(question){const char* tier=v.count==15?"HARD":v.count==10?"MEDIUM":"EASY";const auto left=v.remainingCooldown>cooldown-timeout?v.remainingCooldown-(cooldown-timeout):0;
  l.text+=std::string(tier)+"  /  Question "+std::to_string(v.question)+" of "+std::to_string(v.count)+"\nCorrect: "+std::to_string(v.correct)+"  |  Time: "+clockText(left)+"\n\n"+wrapQuestion(v.prompt.text,w<850?47:65);
  for(unsigned i=0;i<4;++i)l.labels[i]=std::to_string(i+1)+".  "+std::string(v.prompt.choices[i]);
 }else if(v.phase==Phase::Completed&&!v.count)l.text+="WELCOME BACK\n\n100 CASH RECEIVED\nOne-time gift credited. Return to quiz if eligible.";
 else if(v.phase==Phase::Completed)l.text+="CHALLENGE COMPLETE\n\nCASH EARNED: "+std::to_string(v.reward)+"\n"+std::to_string(v.correct)+" of "+std::to_string(v.count)+" correct\nReturn when eligible after cooldown.";
 else if(v.phase==Phase::Ready){l.text+="Well, that was unfortunate. The House has questions.\nTake the quiz. Earn your way back.\nMoney + chips below 1,000. All stakes settled.\nNo wager. 5 min quiz / 10 min cooldown.";if(v.remainingCooldown)l.text+="\nNext quiz in "+clockText(v.remainingCooldown);else{l.labels[0]="1  EASY / 5 Questions / 20 each / Max 100";l.labels[1]="2  MEDIUM / 10 Questions / 30 each / Max 300";l.labels[2]="3  HARD / 15 Questions / 40 each / Max 600";}if(v.giftAvailable)l.labels[4]="G  ONE-TIME GIFT / 100 cash";}
 else if(v.phase==Phase::Expired)l.text+="ATTEMPT ENDED\nNo quiz reward credited.\nNext quiz in "+clockText(v.remainingCooldown);
 else l.text+="UNAVAILABLE RIGHT NOW\nMoney + chips must be below 1,000.\nLeave all games and settle any held stakes.";
 l.labels[5]="Esc  Close";
 const auto dimensions=[&](std::string_view text){float width=0,longest=0;unsigned lines=1;for(char c:text)if(c=='\n'){longest=std::max(longest,width);width=0;++lines;}else width+=HudStyleLayout::advance(c,deco);return std::array<float,2>{std::max(width,longest)+48, HudStyleLayout::glyphHeight+44+(lines-1)*HudStyleLayout::lineAdvance};};
 const float want=std::max(.88f,HudViewport::scale(w,h)*1.5f),gap=std::min(16.f,h*.020f);
 const auto bd=dimensions(l.text);const float bs=std::min({want*1.24f,content/bd[0],h*.37f/bd[1]});
 l.body={(w-content)*.5f,h*.075f,content,bd[1]*bs,bs};float y=l.body.y+l.body.h+gap;
 unsigned cards=0;for(unsigned i=0;i<5;++i)cards+=!l.labels[i].empty();const unsigned rows=twoColumns?2:cards;const float cw=twoColumns?(content-gap)*.5f:content;
 const float closeW=std::min(content*.55f,240.f*std::max(1.f,want));const float available=std::max(1.f,h*.91f-y-(rows+1)*gap);
 float rowScale=want;const float maxRowH=std::min(h*.12f,available/std::max(1u,rows+1));
 for(unsigned i=0;i<6;++i)if(!l.labels[i].empty()){auto d=dimensions(l.labels[i]);rowScale=std::min({rowScale,(i==5?closeW:cw)/d[0],maxRowH/d[1]});}
 const float rowH=(HudStyleLayout::glyphHeight+44)*rowScale;
 for(unsigned i=0;i<5;++i)if(!l.labels[i].empty()){const unsigned index=i;float x=(w-content)*.5f;if(twoColumns)x+=(index%2)*(cw+gap);l.boxes[i]={x,y,cw,rowH,rowScale};if(!twoColumns||index%2==1)y+=rowH+gap;}
 l.boxes[5]={(w-closeW)*.5f,y,closeW,rowH,rowScale};return l;
}
inline void draw(NeutralHud& hud,const Controller& c,const HudViewport& vp,bool show){for(unsigned i=0;i<6;++i)hud.remove("recovery."+std::to_string(i));hud.remove("recovery.body");if(!show||!c.open()||!vp.valid()){hud.draw(vp.width,vp.height,false);return;}auto l=layout(vp.width,vp.height,hud.usesDecoTypography(),c.view(),c.waiting());hud.setRuleBox("recovery.body",l.text,l.body,NeutralHud::Tone::Normal);for(unsigned i=0;i<6;++i)if(!l.labels[i].empty())hud.setRuleBox("recovery."+std::to_string(i),l.labels[i],l.boxes[i],i==4?NeutralHud::Tone::Emphasis:NeutralHud::Tone::Normal);hud.draw(vp.width,vp.height,true);}
}
#endif
