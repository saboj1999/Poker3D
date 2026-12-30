#pragma once
#if !defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST) && !__has_include("../.private-recovery-v006/RecoveryQuizBank.inl")
#error "Private V006 host data missing; use default legacy build or install private developer bundle"
#endif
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
// Legacy remainingCooldown packet range and active-timer envelope only.
// Normal tiers have NO retry cooldown; an attempt still expires after 300 seconds.
inline constexpr Tick cooldown=600,timeout=300;
struct Balance {int money{},chips{},escrow{}; bool clear{};};
inline bool eligible(Balance b){return b.clear&&b.money>=0&&b.chips>=0&&b.escrow==0&&std::int64_t(b.money)+b.chips+b.escrow<threshold;}
enum class Tier:unsigned {Five=0,Ten=1,Fifteen=2};
struct Plan {unsigned count,maxReward;};
inline constexpr unsigned maxReward=1000;
inline constexpr std::array<Plan,3> plans{{{5,100},{10,500},{15,maxReward}}};
// Whole, in-game chip rewards, computed exclusively by the authority from actual bank level.
constexpr unsigned earned(Tier tier,unsigned correct,unsigned mercyCorrect,unsigned hardCorrect){
 switch(tier){case Tier::Five:return 20*correct;case Tier::Ten:return 50*correct;case Tier::Fifteen:return 20*mercyCorrect+(940*hardCorrect)/12;}return 0;
}
inline constexpr bool valid(Tier t){return unsigned(t)<plans.size();}
enum class Domain:unsigned {General=0,Math=1,Order=2,Deduction=3,Transform=4,Notes=5,History=6};
struct Question{std::string_view text;std::array<std::string_view,6> choices;unsigned correct;unsigned level;bool mercy{},rare{};Domain domain=Domain::General;};
// Human casino history, White House lore, table rules and practical reasoning. No betting advice.
inline constexpr std::array bank{
#if defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
#include "../tests/RecoveryV006SyntheticBank.inl"
#else
#include "../.private-recovery-v006/RecoveryQuizBank.inl"
#endif
};
// A malformed content bank must fail at compile time, never leave a guest with
// an unencodable question or an impossible quota. Existing packet fields remain unchanged.
constexpr bool printableField(std::string_view field){
 if(field.empty()||field.size()>80)return false;
 for(char c:field)if(c<32||c>126)return false;
 return true;
}
constexpr bool bankValid(){
 std::array<unsigned,3> levels{},notes{},history{},practical{},mathTier{};unsigned mercy=0,nonHistoryMercy=0,rare=0,math=0;
 for(unsigned i=0;i<bank.size();++i){const auto&q=bank[i];
  if(q.level>2||q.correct>=6||unsigned(q.domain)>6||!printableField(q.text))return false;
  if(q.domain==Domain::Notes&&!q.text.starts_with("WH ARCHIVE: "))return false;
  if(q.domain==Domain::History&&!q.text.starts_with("READING ROOM: "))return false;
  for(unsigned j=0;j<i;++j)if(bank[j].text==q.text)return false;
  for(unsigned j=0;j<q.choices.size();++j){if(!printableField(q.choices[j]))return false;for(unsigned k=0;k<j;++k)if(q.choices[j]==q.choices[k])return false;}
  ++levels[q.level];math+=q.domain==Domain::Math;
  if(q.mercy){if(q.level!=0||q.rare||q.domain==Domain::Notes)return false;++mercy;nonHistoryMercy+=q.domain!=Domain::History;}
  if(q.rare){if(q.level!=2||q.domain!=Domain::Notes)return false;++rare;continue;}
  if(q.domain==Domain::Notes)++notes[q.level];else if(q.domain==Domain::History)++history[q.level];else if(q.domain==Domain::Deduction)++practical[q.level];else if(q.domain==Domain::Math)++mathTier[q.level];else return false;
 }
 return levels==std::array<unsigned,3>{50,50,50}&&notes==std::array<unsigned,3>{20,28,27}&&
        history==std::array<unsigned,3>{5,5,5}&&practical==std::array<unsigned,3>{22,14,13}&&
        mathTier==std::array<unsigned,3>{3,3,4}&&mercy==25&&nonHistoryMercy>=3&&rare==1&&math==10;
}
static_assert(bankValid(),"Recovery quiz bank violates prompt wire bounds, unique answers, or tier coverage");
// Private authority-only fact groups, spanning archive, history and real
// rules. Never display these masks or answer metadata to a recipient.
struct FactMask {std::uint64_t lo{},hi{};
 constexpr bool overlaps(FactMask b)const{return (lo&b.lo)||(hi&b.hi);}
 constexpr FactMask merged(FactMask b)const{return {lo|b.lo,hi|b.hi};}
};
inline constexpr std::array<FactMask,150> factMasks{{
#if defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
#include "../tests/RecoveryV006SyntheticMasks.inl"
#else
#include "../.private-recovery-v006/RecoveryQuizFactMasks.inl"
#endif
 }};
