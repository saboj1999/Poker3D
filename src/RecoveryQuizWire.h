#pragma once
#include "RecoveryQuiz.h"
#include "PokerWire.h"
#include "CashierWire.h"
#include <string>
#if defined(POKER3D_RECOVERY_V006_RUNTIME)
#include "RecoveryQuizWireRuntime.h"
#else
namespace Poker3D::RecoveryQuiz::Wire {
using CashierWire::Detail::num;
inline constexpr Net::Msg intentType=static_cast<Net::Msg>(44),viewType=static_cast<Net::Msg>(45);
enum class Action:unsigned {Open,Gift,Start,Answer,Cancel};
struct Intent{Action action{};unsigned value{},question{};std::uint64_t token{};};
inline bool valid(Intent i){if(unsigned(i.action)>unsigned(Action::Cancel))return false;switch(i.action){case Action::Start:return i.value<3&&!i.question&&!i.token;case Action::Answer:return i.value<4&&i.question>=1&&i.question<=15&&i.token;default:return !i.value&&!i.question&&!i.token;}}
inline std::string encode(Intent i){if(!valid(i))return {};auto s=Net::begin(intentType);num(s,unsigned(i.action),1);num(s,i.value,1);num(s,i.question,1);num(s,i.token,8);return s;}
inline std::optional<Intent> decodeIntent(std::string_view s){if(!Net::type(s,intentType)||s.size()!=11)return{};Intent i{Action(num(s,1)),unsigned(num(s,1)),unsigned(num(s,1)),num(s,8)};return valid(i)?std::optional{i}:std::nullopt;}
struct OwnView{unsigned recipient{};View state{};std::array<std::string,5> strings{};View view()const{auto v=state;v.prompt.text=strings[0];for(unsigned k=0;k<4;++k)v.prompt.choices[k]=strings[k+1];return v;}};
inline bool sane(View v){return unsigned(v.phase)<=unsigned(Phase::Expired)&&v.remainingCooldown<=cooldown&&v.count<=15&&v.question<=v.count&&v.correct<=v.question&&v.reward<=maxReward&&(v.phase!=Phase::Question||(v.token&&v.question&&v.count));}
inline std::string encode(unsigned recipient,View v){if(recipient>=Net::capacity||!sane(v))return{};auto s=Net::begin(viewType);num(s,recipient,1);num(s,unsigned(v.phase),1);num(s,v.giftAvailable,1);num(s,v.remainingCooldown,2);num(s,v.question,1);num(s,v.count,1);num(s,v.correct,1);num(s,v.reward,2);num(s,v.token,8);auto txt=[&](std::string_view t){if(t.size()>80)return false;num(s,t.size(),1);s.append(t);return true;};if(!txt(v.prompt.text))return{};for(auto t:v.prompt.choices)if(!txt(t))return{};return s;}
inline std::optional<OwnView> decodeView(std::string_view s){if(!Net::type(s,viewType)||s.size()<23||s.size()>423)return{};OwnView o;o.recipient=unsigned(num(s,1));o.state.phase=Phase(num(s,1));auto gift=num(s,1);o.state.giftAvailable=gift==1;o.state.remainingCooldown=unsigned(num(s,2));o.state.question=unsigned(num(s,1));o.state.count=unsigned(num(s,1));o.state.correct=unsigned(num(s,1));o.state.reward=unsigned(num(s,2));o.state.token=num(s,8);if(o.recipient>=Net::capacity||gift>1||!sane(o.state))return{};for(auto& t:o.strings){if(s.empty())return{};auto n=num(s,1);if(n>80||s.size()<n)return{};for(char c:s.substr(0,n))if(c<32||c>126)return{};t=std::string(s.substr(0,n));s.remove_prefix(n);}if(!s.empty())return{};if(o.state.phase==Phase::Question){for(auto&t:o.strings)if(t.empty())return{};for(unsigned i=1;i<5;++i)for(unsigned j=1;j<i;++j)if(o.strings[i]==o.strings[j])return{};}return o;}
// Authority caller supplies identity, balances and permitted station from host state, never the wire.
#if defined(POKER3D_RECOVERY_V006_RUNTIME) || defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
template<class Credit> View apply(Authority& a,Identity id,Intent i,Balance b,Tick now,Credit&& credit){if(!valid(i)||!id)return{};auto fund=[&](int amount){const bool chips=i.action==Action::Answer;if(!credit(amount,chips))return false;if(chips)b.chips+=amount;else b.money+=amount;return true;};switch(i.action){case Action::Gift:if(a.claimGift(id,b,now,fund))return {Phase::Completed,false,0,0,0,0,giftAmount};break;case Action::Start:a.start(id,Tier(i.value),b,now);break;case Action::Answer:a.answer(id,i.token,i.question,i.value,b,now,fund);break;case Action::Cancel:a.abandon(id);break;case Action::Open:a.acknowledge(id);break;default:break;}return a.status(id,b,now);}
#else
template<class Credit> View apply(Authority& a,Identity id,Intent i,Balance b,Tick now,Credit&& credit){if(!valid(i)||!id)return{};auto fund=[&](int amount){if(!credit(amount))return false;b.money+=amount;return true;};switch(i.action){case Action::Gift:if(a.claimGift(id,b,now,fund))return {Phase::Completed,false,0,0,0,0,giftAmount};break;case Action::Start:a.start(id,Tier(i.value),b,now);break;case Action::Answer:a.answer(id,i.token,i.question,i.value,b,now,fund);break;case Action::Cancel:a.abandon(id);break;default:break;}return a.status(id,b,now);}
#endif // isolated Recovery V006
}

#endif // runtime Recovery V006
