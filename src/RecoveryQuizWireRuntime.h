#pragma once
#include "RecoveryQuiz.h"
#include "PokerWire.h"
#include "CashierWire.h"
#include <string>
namespace Poker3D::RecoveryQuiz::Wire {
using CashierWire::Detail::num;
inline constexpr Net::Msg intentType=static_cast<Net::Msg>(44),viewType=static_cast<Net::Msg>(45);
enum class Action:unsigned {Open,Gift,Start,Answer,Cancel,Continue,Notes};
struct Intent{Action action{};unsigned value{},question{};std::uint64_t token{},session{};std::uint32_t sequence{};};
inline bool valid(Intent i){
 if(unsigned(i.action)>unsigned(Action::Notes)||!i.sequence||(!i.session&&(i.sequence!=1||(i.action!=Action::Open&&(i.action!=Action::Notes||i.value!=0)))))return false;
 switch(i.action){case Action::Start:return i.value<3&&!i.question&&!i.token;
 case Action::Answer:return i.value<4&&i.question>=1&&i.question<=15&&i.token;
 case Action::Notes:return i.value<200&&!i.question&&!i.token;
 default:return !i.value&&!i.question&&!i.token;}
}
inline std::string encode(Intent i){if(!valid(i))return {};auto s=Net::begin(intentType);num(s,unsigned(i.action),1);num(s,i.value,1);num(s,i.question,1);num(s,i.token,8);num(s,i.session,8);num(s,i.sequence,4);return s;}
inline std::optional<Intent> decodeIntent(std::string_view s){if(!Net::type(s,intentType)||s.size()!=23)return{};Intent i{Action(num(s,1)),unsigned(num(s,1)),unsigned(num(s,1)),num(s,8),num(s,8),std::uint32_t(num(s,4))};return valid(i)?std::optional{i}:std::nullopt;}
struct OwnView{unsigned recipient{};View state{};std::array<std::string,5> strings{};std::string note;std::uint64_t session{};std::uint32_t sequence{};
 View view()const{auto v=state;v.prompt.text=strings[0];for(unsigned k=0;k<4;++k)v.prompt.choices[k]=strings[k+1];v.note=note;return v;}};
inline bool sane(View v){return unsigned(v.phase)<=unsigned(Phase::Expired)&&v.remainingCooldown<=cooldown&&v.count<=15&&v.question<=v.count&&v.correct<=v.question&&v.reward<=maxReward&&v.notesCount<=200&&
 (!v.notesCount?v.notesPage==0:v.notesPage<v.notesCount)&&((v.phase==Phase::Question)?(v.token&&v.question&&v.count&&!v.correct&&!v.reward&&v.note.empty()):true);}
inline std::string encode(unsigned recipient,View v,std::uint64_t session,std::uint32_t sequence){
 if(recipient>=Net::capacity||!session||!sequence||!sane(v))return{};auto s=Net::begin(viewType);num(s,recipient,1);num(s,unsigned(v.phase),1);num(s,v.giftAvailable,1);num(s,v.remainingCooldown,2);num(s,v.question,1);num(s,v.count,1);num(s,v.correct,1);num(s,v.reward,2);num(s,v.token,8);num(s,session,8);num(s,sequence,4);num(s,v.notesCount,1);num(s,v.notesPage,1);
 auto txt=[&](std::string_view t){if(t.size()>80)return false;for(char c:t)if(c<32||c>126)return false;num(s,t.size(),1);s.append(t);return true;};
 if(!txt(v.prompt.text))return{};for(auto t:v.prompt.choices)if(!txt(t))return{};
 if(v.note.size()>2048||(!v.note.empty()&&(!v.notesCount||v.phase==Phase::Question)))return{};
 for(char c:v.note)if(c!='\n'&&(c<32||c>126))return{};num(s,v.note.size(),2);s.append(v.note);return s;
}
inline std::optional<OwnView> decodeView(std::string_view s){
 if(!Net::type(s,viewType)||s.size()<39||s.size()>2487)return{};OwnView o;o.recipient=unsigned(num(s,1));o.state.phase=Phase(num(s,1));auto gift=num(s,1);o.state.giftAvailable=gift==1;o.state.remainingCooldown=unsigned(num(s,2));o.state.question=unsigned(num(s,1));o.state.count=unsigned(num(s,1));o.state.correct=unsigned(num(s,1));o.state.reward=unsigned(num(s,2));o.state.token=num(s,8);o.session=num(s,8);o.sequence=std::uint32_t(num(s,4));o.state.notesCount=unsigned(num(s,1));o.state.notesPage=unsigned(num(s,1));
 if(o.recipient>=Net::capacity||gift>1||!o.session||!o.sequence||!sane(o.state))return{};
 for(auto& t:o.strings){if(s.empty())return{};auto n=num(s,1);if(n>80||s.size()<n)return{};for(char c:s.substr(0,n))if(c<32||c>126)return{};t=std::string(s.substr(0,n));s.remove_prefix(n);}
 if(s.size()<2)return{};auto n=num(s,2);if(n>2048||s.size()!=n)return{};for(char c:s)if(c!='\n'&&(c<32||c>126))return{};o.note=std::string(s);
 if(o.state.phase==Phase::Question){for(auto&t:o.strings)if(t.empty())return{};for(unsigned i=1;i<5;++i)for(unsigned j=1;j<i;++j)if(o.strings[i]==o.strings[j])return{};}else for(auto& t:o.strings)if(!t.empty())return{};
 if(!sane(o.view())||(!o.note.empty()&&!o.state.notesCount))return{};return o;
}
// Host-only authenticated socket/identity binding. Requests cannot carry an
// identity or amount. New modals receive a fresh nonce; stale old-connection
// mutations, duplicate sequence, and wrong nonce never reach the authority.
class SessionGate {
 struct Slot{Identity id{};std::uint64_t nonce{};std::uint32_t seq{};};
 std::array<Slot,Net::capacity> peers_{};std::uint64_t serial_{};
public:
 SessionGate():serial_(std::random_device{}()){}
 void disconnect(unsigned peer,Authority& a){if(peer<peers_.size()){if(peers_[peer].id)a.disconnect(peers_[peer].id);peers_[peer]={};}}
 template<class Credit> std::optional<OwnView> dispatch(Authority& a,unsigned peer,Identity id,Intent i,Balance b,Tick now,Credit&& credit){
  if(peer>=peers_.size()||!id||!valid(i))return{};auto& slot=peers_[peer];
  if(slot.id&&slot.id!=id)disconnect(peer,a);
  if(!i.session){if(slot.nonce){if(slot.seq!=1)return{};}else{if(serial_==UINT64_MAX)return{};slot={id,++serial_,1};}}
  else{if(slot.id!=id||slot.nonce!=i.session||slot.seq==UINT32_MAX||i.sequence!=slot.seq+1)return{};slot.seq=i.sequence;}
  auto fund=[&](int amount,bool chips){if(!credit(amount,chips))return false;if(chips)b.chips+=amount;else b.money+=amount;return true;};
  std::optional<View> giftReceipt;
  switch(i.action){case Action::Gift:if(a.claimGift(id,b,now,[&](int amount){return fund(amount,false);}))giftReceipt=View{Phase::Completed,false,0,0,0,0,giftAmount};break;
   case Action::Start:a.start(id,Tier(i.value),b,now);break;
   case Action::Answer:a.answer(id,i.token,i.question,i.value,b,now,[&](int amount){return fund(amount,true);});break;
   case Action::Cancel:a.abandon(id);break;
   case Action::Continue:a.acknowledge(id);break;
   default:break;}
  auto v=giftReceipt.value_or(a.status(id,b,now));if(b.clear&&a.available()){
   v.notesCount=a.notesCount();if(i.action==Action::Notes&&v.phase!=Phase::Question&&i.value<v.notesCount){v.notesPage=i.value;v.note=a.note(i.value);}}
  auto reply=decodeView(encode(peer,v,slot.nonce,slot.seq));if(i.action==Action::Cancel)slot={};return reply;
 }
};
inline std::string encodeOwnFor(unsigned peer,const OwnView& view){return view.recipient==peer?encode(peer,view.view(),view.session,view.sequence):std::string{};}
inline bool accepts(const OwnView& view,unsigned recipient,std::uint64_t session,std::uint32_t sequence){return view.recipient==recipient&&view.sequence==sequence&&view.session&&(session==0||view.session==session);}
}