constexpr FactMask quizFactMask(unsigned i){return factMasks[i];}
constexpr bool factMaskValid(){for(unsigned i=0;i<bank.size();++i){auto q=bank[i].text;bool marked=q.starts_with("WH ARCHIVE: ")||q.starts_with("READING ROOM: ");auto m=factMasks[i];if(marked!=bool(m.lo||m.hi))return false;}return true;}
static_assert(factMaskValid(),"Every tagged question must have one or more private source fact keys");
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
 void close(Record& r,Phase phase){r.attempt.reset();r.retryAt=0;r.last={};r.last.phase=phase;}
 void invalidate(Record&r,Balance b,Tick now){if(r.attempt&&(!eligible(b)||now>=add(r.attempt->started,timeout)))close(r,Phase::Expired);}
public:
 explicit Authority(std::uint64_t seed=std::random_device{}()):rng_(seed){}
 // Each authority callback accepts only bounded, server-computed amounts; caller selects cash gift or quiz chips.
 template<class Credit> bool claimGift(Identity id,Balance b,Tick now,Credit&& credit){
  if(!room(id)||!eligible(b))return false;auto& r=players_[id];invalidate(r,b,now);if(r.gifted||r.attempt)return false;
  if(!credit(giftAmount))return false;r.gifted=true;r.last={};return true;
 }
 bool active(Identity id)const {auto it=players_.find(id);return it!=players_.end()&&it->second.attempt.has_value();}
 bool start(Identity id,Tier tier,Balance b,Tick now){
  if(!room(id)||!valid(tier)||!eligible(b))return false;auto&r=players_[id];invalidate(r,b,now);
  if(r.attempt||serial_==UINT64_MAX)return false;
  Attempt a; a.token=++serial_;a.tier=tier;a.started=now;
  // Story-heavy forms; cross-domain facts are exclusive, including mercy.
  // The rare historical-shell slip remains one in eight HARD attempts.
  std::array<std::vector<unsigned>,7> pools;std::vector<unsigned> mercy,rare,ordinary;
  const unsigned level=unsigned(tier);std::vector<unsigned> chosen;FactMask used{};
  for(unsigned i=0;i<bank.size();++i){const auto&q=bank[i];
   if(q.mercy&&q.level==0)mercy.push_back(i);
   if(q.level!=level)continue;
   if(q.rare)rare.push_back(i);
   else{pools[unsigned(q.domain)].push_back(i);if(q.domain!=Domain::Notes&&q.domain!=Domain::History)ordinary.push_back(i);}
  }
  auto draw=[&](std::vector<unsigned>&pool,unsigned count){
   if(!count)return true;std::shuffle(pool.begin(),pool.end(),rng_);
   for(unsigned i:pool){auto mask=quizFactMask(i);if(used.overlaps(mask))continue;chosen.push_back(i);used=used.merged(mask);if(--count==0)return true;}
   return false;
  };
  auto drawDomain=[&](Domain domain,unsigned count){return draw(pools[unsigned(domain)],count);};
  if(tier==Tier::Fifteen){
   unsigned notes=7;
   if(!rare.empty()&&std::uniform_int_distribution<unsigned>(0,7)(rng_)==0){if(!draw(rare,1))return false;--notes;}
   if(!drawDomain(Domain::Notes,notes)||!drawDomain(Domain::History,1)||!drawDomain(Domain::Deduction,3)||
      !drawDomain(Domain::Math,1)||!draw(mercy,3))return false;
  }else{
   const unsigned notes=tier==Tier::Five?2:4;
   if(!drawDomain(Domain::Notes,notes)||!drawDomain(Domain::History,1)||!draw(ordinary,plans[level].count-notes-1))return false;
  }
  if(chosen.size()!=plans[level].count)return false;
  std::shuffle(chosen.begin(),chosen.end(),rng_);
  for(auto picked:chosen){const auto correct=bank[picked].correct;std::array<unsigned,5> distractors{};unsigned used=0;for(unsigned j=0;j<6;++j)if(j!=correct)distractors[used++]=j;std::shuffle(distractors.begin(),distractors.end(),rng_);Entry e{picked,{correct,distractors[0],distractors[1],distractors[2]}};std::shuffle(e.order.begin(),e.order.end(),rng_);a.entries.push_back(e);}
  r.retryAt=add(now,cooldown);r.last={};r.attempt=std::move(a);return true;
 }
 View status(Identity id,Balance b,Tick now){
  if(!room(id))return{};auto it=players_.find(id);if(it==players_.end())return {eligible(b)?Phase::Ready:Phase::Locked,eligible(b)};
  auto&r=it->second;invalidate(r,b,now);if(!eligible(b)&&r.last.phase!=Phase::Completed)return{};
  if(r.attempt){const auto&a=*r.attempt;const auto&e=a.entries[a.index];const auto&q=bank[e.question];View v{Phase::Question,false,remain(now,r.retryAt),a.index+1,unsigned(a.entries.size()),0,0,a.token};v.prompt.text=q.text;for(unsigned k=0;k<4;++k)v.prompt.choices[k]=q.choices[e.order[k]];return v;}
  if(r.last.phase==Phase::Expired)return {Phase::Expired,false,0};
  if(r.last.phase==Phase::Completed){auto v=r.last;v.giftAvailable=!r.gifted&&eligible(b);v.remainingCooldown=0;return v;}
  return {eligible(b)?Phase::Ready:Phase::Locked,!r.gifted&&eligible(b),0};
 }
 template<class Credit> bool answer(Identity id,std::uint64_t token,unsigned question,unsigned option,Balance b,Tick now,Credit&&credit){
  auto it=players_.find(id);if(it==players_.end())return false;auto&r=it->second;invalidate(r,b,now);if(!r.attempt||option>=4)return false;auto&a=*r.attempt;if(a.token!=token||a.index+1!=question)return false;const auto&e=a.entries[a.index];const auto& q=bank[e.question];if(e.order[option]==q.correct){++a.correct;if(a.tier==Tier::Fifteen){if(q.level==0&&q.mercy)++a.mercyCorrect;else if(q.level==2)++a.hardCorrect;}}++a.index;
  if(a.index==a.entries.size()){const unsigned amount=earned(a.tier,a.correct,a.mercyCorrect,a.hardCorrect); View receipt{Phase::Completed,false,0,a.index,a.index,a.correct,amount,a.token};r.attempt.reset();r.retryAt=0;if(amount&&!credit(int(amount))){r.last={};r.last.phase=Phase::Expired;return false;}r.last=receipt;}
  return true;
 }
 // Explicit Continue/Open acknowledges a terminal receipt; cannot reset a live attempt.
 void acknowledge(Identity id){auto it=players_.find(id);if(it!=players_.end()&&!it->second.attempt&&(it->second.last.phase==Phase::Completed||it->second.last.phase==Phase::Expired))it->second.last={};}
 void abandon(Identity id){auto it=players_.find(id);if(it!=players_.end()&&it->second.attempt)close(it->second,Phase::Expired);}
 // Disconnect retains the same host-room identity's one-time gift.
 // Host room restart and new solo session reset the existing bankroll too.
 void disconnect(Identity id){abandon(id);}
};
static_assert(bank.size()==150);
}
