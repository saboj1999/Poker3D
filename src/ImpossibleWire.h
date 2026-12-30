#pragma once
#include "ImpossibleBankProvision.h"
#include "PokerWire.h"
#include "CashierWire.h"
namespace Poker3D::RecoveryImpossible::Wire {
using CashierWire::Detail::num;
inline constexpr Net::Msg intentType=static_cast<Net::Msg>(46),viewType=static_cast<Net::Msg>(47);
inline constexpr unsigned maxViewPacket=912;
struct Request{std::uint32_t sequence{};std::uint64_t nonce{};Intent intent{};};
inline std::string encode(Request r){if(!r.sequence||!validIntent(r.intent))return{};const auto&i=r.intent;auto s=Net::begin(intentType);num(s,r.sequence,4);num(s,r.nonce,8);num(s,unsigned(i.action),1);num(s,i.attempt,8);num(s,i.promptToken,8);num(s,i.choice,1);num(s,i.text.size(),1);s+=i.text;return s;}
inline std::optional<Request> decodeRequest(std::string_view s){if(!Net::type(s,intentType)||s.size()<31||s.size()>127)return{};Request r;r.sequence=static_cast<std::uint32_t>(num(s,4));r.nonce=num(s,8);auto action=num(s,1);if(action>unsigned(Action::Menu))return{};r.intent.action=Action(action);r.intent.attempt=num(s,8);r.intent.promptToken=num(s,8);r.intent.choice=unsigned(num(s,1));auto n=num(s,1);if(n!=s.size()||n>96||!r.sequence)return{};r.intent.text=std::string(s);return validIntent(r.intent)?std::optional{r}:std::nullopt;}
inline bool printable(std::string_view s,unsigned max){return s.size()<=max&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32&&c<=126;});}
inline bool sane(const View&v){
    if(unsigned(v.phase)>unsigned(Phase::Failed)||unsigned(v.label)>unsigned(PromptLabel::ReadingRoom)||v.seconds>240||v.retrySeconds>300)return false;
    const bool active=v.phase==Phase::MultipleChoice||v.phase==Phase::Typed;
    if(active){if(!v.seconds||v.retrySeconds||!v.attempt||!v.promptToken||v.receiptToken||v.chipsAwarded||v.studyNotesAvailable||v.prompt.empty()||!printable(v.prompt,360))return false;
        if(v.phase==Phase::MultipleChoice){for(unsigned i=0;i<4;++i){if(v.choices[i].empty()||!printable(v.choices[i],120))return false;for(unsigned j=0;j<i;++j)if(v.choices[i]==v.choices[j])return false;}}
        else for(const auto& choice:v.choices)if(!choice.empty())return false;
        return true;
    }
    if(v.seconds||v.attempt||v.promptToken||!v.prompt.empty()||v.label!=PromptLabel::None||std::any_of(v.choices.begin(),v.choices.end(),[](const auto& x){return !x.empty();}))return false;
    if(v.phase==Phase::Passed)return v.receiptToken&&v.chipsAwarded==Reward&&!v.retrySeconds;
    return !v.receiptToken&&!v.chipsAwarded;
}
struct OwnView{unsigned recipient{};std::uint32_t sequence{};std::uint64_t nonce{};View view{};};
inline std::string encode(unsigned recipient,std::uint32_t sequence,std::uint64_t nonce,const View&v){if(recipient>=Net::capacity||!sequence||!nonce||!sane(v))return{};auto s=Net::begin(viewType);num(s,recipient,1);num(s,sequence,4);num(s,nonce,8);num(s,unsigned(v.phase),1);num(s,v.seconds,2);num(s,v.retrySeconds,2);num(s,v.attempt,8);num(s,v.promptToken,8);num(s,v.receiptToken,8);num(s,v.chipsAwarded,2);num(s,unsigned(v.label),1);num(s,v.studyNotesAvailable,1);auto add=[&](std::string_view str){num(s,str.size(),2);s+=str;};add(v.prompt);for(const auto&c:v.choices)add(c);return s.size()<=maxViewPacket?s:std::string{};}
inline std::optional<OwnView> decodeView(std::string_view s){if(!Net::type(s,viewType)||s.size()<56||s.size()>maxViewPacket-5)return{};OwnView o;o.recipient=unsigned(num(s,1));o.sequence=static_cast<std::uint32_t>(num(s,4));o.nonce=num(s,8);auto&v=o.view;auto phase=num(s,1);v.phase=Phase(phase);v.seconds=unsigned(num(s,2));v.retrySeconds=unsigned(num(s,2));v.attempt=num(s,8);v.promptToken=num(s,8);v.receiptToken=num(s,8);v.chipsAwarded=int(num(s,2));auto label=num(s,1);v.label=PromptLabel(label);auto notes=num(s,1);v.studyNotesAvailable=notes==1;if(o.recipient>=Net::capacity||!o.sequence||!o.nonce||notes>1)return{};
    auto take=[&](std::string&out,unsigned max){if(s.size()<2)return false;auto n=num(s,2);if(n>max||s.size()<n||!printable(s.substr(0,n),max))return false;out=std::string(s.substr(0,n));s.remove_prefix(n);return true;};if(!take(v.prompt,360))return{};for(auto&c:v.choices)if(!take(c,120))return{};if(!s.empty()||!sane(v))return{};return o;}
}
