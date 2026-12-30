#pragma once
#include "RecoveryQuizWire.h"
#include "HudViewport.h"
namespace Poker3D::RecoveryQuiz {
#if defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
inline constexpr std::array studyPages{
#include "../tests/RecoveryV006SyntheticNotes.inl"
};
#endif
constexpr bool notesReadable(Phase p){return p!=Phase::Question;}
// Does not own any game clock, stake, or wallet. The active local modal only
// emits bounded command edges, and preserves real physical release through exit.
struct Input {bool permitted{},focused{},open{},close{},gift{},pointerNormal{},neutral{},click{};std::array<bool,4> keys{};int hit=-1;Tick now{};bool mayEnter=false;bool study{},prev{},next{};};
class Controller {
 bool open_{},fence_{},savedCaptured_{},wasOpen_{},wasClose_{},wasGift_{},wasClick_{},wasStudy_{},wasPrev_{},wasNext_{},reading_{};unsigned page_{};std::array<bool,4> held_{};
 std::optional<Wire::OwnView> own_;bool waiting_{};Tick now_{},receivedAt_{};
#if defined(POKER3D_RECOVERY_V006_RUNTIME)
 std::uint64_t session_{};std::uint32_t sequence_{};
#endif
public:
 struct Result{bool consume{};std::optional<bool> capture;std::optional<Wire::Intent> intent;};
#if defined(POKER3D_RECOVERY_V006_RUNTIME)
 // Neutral input transfer from the closed Impossible menu. A read-only
 // initial Notes(0) earns a host-issued session in exactly one request;
 // later page requests still require that authenticated nonce and sequence.
 std::optional<Result> beginNotesHandoff(bool savedCaptured){
  if(open_||fence_)return {};
  open_=true;savedCaptured_=savedCaptured;own_.reset();waiting_=true;reading_=true;page_=0;session_=0;sequence_=1;
  Result r;r.consume=true;r.capture=false;r.intent=Wire::Intent{Wire::Action::Notes,0,0,0,0,1};return r;
 }
#endif
 bool open()const{return open_;}bool capture()const{return open_||fence_;}bool waiting()const{return waiting_;} bool savedCaptured()const{return savedCaptured_;} std::optional<unsigned> notesPage()const{return reading_?std::optional<unsigned>(page_):std::nullopt;}
 View view()const{auto v=own_?own_->view():View{};const auto elapsed=now_>=receivedAt_?now_-receivedAt_:0;if(own_&&v.phase!=Phase::Completed)v.remainingCooldown=unsigned(elapsed>=v.remainingCooldown?0:v.remainingCooldown-elapsed);return v;}
 void receive(Wire::OwnView state,Tick now=0,unsigned recipient=0){if(open_){
#if defined(POKER3D_RECOVERY_V006_RUNTIME)
  if(!Wire::accepts(state,recipient,session_,sequence_))return;session_=state.session;
  if(reading_&&state.note.empty())reading_=false;
#else
  (void)recipient;
#endif
  if(!notesReadable(state.state.phase))reading_=false;own_=std::move(state);waiting_=false;receivedAt_=std::max(now,now_);}}
 void reset(){open_=false;fence_=true;own_.reset();waiting_=false;reading_=false;page_=0;}
 Result update(Input i){now_=std::max(now_,i.now);Result r;const bool enter=i.open&&!wasOpen_,close=i.close&&!wasClose_,gift=i.gift&&!wasGift_,click=i.click&&!wasClick_,study=i.study&&!wasStudy_,prev=i.prev&&!wasPrev_,next=i.next&&!wasNext_;wasStudy_=i.study;wasPrev_=i.prev;wasNext_=i.next;wasOpen_=i.open;wasClose_=i.close;wasGift_=i.gift;wasClick_=i.click;std::array<bool,4> edge{};for(unsigned k=0;k<4;++k){edge[k]=i.keys[k]&&!held_[k];held_[k]=i.keys[k];}
  if(open_&&(!i.focused||!i.permitted||(!reading_&&(close||(click&&i.hit==5)))||enter)){r.intent=Wire::Intent{Wire::Action::Cancel};r.capture=savedCaptured_;reset();}
  else if(!open_&&!fence_&&i.focused&&i.permitted&&i.mayEnter&&enter){open_=true;
#if defined(POKER3D_RECOVERY_V006_RUNTIME)
   session_=0;sequence_=0;
#endif
   savedCaptured_=!i.pointerNormal;r.capture=false;r.intent=Wire::Intent{Wire::Action::Open};own_.reset();waiting_=true;}
#if defined(POKER3D_RECOVERY_V006_RUNTIME)
  else if(open_&&reading_){
   if(close||study||(click&&i.hit==5))reading_=false;
   else if(!waiting_&&own_){const auto v=view();if((prev||(click&&i.hit==0))&&page_>0){--page_;r.intent=Wire::Intent{Wire::Action::Notes,page_};}
    else if((next||(click&&i.hit==1))&&page_+1<v.notesCount){++page_;r.intent=Wire::Intent{Wire::Action::Notes,page_};}}
  }
  else if(open_&&!waiting_&&own_){const auto v=view(),source=own_->state;const bool elapsedQuestion=source.phase==Phase::Question&&source.remainingCooldown>cooldown-timeout&&v.remainingCooldown<=cooldown-timeout;
   if(v.notesCount&&notesReadable(v.phase)&&(study||(click&&i.hit==3))){reading_=true;page_=0;r.intent=Wire::Intent{Wire::Action::Notes,0};}
   else if(elapsedQuestion)r.intent=Wire::Intent{Wire::Action::Open};
   else if(v.phase==Phase::Ready){if(v.giftAvailable&&(gift||(click&&i.hit==4)))r.intent=Wire::Intent{Wire::Action::Gift};else for(unsigned k=0;k<3;++k)if(edge[k]||(click&&i.hit==int(k))){r.intent=Wire::Intent{Wire::Action::Start,k};break;}}
   else if(v.phase==Phase::Completed||v.phase==Phase::Expired){if(edge[0]||(click&&i.hit==0))r.intent=Wire::Intent{Wire::Action::Continue};}
   else if(v.phase==Phase::Question){for(unsigned k=0;k<4;++k)if(edge[k]||(click&&i.hit==int(k))){r.intent=Wire::Intent{Wire::Action::Answer,k,v.question,v.token};break;}}
  }
  if(r.intent){if(sequence_==UINT32_MAX){r.intent.reset();r.capture=savedCaptured_;reset();}else {r.intent->session=session_;r.intent->sequence=++sequence_;waiting_=true;}}
#else
  else if(open_&&reading_){if(close||study||(click&&i.hit==5))reading_=false;else if((prev||(click&&i.hit==0))&&page_>0)--page_;else if((next||(click&&i.hit==1))&&page_+1<studyPages.size())++page_;}
  else if(open_&&!waiting_&&own_){const auto v=view();const auto source=own_->state;const bool elapsedReady=(source.phase==Phase::Ready||source.phase==Phase::Expired)&&source.remainingCooldown&&v.remainingCooldown==0;const bool elapsedQuestion=source.phase==Phase::Question&&source.remainingCooldown>cooldown-timeout&&v.remainingCooldown<=cooldown-timeout;if(notesReadable(v.phase)&&(study||(click&&i.hit==3))){reading_=true;page_=0;}else if(elapsedReady||elapsedQuestion)r.intent=Wire::Intent{Wire::Action::Open};else if(v.phase==Phase::Ready){if(v.giftAvailable&&(gift||(click&&i.hit==4)))r.intent=Wire::Intent{Wire::Action::Gift};else if(!v.remainingCooldown)for(unsigned k=0;k<3;++k)if(edge[k]||(click&&i.hit==int(k))){r.intent=Wire::Intent{Wire::Action::Start,k};break;}}else if(v.phase==Phase::Completed||v.phase==Phase::Expired){if(edge[0]||(click&&i.hit==0))r.intent=Wire::Intent{Wire::Action::Open};}else if(v.phase==Phase::Question){for(unsigned k=0;k<4;++k)if(edge[k]||(click&&i.hit==int(k))){r.intent=Wire::Intent{Wire::Action::Answer,k,v.question,v.token};break;}}if(r.intent)waiting_=true;}
#endif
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
inline Layout layout(int w,int h,bool deco,View v,bool waiting,std::optional<unsigned> notes={}){
 Layout l;if(w<=0||h<=0)return l;l.visible=true;
#if defined(POKER3D_RECOVERY_V006_RUNTIME)
 const unsigned pageCount=v.notesCount;const bool reading=notes&&*notes<pageCount&&!v.note.empty()&&!waiting&&notesReadable(v.phase);
#else
 const unsigned pageCount=unsigned(studyPages.size());const bool reading=notes&&*notes<pageCount&&!waiting&&notesReadable(v.phase);
#endif
 const bool question=!reading&&!waiting&&v.phase==Phase::Question;
 const bool twoColumns=reading||(question&&w>=1000&&float(w)/h>=1.3f);
 const float content=question?std::max(w*.87f,std::min(w*.92f,std::max(w*.59f,h*.96f))):std::min(w*.92f,std::max(w*.59f,h*.96f));
 l.text="WHITE HOUSE / BROKE? LOST?\n";
 if(reading){l.text="WHITE HOUSE / STUDY NOTES "+std::to_string(*notes+1)+"/"+std::to_string(pageCount)+"\n\n";
#if defined(POKER3D_RECOVERY_V006_RUNTIME)
 auto raw=v.note;
#else
 auto raw=studyPages[*notes];
#endif
 while(!raw.empty()){auto end=raw.find('\n');l.text+=wrapQuestion(raw.substr(0,end),w<850?47:65);if(end==std::string_view::npos)break;l.text+='\n';raw.remove_prefix(end+1);}l.labels[0]=*notes?"Left  Previous":"First page";l.labels[1]=*notes+1<pageCount?"Right  Next":"Last page";}
 else if(waiting)l.text+="Checking with the room...";
 else if(question){const char* tier=v.count==15?"HARD":v.count==10?"MEDIUM":"EASY";const auto left=v.remainingCooldown>cooldown-timeout?v.remainingCooldown-(cooldown-timeout):0;
  l.text+=std::string(tier)+"  /  Question "+std::to_string(v.question)+" of "+std::to_string(v.count)+"  |  "+clockText(left)+"\n"+wrapQuestion(v.prompt.text,w<850?47:65);
  for(unsigned i=0;i<4;++i)l.labels[i]=std::to_string(i+1)+".  "+std::string(v.prompt.choices[i]);
 }else if(v.phase==Phase::Completed&&!v.count)l.text+="WELCOME BACK\n\n100 CASH RECEIVED\nOne-time gift credited. Return to quiz if eligible.";
 else if(v.phase==Phase::Completed)l.text+="CHALLENGE COMPLETE\n\nCHIPS EARNED: "+std::to_string(v.reward)+"\n"+std::to_string(v.correct)+" of "+std::to_string(v.count)+" correct\nAnother quiz is allowed if still eligible.";
 else if(v.phase==Phase::Ready){l.text+="Well, that was unfortunate. The House has questions.\nWH ARCHIVE and READING ROOM questions use study notes.\nMoney + chips below 1,000. All stakes settled.\nNo wager. 5 min quiz. No retry wait.";if(v.remainingCooldown)l.text+="\nNext quiz in "+clockText(v.remainingCooldown);else{l.labels[0]="1  EASY / 5 Questions / Max 100 chips";l.labels[1]="2  MEDIUM / 10 Questions / Max 500 chips";l.labels[2]="3  HARD / 15 Questions / Max 1000 chips";}l.labels[3]="N  Study notes";if(v.giftAvailable)l.labels[4]="G  Gift 100 cash (once)";}
 else if(v.phase==Phase::Expired)l.text+="ATTEMPT ENDED\nNo quiz reward credited.\nAnother quiz is allowed if still eligible.";
 else l.text+="QUIZ UNAVAILABLE RIGHT NOW\nRead study notes at any balance.\nQuizzes require money + chips below 1,000.\nLeave all games and settle any held stakes.";
 if(!reading&&!waiting&&(v.phase==Phase::Completed||v.phase==Phase::Expired))l.labels[0]="1  Continue (if eligible)";
 if(!reading&&!waiting&&pageCount&&notesReadable(v.phase))l.labels[3]="N  Study notes";
 l.labels[5]=reading?"Esc  Back":"Esc  Close";
 const auto dimensions=[&](std::string_view text){float width=0,longest=0;unsigned lines=1;for(char c:text)if(c=='\n'){longest=std::max(longest,width);width=0;++lines;}else width+=HudStyleLayout::advance(c,deco);return std::array<float,2>{std::max(width,longest)+48, HudStyleLayout::glyphHeight+44+(lines-1)*HudStyleLayout::lineAdvance};};
 const float want=std::max(.88f,HudViewport::scale(w,h)*1.5f),gap=question?std::min(12.f,h*.010f):std::min(16.f,h*.020f);
 const auto bd=dimensions(l.text);const float bs=std::min({want*1.24f,content/bd[0],h*(reading?.58f:question?.30f:.37f)/bd[1]});
 l.body={(w-content)*.5f,h*(question?.04f:.075f),content,bd[1]*bs,bs};float y=l.body.y+l.body.h+gap;
 unsigned cards=0;for(unsigned i=0;i<5;++i)cards+=!l.labels[i].empty();const bool pairedReady=!reading&&!question&&!l.labels[3].empty()&&!l.labels[4].empty();const unsigned rows=reading?1:twoColumns?2:cards-(pairedReady?1:0);const float cw=twoColumns?(content-gap)*.5f:content;
 auto widthFor=[&](unsigned i){return pairedReady&&(i==3||i==4)?(content-gap)*.5f:cw;};
 const float closeW=std::min(content*.55f,240.f*std::max(1.f,want));const float available=std::max(1.f,h*.91f-y-(rows+1)*gap);
 float rowScale=want;const float maxRowH=std::min(h*.12f,available/std::max(1u,rows+1));
 for(unsigned i=0;i<6;++i)if(!l.labels[i].empty()){auto d=dimensions(l.labels[i]);rowScale=std::min({rowScale,(i==5?closeW:widthFor(i))/d[0],maxRowH/d[1]});}
 const float rowH=(HudStyleLayout::glyphHeight+44)*rowScale;
 for(unsigned i=0;i<5;++i)if(!l.labels[i].empty()){const unsigned index=i;float x=(w-content)*.5f;if(twoColumns)x+=(index%2)*(cw+gap);if(pairedReady&&i==4)x+=widthFor(i)+gap;l.boxes[i]={x,y,widthFor(i),rowH,rowScale};if((!twoColumns||index%2==1)&&!(pairedReady&&i==3))y+=rowH+gap;}
 l.boxes[5]={(w-closeW)*.5f,y,closeW,rowH,rowScale};return l;
}
inline void draw(NeutralHud& hud,const Controller& c,const HudViewport& vp,bool show){for(unsigned i=0;i<6;++i)hud.remove("recovery."+std::to_string(i));hud.remove("recovery.body");if(!show||!c.open()||!vp.valid()){hud.draw(vp.width,vp.height,false);return;}auto l=layout(vp.width,vp.height,hud.usesDecoTypography(),c.view(),c.waiting(),c.notesPage());hud.setRuleBox("recovery.body",l.text,l.body,NeutralHud::Tone::Normal);for(unsigned i=0;i<6;++i)if(!l.labels[i].empty())hud.setRuleBox("recovery."+std::to_string(i),l.labels[i],l.boxes[i],i==4?NeutralHud::Tone::Emphasis:NeutralHud::Tone::Normal);hud.draw(vp.width,vp.height,true);}
}
#endif
