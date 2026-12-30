#pragma once
#include "SlotBonusProfiles.h"
#include <functional>
#include <climits>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <stdexcept>
namespace Poker3D::Slots::Bonus {
using Identity=std::uint64_t;
inline constexpr Time previewMs=3000,bonusMs=20000;
struct Session{Identity identity{};Serial generation{};bool authenticated{};friend bool operator==(Session,Session)=default;};
enum class Phase {Idle,Spinning,Preview,Choosing,Settling,Result};
enum class Action {Claim,Spin,Choose,Leave};
enum class Status {Applied,Invalid,Denied,Replay,Stale,Busy,Unaffordable,Limit,WalletUnavailable};
struct Intent{unsigned machine{};Serial round{},seat{},seq{};Action action{};unsigned value{};Serial observedRevision{};};
struct View{
 unsigned machine{};Identity recipient{};Serial round{},seat{},revision{};Phase phase=Phase::Idle;Kind kind{};bool occupied{},own{},revealed{};Time remaining{};Reels reels{};unsigned stake{},gross{};std::string heading,description;std::array<int,6> visible{{-1,-1,-1,-1,-1,-1}};std::array<bool,6> enabled{};unsigned banked{},matchedSteps{};std::array<int,2> selected{{-1,-1}};
};
struct Feature{
 Kind kind{};unsigned design=UINT_MAX;std::array<int,6> hidden{},visible{{-1,-1,-1,-1,-1,-1}};std::array<int,2> respin{};std::array<int,3> memory{},answers{{-1,-1,-1}};unsigned step{},banked=2;int first=-1,second=-1,result=-1;bool preview{};
};
inline unsigned memoryLength(Feature const& f){return f.design==12?3:2;}
inline unsigned memoryChoices(Feature const& f){return f.design==2||f.design==12?4:3;}
inline unsigned maxBoost(Feature const& f){return f.design==10?3:2;}
inline Feature create(Kind kind,std::mt19937& rng,unsigned design=UINT_MAX){Feature f;f.kind=kind;f.design=design;auto pick=[&](int n){return std::uniform_int_distribution<int>(0,n-1)(rng);};switch(kind){case Kind::Hold:f.visible={1,2,design==7?4:3,-1,-1,-1};std::shuffle(f.visible.begin(),f.visible.begin()+3,rng);f.respin={pick(3),pick(3)};break;case Kind::Pick:f.hidden=design==11?std::array<int,6>{0,1,3,8,0,0}:std::array<int,6>{1,2,3,6,0,0};std::shuffle(f.hidden.begin(),f.hidden.begin()+4,rng);break;case Kind::Match:f.hidden={1,1,2,2,3,3};std::shuffle(f.hidden.begin(),f.hidden.end(),rng);break;case Kind::Route:f.hidden={2,pick(2)?4:0,design==9?(pick(4)==0?8:0):(pick(3)==0?6:0),0,0,0};break;case Kind::Collect:f.hidden={pick(2),pick(2),pick(2),0,0,0};break;case Kind::Memory:for(unsigned i=0;i<memoryLength(f);++i)f.memory[i]=pick(int(memoryChoices(f)));f.preview=true;break;}return f;}
inline bool legal(const Feature& f,unsigned n){if(f.result>=0||f.preview)return false;switch(f.kind){case Kind::Hold:return n<3;case Kind::Pick:return n<4;case Kind::Match:return n<6&&int(n)!=f.first;case Kind::Route:return n<3;case Kind::Collect:return n<2;case Kind::Memory:return n<memoryChoices(f);}return false;}
inline bool choose(Feature&f,unsigned n){if(!legal(f,n))return false;switch(f.kind){case Kind::Hold:{int chosen=f.visible[n];unsigned j=0;for(unsigned k=0;k<3;++k)if(k!=n)f.visible[k]=f.respin[j++];f.first=int(n);f.result=chosen+f.respin[0]+f.respin[1];break;}case Kind::Pick:f.first=int(n);f.visible[n]=f.hidden[n];f.result=f.hidden[n];break;case Kind::Match:if(f.first<0){f.first=int(n);f.visible[n]=f.hidden[n];}else{f.second=int(n);f.visible[n]=f.hidden[n];f.result=f.hidden[n]==f.hidden[f.first]?(f.design==8?3:2)*f.hidden[n]:(f.design==8?0:1);}break;case Kind::Route:f.first=int(n);f.visible[n]=f.hidden[n];f.result=f.hidden[n];break;case Kind::Collect:if(n==0){f.result=int(f.banked);break;}if(!f.hidden[f.step]){f.banked=0;f.result=0;break;}f.banked*=2;++f.step;if(f.step==maxBoost(f))f.result=int(f.banked);break;case Kind::Memory:f.answers[f.step++]=int(n);if(f.step==memoryLength(f)){bool correct=true;for(unsigned j=0;j<memoryLength(f);++j)correct&=f.answers[j]==f.memory[j];f.result=correct?(f.design==12?5:4):1;};break;}return true;}
inline void defaultFinish(Feature&f){f.preview=false;while(f.result<0){unsigned n=0;while(!legal(f,n))++n;choose(f,n);}}
// Transaction adapter is stable authenticated identity + host-generated transaction id,
// not peer slot. begin atomically debits exactly one stake (and credits ordinary gross),
// or reserves bonus headroom for a triggered transaction. finish is idempotent by tx,
// preserves the reserved headroom, and may settle after disconnect; never credits caller-provided totals.
struct WalletHooks{
 std::function<std::optional<int>(Identity)> read;
 std::function<bool(Identity,Serial,int,int,int,int,bool)> begin; // owner, tx, expected, stake, baseGross, maxBonusGross, pending
 std::function<bool(Identity,Serial,int)> finish;
};
class Host{
 struct Owner{Session current{};Serial seq{},lastGeneration{};std::optional<unsigned> machine{};};
 struct Machine{Serial round=1,revision=1,seat{},tx{};Identity owner{};Session session{};Phase phase=Phase::Idle;Time deadline{};Reels reels{};unsigned stake{},gross{};std::optional<Feature> feature;bool releaseAfter{};};
 std::array<Machine,machineCount> cabinets_{};std::map<Identity,Owner> owners_;Serial serial_=0;Time now_=0;WalletHooks wallet_;std::function<bool(Session,unsigned)> permit_;std::mt19937 rng_;std::mutex lock_;
 static Time after(Time t,Time d){return t>std::numeric_limits<Time>::max()-d?std::numeric_limits<Time>::max():t+d;}
 void bump(Machine&m){if(m.revision<std::numeric_limits<Serial>::max())++m.revision;}
 void release(Machine&m){if(m.owner){auto i=owners_.find(m.owner);if(i!=owners_.end())i->second.machine.reset();}m.owner=0;m.session={};m.seat=0;m.releaseAfter=false;bump(m);}
 void result(Machine&m,Time t){m.phase=Phase::Result;m.deadline=after(t,resultMs);bump(m);if(m.releaseAfter)release(m);}
 void settle(Machine&m,Time t){if(!m.feature||m.feature->result<0)return;if(m.phase!=Phase::Settling){m.phase=Phase::Settling;bump(m);}const int amount=int(m.stake)*m.feature->result;if(wallet_.finish(m.owner,m.tx,amount)){m.gross=unsigned(amount);result(m,t);}}
 void updateLocked(Time t){if(t<now_||t<0)return;now_=t;for(auto&m:cabinets_){if(m.phase==Phase::Spinning&&t>=m.deadline){if(!m.feature)result(m,t);else if(m.releaseAfter){defaultFinish(*m.feature);settle(m,t);}else if(m.feature->preview){m.phase=Phase::Preview;m.deadline=after(t,previewMs);bump(m);}else{m.phase=Phase::Choosing;m.deadline=after(t,bonusMs);bump(m);}}
   else if(m.phase==Phase::Preview&&t>=m.deadline){m.feature->preview=false;m.phase=Phase::Choosing;m.deadline=after(t,bonusMs);bump(m);}
   else if(m.phase==Phase::Choosing&&t>=m.deadline){defaultFinish(*m.feature);settle(m,t);}
   else if(m.phase==Phase::Settling)settle(m,t);
   else if(m.phase==Phase::Result&&t>=m.deadline){m.phase=Phase::Idle;m.deadline=0;m.feature.reset();m.reels={};m.gross=0;m.stake=0;m.tx=0;bump(m);}
 }}
 bool authenticate(Session s)const{auto it=owners_.find(s.identity);return s.authenticated&&s.identity&&s.generation&&it!=owners_.end()&&it->second.current==s;}
 void leave(Machine&m,Time t){if(m.feature&&m.phase!=Phase::Result&&m.phase!=Phase::Idle){m.releaseAfter=true;defaultFinish(*m.feature);settle(m,t);}else release(m);}
public:
 Host(WalletHooks w,std::function<bool(Session,unsigned)> permit,std::uint32_t seed=std::random_device{}()):wallet_(std::move(w)),permit_(std::move(permit)),rng_(seed){if(!wallet_.read||!wallet_.begin||!wallet_.finish||!permit_)throw std::invalid_argument("missing host adapters");}
 bool connect(Session s){std::scoped_lock g(lock_);if(!s.authenticated||!s.identity||!s.generation)return false;auto found=owners_.find(s.identity);if(found==owners_.end()){if(owners_.size()>=64)return false;found=owners_.emplace(s.identity,Owner{}).first;}auto& o=found->second;if(o.current.authenticated||o.machine||s.generation<=o.lastGeneration)return false;o.current=s;o.lastGeneration=s.generation;o.seq=0;return true;}
 void disconnect(Session s,Time t){std::scoped_lock g(lock_);if(!authenticate(s)||t<now_)return;updateLocked(t);auto& o=owners_.at(s.identity);if(o.machine)leave(cabinets_[*o.machine],t);o.current={};}
 void update(Time t){std::scoped_lock g(lock_);updateLocked(t);}
 bool stand(Session s,Time t){std::scoped_lock g(lock_);if(!authenticate(s)||t<now_)return false;updateLocked(t);auto& o=owners_.at(s.identity);if(!o.machine)return false;leave(cabinets_[*o.machine],t);return true;}
 // drawReels is supplied only by trusted host / test fixture; production uses Slots::draw(hostRng).
 template<class Draw> Status consume(Session s,Intent i,Time t,Draw&& drawReels){std::scoped_lock g(lock_);if(!authenticate(s)||i.machine>=machineCount||!i.seq||!i.round||t<now_||t<0||unsigned(i.action)>unsigned(Action::Leave))return Status::Invalid;updateLocked(t);auto&o=owners_.at(s.identity);auto&m=cabinets_[i.machine];if(i.seq<=o.seq)return Status::Replay;o.seq=i.seq;if(i.round!=m.round)return Status::Stale;
  if(i.action!=Action::Choose&&i.observedRevision)return Status::Invalid;
  if(i.action==Action::Claim){if(i.seat||i.value||o.machine||m.owner||m.phase!=Phase::Idle||serial_==UINT64_MAX)return Status::Busy;if(!permit_(s,i.machine))return Status::Denied;m.owner=s.identity;m.session=s;m.seat=++serial_;o.machine=i.machine;bump(m);return Status::Applied;}
  if(!o.machine||*o.machine!=i.machine||m.session!=s||!i.seat||i.seat!=m.seat)return Status::Denied;
  if(i.action==Action::Leave){if(i.value)return Status::Invalid;leave(m,t);return Status::Applied;}
  if(i.action==Action::Choose){if(!i.observedRevision||i.observedRevision!=m.revision)return Status::Stale;if(m.phase!=Phase::Choosing||!m.feature)return Status::Busy;if(!permit_(s,i.machine)){leave(m,t);return Status::Denied;}if(!choose(*m.feature,i.value))return Status::Invalid;bump(m);if(m.feature->result>=0)settle(m,t);return Status::Applied;}
  if(m.phase!=Phase::Idle||!permit_(s,i.machine))return Status::Busy;
  if(!allowedStake(i.machine,int(i.value)))return Status::Invalid;
  auto b=wallet_.read(s.identity);if(!b||*b<0||*b>cap)return Status::WalletUnavailable;if(*b<int(i.value))return Status::Unaffordable;
  if(std::int64_t(*b)-i.value+std::int64_t(i.value)*maximum(i.machine)>cap||serial_==UINT64_MAX||m.round==UINT64_MAX)return Status::Limit;
  auto reels=drawReels();if(!valid(reels))return Status::Invalid;bool bonus=trigger(i.machine,reels);const int gross=bonus?0:base(i.machine,reels)*int(i.value);const auto tx=++serial_;
  if(!wallet_.begin(s.identity,tx,*b,int(i.value),gross,bonus?int(i.value)*bonusMaximum(i.machine):0,bonus))return Status::WalletUnavailable;
  m.tx=tx;m.reels=reels;m.stake=i.value;m.gross=unsigned(gross);m.phase=Phase::Spinning;m.deadline=after(t,spinMs);++m.round;bump(m);if(bonus)m.feature=create(spec(i.machine).kind,rng_,machineProfiles[i.machine]);return Status::Applied;
 }
 std::optional<View> snapshot(Session s,unsigned n,Time t){std::scoped_lock g(lock_);if(!authenticate(s)||n>=machineCount||t<now_||t<0)return {};updateLocked(t);auto const&m=cabinets_[n];View v;v.machine=n;v.recipient=s.identity;v.round=m.round;v.revision=m.revision;v.occupied=m.owner!=0;v.own=m.session==s;v.seat=v.own?m.seat:0;v.phase=m.phase;v.kind=spec(n).kind;v.remaining=m.deadline>t?m.deadline-t:0;v.heading=profile(n).name;if(m.phase==Phase::Idle||m.phase==Phase::Spinning)return v;v.revealed=true;v.reels=m.reels;v.stake=m.stake;if(m.phase==Phase::Result)v.gross=m.gross;
  if(!m.feature)return v;v.heading=spec(n).name;if(!v.own&&m.phase!=Phase::Result){v.description="Bonus in progress";return v;}auto const& f=*m.feature;v.description=spec(n).feature;v.visible=f.visible;if(v.own||m.phase==Phase::Result)v.selected={f.first,f.second};if(m.phase==Phase::Preview&&v.own){for(unsigned i=0;i<memoryLength(f);++i)v.visible[i]=f.memory[i];}if(m.phase==Phase::Choosing&&v.own){for(unsigned i=0;i<6;++i)v.enabled[i]=legal(f,i);v.banked=f.kind==Kind::Collect?f.banked:0;v.matchedSteps=f.kind==Kind::Memory?f.step:0;}if(m.phase==Phase::Result){if(f.kind==Kind::Collect)v.banked=f.banked;if(f.kind==Kind::Pick||f.kind==Kind::Match)v.visible=f.hidden;if(f.kind==Kind::Memory){v.matchedSteps=f.step;for(unsigned i=0;i<memoryLength(f);++i){v.visible[i]=f.memory[i];v.visible[3+i]=f.answers[i];}}}return v;
 }
};
}
