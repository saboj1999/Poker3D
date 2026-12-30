#pragma once
#include "SlotBonusHost.h"
#include "SlotWire.h"
namespace Poker3D::Slots::Bonus::Wire {
// Reserved for coordinated successor 0x40 only. No legacy opcode reuse,
// stable account ID or client-supplied reward fields on the wire.
inline constexpr auto intentMsg=static_cast<Net::Msg>(48),stateMsg=static_cast<Net::Msg>(49);
using Slots::Wire::Detail::put;using Slots::Wire::Detail::take;
struct Request {Serial generation{};Intent value;};
struct State {unsigned recipient{};Serial generation{};View value;};
inline bool family(std::string_view s){return s.size()>=5&&s.substr(0,4)==Net::magic&&(std::uint8_t(s[4])==48||std::uint8_t(s[4])==49);}
inline bool valid(const Request& r){
 const auto& i=r.value;if(!r.generation||i.machine>=machineCount||!i.round||!i.seq)return false;
 switch(i.action){
 case Action::Claim:return !i.seat&&!i.value&&!i.observedRevision;
 case Action::Spin:return i.seat&&!i.observedRevision&&allowedStake(i.machine,int(i.value));
 case Action::Choose:return i.seat&&i.value<6&&i.observedRevision;
 case Action::Leave:return i.seat&&!i.value&&!i.observedRevision;
 default:return false;
 }
}
inline std::string encode(const Request& x){
 if(!valid(x))return {};const auto& i=x.value;auto s=Net::begin(intentMsg);
 put(s,x.generation);put(s,std::uint16_t(i.machine));put(s,i.round);put(s,i.seat);put(s,i.seq);put(s,std::uint8_t(i.action));put(s,std::uint16_t(i.value));put(s,i.observedRevision);return s;
}
inline std::optional<Request> decodeRequest(std::string_view s){
 if(!Net::type(s,intentMsg))return {};Request x;std::uint16_t machine{},value{};std::uint8_t action{};
 if(!take(s,x.generation)||!take(s,machine)||!take(s,x.value.round)||!take(s,x.value.seat)||!take(s,x.value.seq)||!take(s,action)||!take(s,value)||!take(s,x.value.observedRevision)||!s.empty())return {};
 x.value.machine=machine;x.value.value=value;x.value.action=static_cast<Action>(action);return valid(x)?std::optional{x}:std::nullopt;
}
inline bool valid(const State& x){
 const auto& v=x.value;if(x.recipient>=peers||!x.generation||v.machine>=machineCount||!v.round||!v.revision||
    v.phase>Phase::Result||v.kind!=spec(v.machine).kind||bool(v.seat)!=v.own||(v.own&&!v.occupied)||
    v.remaining<0||v.remaining>bonusMs||!Slots::valid(v.reels)||v.gross>cap||v.banked>16||v.matchedSteps>3)return false;
 const bool hidden=v.phase==Phase::Idle||v.phase==Phase::Spinning;
 if(hidden&&(v.revealed||v.stake||v.gross||v.reels!=Reels{}||!v.description.empty()))return false;
 if(!hidden&&(!v.revealed||!allowedStake(v.machine,int(v.stake))))return false;
 if(v.phase!=Phase::Result&&v.gross)return false;
 if(v.phase==Phase::Idle&&v.remaining)return false;
 if(v.phase==Phase::Spinning&&v.remaining>spinMs)return false;
 if(v.phase==Phase::Preview&&v.remaining>previewMs)return false;
 if(v.phase==Phase::Result&&v.remaining>resultMs)return false;
 if(v.phase!=Phase::Result&&!hidden&&v.description.empty())return false;
 const bool privateData=hidden||(!v.own&&v.phase!=Phase::Result);
 for(auto n:v.visible)if(n< -1||n>16||(privateData&&n!=-1))return false;
 for(auto n:v.selected)if(n< -1||n>5||(privateData&&n!=-1))return false;
 if(privateData&&(v.banked||v.matchedSteps))return false;
 for(bool enabled:v.enabled)if(enabled&&(!v.own||v.phase!=Phase::Choosing))return false;
 return true;
}
inline std::string encode(const State& x){
 if(!valid(x))return {};const auto& v=x.value;auto s=Net::begin(stateMsg);
 put(s,std::uint8_t(x.recipient));put(s,x.generation);put(s,std::uint16_t(v.machine));put(s,v.round);put(s,v.seat);put(s,v.revision);
 put(s,std::uint8_t(v.phase));put(s,std::uint16_t(v.remaining));put(s,std::uint8_t((v.occupied?1:0)|(v.own?2:0)|(v.revealed?4:0)|(!v.description.empty()?8:0)));
 for(auto r:v.reels)put(s,std::uint8_t(r));put(s,std::uint16_t(v.stake));put(s,std::uint32_t(v.gross));
 for(auto n:v.visible)put(s,std::uint8_t(n+1));std::uint8_t mask{};for(unsigned i=0;i<6;++i)if(v.enabled[i])mask|=std::uint8_t(1u<<i);put(s,mask);
 put(s,std::uint8_t(v.banked));put(s,std::uint8_t(v.matchedSteps));for(auto n:v.selected)put(s,std::uint8_t(n+1));return s;
}
inline std::optional<State> decodeState(std::string_view s,unsigned recipient,Serial generation){
 if(!Net::type(s,stateMsg))return {};State x;auto& v=x.value;std::uint8_t peer{},phase{},flags{},mask{},bank{},steps{};std::uint16_t machine{},ms{},stake{};std::uint32_t gross{};
 if(!take(s,peer)||!take(s,x.generation)||peer!=recipient||(generation&&x.generation!=generation)||!take(s,machine)||machine>=machineCount||
    !take(s,v.round)||!take(s,v.seat)||!take(s,v.revision)||!take(s,phase)||!take(s,ms)||!take(s,flags)||flags>15)return {};
 x.recipient=peer;v.machine=machine;v.phase=static_cast<Phase>(phase);v.kind=spec(machine).kind;v.remaining=ms;
 v.occupied=flags&1;v.own=flags&2;v.revealed=flags&4;v.heading=(flags&8)?spec(machine).name:profile(machine).name;
 if(flags&8)v.description=v.own||v.phase==Phase::Result?spec(machine).feature:"Bonus in progress";
 for(auto& reel:v.reels){std::uint8_t n{};if(!take(s,n))return {};reel=static_cast<Symbol>(n);}
 if(!take(s,stake)||!take(s,gross))return {};v.stake=stake;v.gross=gross;
 for(auto& n:v.visible){std::uint8_t a{};if(!take(s,a)||a>17)return {};n=int(a)-1;}
 if(!take(s,mask)||mask>63||!take(s,bank)||!take(s,steps))return {};v.banked=bank;v.matchedSteps=steps;
 for(unsigned i=0;i<6;++i)v.enabled[i]=(mask&(1u<<i))!=0;
 for(auto& n:v.selected){std::uint8_t a{};if(!take(s,a)||a>6)return {};n=int(a)-1;}
 return s.empty()&&valid(x)?std::optional{x}:std::nullopt;
}
}
