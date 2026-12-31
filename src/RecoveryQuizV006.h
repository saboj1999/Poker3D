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
#include <string>
#include <memory>
#include <span>
#include <fstream>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include "QuizProvisionHealth.h"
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
#if defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
inline constexpr std::array bank{
#include "../tests/RecoveryV006SyntheticBank.inl"
};
#endif
// A malformed content bank must fail at compile time, never leave a guest with
// an unencodable question or an impossible quota. Existing packet fields remain unchanged.
constexpr bool printableField(std::string_view field){
 if(field.empty()||field.size()>80)return false;
 for(char c:field)if(c<32||c>126)return false;
 return true;
}
constexpr bool bankValid(std::span<const Question> bank){
 if(bank.size()!=150)return false;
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

// Private authority-only fact groups, spanning archive, history and real
// rules. Never display these masks or answer metadata to a recipient.
struct FactMask {std::uint64_t lo{},hi{};
 constexpr bool overlaps(FactMask b)const{return (lo&b.lo)||(hi&b.hi);}
 constexpr FactMask merged(FactMask b)const{return {lo|b.lo,hi|b.hi};}
};
constexpr bool factMaskValid(std::span<const Question> bank,std::span<const FactMask> masks){
 if(bank.size()!=masks.size())return false;
 for(unsigned i=0;i<bank.size();++i){auto q=bank[i].text;bool marked=q.starts_with("WH ARCHIVE: ")||q.starts_with("READING ROOM: ");auto m=masks[i];if(marked!=bool(m.lo||m.hi))return false;}return true;
}
#if defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
inline constexpr std::array<FactMask,150> factMasks{{
#include "../tests/RecoveryV006SyntheticMasks.inl"
}};
constexpr FactMask quizFactMask(unsigned i){return factMasks[i];}
constexpr bool bankValid(){return bankValid(bank);}
constexpr bool factMaskValid(){return factMaskValid(bank,factMasks);}
static_assert(bankValid()&&factMaskValid());
#endif
// Runtime host-only data. No production bank or answer/notes include. The
// guest binary has the same code but never receives this file or reads it.
class Bank {
 std::array<std::array<std::string,7>,150> strings_{};
 std::array<Question,150> questions_{};
 std::array<FactMask,150> masks_{};
 std::vector<std::string> notes_;
 static std::vector<std::string_view> fields(std::string_view line){std::vector<std::string_view> out;while(true){auto p=line.find('\t');out.push_back(line.substr(0,p));if(p==line.npos)break;line.remove_prefix(p+1);}return out;}
 template<class T> static bool number(std::string_view s,T& n){if(s.empty())return false;auto r=std::from_chars(s.data(),s.data()+s.size(),n);return r.ec==std::errc{}&&r.ptr==s.data()+s.size();}
 static int nibble(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
public:
 Bank()=default;Bank(const Bank&)=delete;Bank& operator=(const Bank&)=delete;
 std::span<const Question> questions()const{return questions_;}
 std::span<const FactMask> masks()const{return masks_;}
 unsigned notesCount()const{return static_cast<unsigned>(notes_.size());}
 std::string_view note(unsigned i)const{return i<notes_.size()?std::string_view(notes_[i]):std::string_view{};}
 static std::shared_ptr<const Bank> load(const std::filesystem::path& path,QuizProvisionHealth::Health* health=nullptr){
  using namespace QuizProvisionHealth;
  reset(health);
  const auto accepted=bytes(path,1,512*1024,health);if(!accepted)return {};
  std::istringstream file(*accepted);
  set(health,Status::SchemaRejected);
  auto data=std::make_shared<Bank>();std::string line;if(!std::getline(file,line)||line!="P3D_RECOVERY_V006\t1")return {};
  set(health,Status::ContentRejected);
  unsigned row=0;
  while(std::getline(file,line)){
   if(line.size()>8192)return {};auto parts=fields(line);if(parts.empty())return {};
   if(parts[0]=="Q"){
    if(row>=150||parts.size()!=15||!data->notes_.empty())return {};
    auto& q=data->questions_[row];unsigned mercy=0,rare=0,domain=0;
    if(!number(parts[1],q.level)||!number(parts[2],q.correct)||!number(parts[3],mercy)||!number(parts[4],rare)||!number(parts[5],domain)||mercy>1||rare>1||domain>6||!number(parts[6],data->masks_[row].lo)||!number(parts[7],data->masks_[row].hi))return {};
    q.mercy=mercy!=0;q.rare=rare!=0;q.domain=Domain(domain);
    for(unsigned i=0;i<7;++i){if(!printableField(parts[8+i]))return {};data->strings_[row][i]=parts[8+i];}
    q.text=data->strings_[row][0];for(unsigned i=0;i<6;++i)q.choices[i]=data->strings_[row][i+1];++row;
   }else if(parts[0]=="N"){
    if(row!=150||parts.size()!=2||data->notes_.size()>=200||parts[1].empty()||parts[1].size()>4096||parts[1].size()%2)return {};
    std::string note;for(std::size_t i=0;i<parts[1].size();i+=2){const int hi=nibble(parts[1][i]),lo=nibble(parts[1][i+1]);if(hi<0||lo<0)return {};const char c=char(hi*16+lo);if(c!='\n'&&(c<32||c>126))return {};note+=c;}
    data->notes_.push_back(std::move(note));
   }else return {};
  }
  if(!file.eof()||row!=150||data->notes_.empty()||!bankValid(data->questions_)||!factMaskValid(data->questions_,data->masks_))return {};
  const auto archive=std::count_if(data->questions_.begin(),data->questions_.end(),[](const Question& q){return q.domain==Domain::Notes;});
  validated(health,*accepted,row,data->notesCount(),row,0,static_cast<unsigned>(archive));
  return data;
 }
};
inline std::shared_ptr<const Bank> loadHostBank(QuizProvisionHealth::Health* health=nullptr){
 using namespace QuizProvisionHealth;
 reset(health);
 const char* p=std::getenv("POKER3D_RECOVERY_BANK");if(!p||!*p)return {};
 try{const std::filesystem::path path(p);
  set(health,Status::PathRejected);
  if(!path.is_absolute()||std::filesystem::is_symlink(path))return {};
  if(!std::filesystem::exists(path)){set(health,Status::Missing);return {};}
  if(!std::filesystem::is_regular_file(path))return {};
  const auto canonical=std::filesystem::canonical(path),cwd=std::filesystem::canonical(std::filesystem::current_path());
  const auto relative=canonical.lexically_relative(cwd);if(!relative.empty()&&*relative.begin()!="..")return {};
  return Bank::load(canonical,health);
 }catch(...){set(health,Status::ReadFailed);return {};}
}

struct Prompt {std::string_view text;std::array<std::string_view,4> choices;};
enum class Phase:unsigned {Ready,Question,Completed,Locked,Expired};
struct View {Phase phase=Phase::Locked; bool giftAvailable{}; unsigned remainingCooldown{}; unsigned question{},count{},correct{},reward{}; std::uint64_t token{}; Prompt prompt{};unsigned notesCount{},notesPage{};std::string_view note{};};
struct Entry{unsigned question{};std::array<unsigned,4> order{};};
struct Attempt {std::uint64_t token{};Tier tier{};Tick started{};std::vector<Entry> entries;unsigned index{},correct{},mercyCorrect{},hardCorrect{};};
struct Record {bool gifted{};Tick retryAt{};std::optional<Attempt> attempt;View last{};};
class Authority {
 std::map<Identity,Record> players_; std::mt19937_64 rng_; std::uint64_t serial_=0;
 std::shared_ptr<const Bank> data_;
 std::span<const Question> questions()const{
#if defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
  if(!data_)return bank;
#endif
  return data_?data_->questions():std::span<const Question>{};
 }
 FactMask mask(unsigned i)const{
#if defined(POKER3D_RECOVERY_V006_SYNTHETIC_TEST)
  if(!data_)return factMasks[i];
#endif
  return data_->masks()[i];
 }
 bool room(Identity id)const {return id&&(players_.contains(id)||players_.size()<64);}
 static Tick add(Tick t,Tick d){return t>std::numeric_limits<Tick>::max()-d?std::numeric_limits<Tick>::max():t+d;}
 static unsigned remain(Tick now,Tick until){return unsigned(std::min<Tick>(until>now?until-now:0,cooldown));}
 void close(Record& r,Phase phase){r.attempt.reset();r.retryAt=0;r.last={};r.last.phase=phase;}
 void invalidate(Record&r,Balance b,Tick now){if(r.attempt&&(!eligible(b)||now>=add(r.attempt->started,timeout)))close(r,Phase::Expired);}
public:
 explicit Authority(std::uint64_t seed=std::random_device{}()):rng_(seed){}
 explicit Authority(std::shared_ptr<const Bank> data,std::uint64_t seed=std::random_device{}()):rng_(seed),data_(std::move(data)){}
 bool available()const{return questions().size()==150;}
 unsigned notesCount()const{return data_?data_->notesCount():0;}
 std::string_view note(unsigned i)const{return data_?data_->note(i):std::string_view{};}
 // Each authority callback accepts only bounded, server-computed amounts; caller selects cash gift or quiz chips.
 template<class Credit> bool claimGift(Identity id,Balance b,Tick now,Credit&& credit){
  if(!available()||!room(id)||!eligible(b))return false;auto& r=players_[id];invalidate(r,b,now);if(r.gifted||r.attempt)return false;
  if(!credit(giftAmount))return false;r.gifted=true;r.last={};return true;
 }
 bool active(Identity id)const {auto it=players_.find(id);return it!=players_.end()&&it->second.attempt.has_value();}
 bool start(Identity id,Tier tier,Balance b,Tick now){
  if(!available()||!room(id)||!valid(tier)||!eligible(b))return false;const auto bank=questions();auto&r=players_[id];invalidate(r,b,now);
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
   for(unsigned i:pool){auto fact=mask(i);if(used.overlaps(fact))continue;chosen.push_back(i);used=used.merged(fact);if(--count==0)return true;}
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
  if(!available()||!room(id))return{};const auto bank=questions();auto it=players_.find(id);if(it==players_.end())return {eligible(b)?Phase::Ready:Phase::Locked,eligible(b)};
  auto&r=it->second;invalidate(r,b,now);if(!eligible(b)&&r.last.phase!=Phase::Completed)return{};
  if(r.attempt){const auto&a=*r.attempt;const auto&e=a.entries[a.index];const auto&q=bank[e.question];View v{Phase::Question,false,remain(now,r.retryAt),a.index+1,unsigned(a.entries.size()),0,0,a.token};v.prompt.text=q.text;for(unsigned k=0;k<4;++k)v.prompt.choices[k]=q.choices[e.order[k]];return v;}
  if(r.last.phase==Phase::Expired)return {Phase::Expired,false,0};
  if(r.last.phase==Phase::Completed){auto v=r.last;v.giftAvailable=!r.gifted&&eligible(b);v.remainingCooldown=0;return v;}
  return {eligible(b)?Phase::Ready:Phase::Locked,!r.gifted&&eligible(b),0};
 }
 template<class Credit> bool answer(Identity id,std::uint64_t token,unsigned question,unsigned option,Balance b,Tick now,Credit&&credit){
  const auto bank=questions();auto it=players_.find(id);if(bank.empty()||it==players_.end())return false;auto&r=it->second;invalidate(r,b,now);if(!r.attempt||option>=4)return false;auto&a=*r.attempt;if(a.token!=token||a.index+1!=question)return false;const auto&e=a.entries[a.index];const auto& q=bank[e.question];if(e.order[option]==q.correct){++a.correct;if(a.tier==Tier::Fifteen){if(q.level==0&&q.mercy)++a.mercyCorrect;else if(q.level==2)++a.hardCorrect;}}++a.index;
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

}
