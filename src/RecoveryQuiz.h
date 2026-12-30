#pragma once
#if defined(POKER3D_RECOVERY_V006_HOST_DATA) || defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
#include "RecoveryQuizV006.h"
#else
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <random>
#include <string_view>
#include <vector>
namespace Poker3D::RecoveryQuiz {
using Identity=std::uint64_t; using Tick=std::uint64_t; // host monotonic seconds
inline constexpr int threshold=1000,giftAmount=100;
inline constexpr Tick cooldown=600,timeout=300;
struct Balance {int money{},chips{},escrow{}; bool clear{};};
inline bool eligible(Balance b){return b.clear&&b.money>=0&&b.chips>=0&&b.escrow==0&&std::int64_t(b.money)+b.chips+b.escrow<threshold;}
enum class Tier:unsigned {Five=0,Ten=1,Fifteen=2};
struct Plan {unsigned count,maxReward;};
inline constexpr unsigned maxReward=1000;
inline constexpr std::array<Plan,3> plans{{{5,100},{10,500},{15,maxReward}}};
// Whole, in-game cash, computed exclusively by the authority from actual bank level.
constexpr unsigned earned(Tier tier,unsigned correct,unsigned mercyCorrect,unsigned hardCorrect){
 switch(tier){case Tier::Five:return 20*correct;case Tier::Ten:return 50*correct;case Tier::Fifteen:return 20*mercyCorrect+(940*hardCorrect)/12;}return 0;
}
inline constexpr bool valid(Tier t){return unsigned(t)<plans.size();}
struct Question{std::string_view text;std::array<std::string_view,6> choices;unsigned correct;unsigned level;bool mercy{},rare{};};
// Logic, harmless casino facts and White House source trivia only. No betting strategy.
inline constexpr std::array bank{
#include "RecoveryQuizBank.inl"
};
struct Prompt {std::string_view text;std::array<std::string_view,4> choices;};
enum class Phase:unsigned {Ready,Question,Completed,Locked,Expired};
struct View {Phase phase=Phase::Locked; bool giftAvailable{}; unsigned remainingCooldown{}; unsigned question{},count{},correct{},reward{}; std::uint64_t token{}; Prompt prompt{};};
struct Entry{unsigned question{};std::array<unsigned,4> order{};};
struct Attempt {std::uint64_t token{};Tier tier{};Tick started{};std::vector<Entry> entries;unsigned index{},correct{},mercyCorrect{},hardCorrect{};};
struct Record {bool gifted{};Tick retryAt{};std::optional<Attempt> attempt;View last{};};
class Authority {
 std::map<Identity,Record> players_; std::mt19937_64 rng_; std::uint64_t serial_=0;
 bool room(Identity id)const {return id&&(players_.contains(id)||players_.size()<64);}
 static Tick add(Tick t,Tick d){return t>std::numeric_limits<Tick>::max()-d?std::numeric_limits<Tick>::max():t+d;}
 static unsigned remain(Tick now,Tick until){return unsigned(std::min<Tick>(until>now?until-now:0,cooldown));}
 void close(Record& r,Phase phase){r.attempt.reset();r.last={};r.last.phase=phase;}
 void invalidate(Record&r,Balance b,Tick now){if(r.attempt&&(!eligible(b)||now>=add(r.attempt->started,timeout)))close(r,Phase::Expired);}
public:
 explicit Authority(std::uint64_t seed=std::random_device{}()):rng_(seed){}
 // credit is an authority callback accepting only bounded cash gifts/rewards.
 template<class Credit> bool claimGift(Identity id,Balance b,Tick now,Credit&& credit){
  if(!room(id)||!eligible(b))return false;auto& r=players_[id];invalidate(r,b,now);if(r.gifted||r.attempt)return false;
  if(!credit(giftAmount))return false;r.gifted=true;r.last={};return true;
 }
 bool active(Identity id)const {auto it=players_.find(id);return it!=players_.end()&&it->second.attempt.has_value();}
 bool start(Identity id,Tier tier,Balance b,Tick now){
  if(!room(id)||!valid(tier)||!eligible(b))return false;auto&r=players_[id];invalidate(r,b,now);
  if(r.attempt||now<r.retryAt||serial_==UINT64_MAX)return false;
  Attempt a; a.token=++serial_;a.tier=tier;a.started=now;
  // The hard mode gives a guaranteed three merciful, self-contained easy
  // logic/math prompts and twelve hard ones, shuffled together. The version-
  // pinned triangle fact is rare (1/8 hard attempts), at most once.
  std::vector<unsigned> picks,mercy,rare;const unsigned level=unsigned(tier);
  for(unsigned i=0;i<bank.size();++i){const auto&q=bank[i];if(q.mercy&&q.level==0)mercy.push_back(i);if(q.level==level)(q.rare?rare:picks).push_back(i);}
  std::shuffle(picks.begin(),picks.end(),rng_);std::vector<unsigned> chosen;
  if(tier==Tier::Fifteen){std::shuffle(mercy.begin(),mercy.end(),rng_);chosen.insert(chosen.end(),mercy.begin(),mercy.begin()+3);unsigned hard=12;if(!rare.empty()&&std::uniform_int_distribution<unsigned>(0,7)(rng_)==0){std::shuffle(rare.begin(),rare.end(),rng_);chosen.push_back(rare.front());--hard;}chosen.insert(chosen.end(),picks.begin(),picks.begin()+hard);std::shuffle(chosen.begin(),chosen.end(),rng_);}
  else chosen.insert(chosen.end(),picks.begin(),picks.begin()+plans[level].count);
  for(auto picked:chosen){const auto correct=bank[picked].correct;std::array<unsigned,5> distractors{};unsigned used=0;for(unsigned j=0;j<6;++j)if(j!=correct)distractors[used++]=j;std::shuffle(distractors.begin(),distractors.end(),rng_);Entry e{picked,{correct,distractors[0],distractors[1],distractors[2]}};std::shuffle(e.order.begin(),e.order.end(),rng_);a.entries.push_back(e);}
  r.retryAt=add(now,cooldown);r.last={};r.attempt=std::move(a);return true;
 }
 View status(Identity id,Balance b,Tick now){
  if(!room(id))return{};auto it=players_.find(id);if(it==players_.end())return {eligible(b)?Phase::Ready:Phase::Locked,eligible(b)};
  auto&r=it->second;invalidate(r,b,now);if(!eligible(b)&&r.last.phase!=Phase::Completed)return{};
  if(r.attempt){const auto&a=*r.attempt;const auto&e=a.entries[a.index];const auto&q=bank[e.question];View v{Phase::Question,false,remain(now,r.retryAt),a.index+1,unsigned(a.entries.size()),a.correct,0,a.token};v.prompt.text=q.text;for(unsigned k=0;k<4;++k)v.prompt.choices[k]=q.choices[e.order[k]];return v;}
  if((r.last.phase==Phase::Completed||r.last.phase==Phase::Expired)&&now>=r.retryAt)r.last={};
  if(r.last.phase==Phase::Expired)return {Phase::Expired,false,remain(now,r.retryAt)};
  if(r.last.phase==Phase::Completed){auto v=r.last;v.giftAvailable=!r.gifted&&eligible(b);v.remainingCooldown=remain(now,r.retryAt);return v;}
  return {eligible(b)?Phase::Ready:Phase::Locked,!r.gifted&&eligible(b),remain(now,r.retryAt)};
 }
 template<class Credit> bool answer(Identity id,std::uint64_t token,unsigned question,unsigned option,Balance b,Tick now,Credit&&credit){
  auto it=players_.find(id);if(it==players_.end())return false;auto&r=it->second;invalidate(r,b,now);if(!r.attempt||option>=4)return false;auto&a=*r.attempt;if(a.token!=token||a.index+1!=question)return false;const auto&e=a.entries[a.index];const auto& q=bank[e.question];if(e.order[option]==q.correct){++a.correct;if(a.tier==Tier::Fifteen){if(q.level==0&&q.mercy)++a.mercyCorrect;else if(q.level==2)++a.hardCorrect;}}++a.index;
  if(a.index==a.entries.size()){const unsigned amount=earned(a.tier,a.correct,a.mercyCorrect,a.hardCorrect); View receipt{Phase::Completed,false,remain(now,r.retryAt),a.index,a.index,a.correct,amount,a.token};r.attempt.reset();if(amount&&!credit(int(amount))){r.last={};r.last.phase=Phase::Expired;return false;}r.last=receipt;}
  return true;
 }
 void abandon(Identity id){auto it=players_.find(id);if(it!=players_.end()&&it->second.attempt)close(it->second,Phase::Expired);}
 // Disconnect retains the same host-room identity's one-time gift/cooldown.
 // Host room restart and new solo session reset the existing bankroll too.
 void disconnect(Identity id){abandon(id);}
};
static_assert(bank.size()==150);
}

#endif // isolated Recovery V006
