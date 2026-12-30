#pragma once
// Private successor prototype. Deliberately does not include or modify the legacy wire.
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <mutex>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
namespace Poker3D::RecoveryImpossible {
using Identity=std::uint64_t; using Clock=std::chrono::steady_clock; using Tick=Clock::time_point;
inline constexpr auto Duration=std::chrono::seconds(240), Retry=std::chrono::seconds(300);
inline constexpr int Reward=5000, Threshold=1000, ChipLimit=1000000;
struct Balance {int money{},chips{},escrow{}; bool clear{},atDesk{},otherRecoveryActive{};};
inline bool eligible(Balance b){return b.clear&&b.atDesk&&!b.otherRecoveryActive&&b.money>=0&&b.chips>=0&&b.escrow==0&&std::int64_t(b.money)+b.chips+b.escrow<Threshold;}
// These are host-read facts, not request fields. A live host adapter serializes wallet/game state with this service.
struct Session {Identity identity{};std::uint64_t connection{};bool authenticated{};bool operator==(const Session&)const=default;};
enum class Category {Generic,Wh,History,Practical};
struct Mc {std::string prompt;std::array<std::string,6> choices;unsigned correct{};Category category=Category::Generic;std::vector<std::string> facts{};bool notesBacked{};};
enum class Match {Exact,ExactCode,UniqueWord};
struct Typed {std::string prompt;std::vector<std::string> aliases;Match match=Match::Exact;std::vector<std::string> excluded;Category category=Category::Generic;std::vector<std::string> facts{};bool notesBacked{};};
struct Bank {std::vector<Mc> mc;std::vector<Typed> typed;};
inline std::optional<std::string> normalize(std::string_view raw,bool exactCode=false){
 if(raw.empty()||raw.size()>96)return{};
 std::string out;bool space=false;
 for(unsigned char c:raw){if(c<32||c>126)return{};if(c==' '){space=!out.empty();continue;}if(space){out.push_back(' ');space=false;}if(c>='A'&&c<='Z')c+=32;out.push_back(char(c));}
 // End punctuation is harmless only for words. Numeric and signed/date answers stay exact.
 if(!exactCode&&std::none_of(out.begin(),out.end(),[](char c){return c>='0'&&c<='9';})){
   while(!out.empty()&&(out.back()=='.'||out.back()=='!'||out.back()=='?'))out.pop_back();
 }
 if(out.empty())return{};
 return out;
}
inline bool alphaWord(std::string_view s){return !s.empty()&&std::all_of(s.begin(),s.end(),[](char c){return c>='a'&&c<='z';});}
inline unsigned editDistance(std::string_view a,std::string_view b){std::array<unsigned,97> p{},n{};for(unsigned j=0;j<=b.size();++j)p[j]=j;for(unsigned i=1;i<=a.size();++i){n[0]=i;for(unsigned j=1;j<=b.size();++j)n[j]=std::min({n[j-1]+1,p[j]+1,p[j-1]+unsigned(a[i-1]!=b[j-1])});p=n;}return p[b.size()];}
inline bool typedCorrect(Typed const&q,std::string_view raw){auto n=normalize(raw,q.match==Match::ExactCode);if(!n)return false;
 for(auto const& bad:q.excluded){auto v=normalize(bad,q.match==Match::ExactCode);if(v&&*v==*n)return false;}
 for(auto const& a:q.aliases){auto v=normalize(a,q.match==Match::ExactCode);if(v&&*v==*n)return true;}
 if(q.match!=Match::UniqueWord||!alphaWord(*n)||n->size()<4)return false;
 // Only explicitly authored single unique-word questions use tolerance. Never numeric/date, negative or multiple answers.
 for(auto const&a:q.aliases){auto v=normalize(a);if(!v||!alphaWord(*v)||v->size()<5)continue;const unsigned tolerance=v->size()>=10?2:1;if(editDistance(*v,*n)<=tolerance){
  // If the response sits within the same or closer radius of a curated confusable wrong word, reject it.
  bool ambiguous=false;for(auto const&b:q.excluded){auto w=normalize(b);if(w&&alphaWord(*w)&&editDistance(*w,*n)<=editDistance(*v,*n))ambiguous=true;}
  if(!ambiguous)return true;
 }}return false;
}
inline bool validBank(Bank const& b){if(b.mc.size()<8||b.typed.size()<2)return false;std::set<std::string> prompts;auto printable=[](std::string const&s){return !s.empty()&&s.size()<=360&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32&&c<=126;});};
 const bool themed=std::any_of(b.mc.begin(),b.mc.end(),[](auto const&q){return q.category!=Category::Generic;})||std::any_of(b.typed.begin(),b.typed.end(),[](auto const&q){return q.category!=Category::Generic;});
 auto factsValid=[&](auto const&q){if(themed&&(q.category==Category::Generic||q.facts.empty()||(q.category==Category::Wh&&!q.notesBacked)))return false;std::set<std::string> f;for(auto const&v:q.facts)if(v.empty()||!f.insert(v).second)return false;return true;};
 for(auto const&q:b.mc){if(!factsValid(q)||!printable(q.prompt)||!prompts.insert(q.prompt).second||q.correct>=6)return false;std::set<std::string> c;for(auto const&v:q.choices)if(!printable(v)||v.size()>120||!c.insert(v).second)return false;}
 for(auto const&q:b.typed){if(!factsValid(q)||!printable(q.prompt)||!prompts.insert(q.prompt).second||q.aliases.empty()||q.aliases.size()>12||q.excluded.size()>30)return false;for(auto const&v:q.aliases){auto norm=normalize(v);if(!norm)return false;if(q.match==Match::UniqueWord&&(!alphaWord(*norm)||norm->size()<5))return false;}for(auto const&v:q.excluded)if(!normalize(v))return false;}
 return true;}
struct Selection {std::vector<unsigned> mc,typed;};
inline std::optional<Selection> choose(Bank const& b,std::mt19937_64& rng){
 std::vector<unsigned> mi(b.mc.size()),ti(b.typed.size());for(unsigned n=0;n<mi.size();++n)mi[n]=n;for(unsigned n=0;n<ti.size();++n)ti[n]=n;std::shuffle(mi.begin(),mi.end(),rng);std::shuffle(ti.begin(),ti.end(),rng);
 Selection out;std::set<std::string> used;const bool themed=std::any_of(b.mc.begin(),b.mc.end(),[](auto const&q){return q.category!=Category::Generic;});
 auto fits=[&](auto const&q){return std::none_of(q.facts.begin(),q.facts.end(),[&](auto const&f){return used.contains(f);});};auto mark=[&](auto const&q){for(auto const&f:q.facts)used.insert(f);};auto unmark=[&](auto const&q){for(auto const&f:q.facts)used.erase(f);};
 // A real-history row is optional and globally capped at one. Themed forms
 // always have two practical MC and five/six WH MC; typed has at least one WH.
 std::function<bool(unsigned,unsigned,unsigned)> typed=[&](unsigned pos,unsigned history,unsigned wh){
  if(out.typed.size()==2)return !themed||(wh>=1&&history<=1);
  for(unsigned k=pos;k<ti.size();++k){auto i=ti[k];auto const&q=b.typed[i];unsigned h=history+(q.category==Category::History),w=wh+(q.category==Category::Wh);
   if((themed&&(q.category==Category::Generic||h>1))||!fits(q))continue;
   mark(q);out.typed.push_back(i);if(typed(k+1,h,w))return true;out.typed.pop_back();unmark(q);
  }return false;
 };
 std::function<bool(unsigned,unsigned,unsigned,unsigned)> mc=[&](unsigned pos,unsigned wh,unsigned history,unsigned practical){
  if(out.mc.size()==8)return (!themed||(practical==2&&((wh==6&&history==0)||(wh==5&&history==1))))&&typed(0,history,0);
  for(unsigned k=pos;k<mi.size();++k){auto i=mi[k];auto const&q=b.mc[i];unsigned w=wh+(q.category==Category::Wh),h=history+(q.category==Category::History),pr=practical+(q.category==Category::Practical);
   if(themed&&(w>6||h>1||pr>2||q.category==Category::Generic))continue;
   if(!fits(q)){continue;}mark(q);out.mc.push_back(i);if(mc(k+1,w,h,pr))return true;out.mc.pop_back();unmark(q);
  }return false;
 };
 if(!mc(0,0,0,0))return{};
 std::shuffle(out.mc.begin(),out.mc.end(),rng);std::shuffle(out.typed.begin(),out.typed.end(),rng);return out;
}
enum class Phase {Unavailable,Ready,MultipleChoice,Typed,Passed,Failed};
enum class PromptLabel {None, WhArchive, ReadingRoom};
inline PromptLabel labelFor(Category c,bool notesBacked){return c==Category::Wh?PromptLabel::WhArchive:notesBacked?PromptLabel::ReadingRoom:PromptLabel::None;}
inline bool canReadNotes(Balance b,bool active){return b.clear&&b.atDesk&&b.escrow==0&&!b.otherRecoveryActive&&!active;}
// No question count, progress, correct count, correctness hint, answer key or bank indices.
struct View {Phase phase=Phase::Unavailable;unsigned seconds{},retrySeconds{};std::uint64_t attempt{},promptToken{},receiptToken{};std::string prompt;std::array<std::string,4> choices;int chipsAwarded{};PromptLabel label=PromptLabel::None;bool studyNotesAvailable{};};
enum class Action {Start,Poll,Choice,Text,Cancel,Menu};
struct Intent {Action action=Action::Poll;std::uint64_t attempt{},promptToken{};unsigned choice{};std::string text;};
inline bool validTypedInput(std::string_view s){return !s.empty()&&s.size()<=96&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32&&c<=126;})&&std::any_of(s.begin(),s.end(),[](char c){return c!=' ';});}
inline bool validIntent(Intent const&i){switch(i.action){case Action::Start:case Action::Poll:case Action::Cancel:case Action::Menu:return !i.attempt&&!i.promptToken&&!i.choice&&i.text.empty();case Action::Choice:return i.attempt&&i.promptToken&&i.choice<4&&i.text.empty();case Action::Text:return i.attempt&&i.promptToken&&!i.choice&&validTypedInput(i.text);}return false;}
struct WalletHooks {
 // All callbacks run on the room-owner lane under the Authority lock. They must not reenter Authority.
 std::function<Balance(Session)> read;
 // Host checks same shared existing recovery lock/cooldown and reserves it for this attempt only; independent of any retry lockout.
 std::function<bool(Session,Tick)> reserve;
 std::function<void(Session)> release;
 // Atomic, exact once, available-chip credit only; no cash or gift changes. A failed transaction must have no effect.
 std::function<bool(Session,std::uint64_t,int)> creditChips;
};
class Authority {
 struct Item {bool typed{};unsigned index{};std::array<unsigned,4> order{};std::uint64_t token{};};
 struct Attempt {Session session;Tick deadline;std::uint64_t id{};std::vector<Item> items;unsigned at{};bool perfect=true;};
 struct Record {Tick retryAt=Tick::min();std::uint64_t seenConnection{};bool disconnected{};std::optional<Attempt> active;std::uint64_t receiptToken{};Phase final=Phase::Unavailable;};
 Bank bank_;WalletHooks hooks_;std::function<Tick()> now_;std::mt19937_64 random_;std::map<Identity,Record> players_;std::mutex lock_;
 std::uint64_t nonce(){std::uint64_t x=0;while(!x)x=random_();return x;}
 void close(Record&r,Phase phase,Tick now){auto s=r.active->session;r.receiptToken=phase==Phase::Passed?r.active->id:0;r.active.reset();r.final=phase;if(phase==Phase::Failed)r.retryAt=now+Retry;hooks_.release(s);}
 View snapshot(Record const&r,Balance b,Tick now){if(r.active){auto const&a=*r.active;auto const&i=a.items[a.at];View v;v.phase=i.typed?Phase::Typed:Phase::MultipleChoice;v.seconds=unsigned(std::chrono::ceil<std::chrono::seconds>(a.deadline-now).count());v.attempt=a.id;v.promptToken=i.token;if(i.typed){auto const&q=bank_.typed[i.index];v.prompt=q.prompt;v.label=labelFor(q.category,q.notesBacked);}else {auto const&q=bank_.mc[i.index];v.prompt=q.prompt;v.label=labelFor(q.category,q.notesBacked);for(unsigned k=0;k<4;++k)v.choices[k]=q.choices[i.order[k]];}return v;}
  View v;v.studyNotesAvailable=canReadNotes(b,false);v.retrySeconds=now<r.retryAt?unsigned(std::chrono::ceil<std::chrono::seconds>(r.retryAt-now).count()):0;if(r.final==Phase::Passed||r.final==Phase::Failed){v.phase=r.final;v.chipsAwarded=r.final==Phase::Passed?Reward:0;v.receiptToken=r.final==Phase::Passed?r.receiptToken:0;}else v.phase=eligible(b)&&now>=r.retryAt?Phase::Ready:Phase::Unavailable;return v;
 }
public:
 Authority(Bank b,WalletHooks h,std::function<Tick()> now=[] {return Clock::now();},std::uint64_t seed=std::random_device{}()):bank_(std::move(b)),hooks_(std::move(h)),now_(std::move(now)),random_(seed){if(!validBank(bank_)||!hooks_.read||!hooks_.reserve||!hooks_.release||!hooks_.creditChips||!now_)throw std::invalid_argument("invalid impossible host config");}
 View apply(Session caller,Intent const&i){std::scoped_lock guard(lock_);if(!caller.authenticated||!caller.identity||!caller.connection||!validIntent(i))return{};auto now=now_();auto b=hooks_.read(caller);auto it=players_.find(caller.identity);if(it==players_.end()){if(players_.size()>=64)return{};it=players_.emplace(caller.identity,Record{}).first;}auto&r=it->second;
  if(r.active&&r.active->session!=caller)return{}; // Rejoin requires a fresh connection, not inherited active attempt.
  if(caller.connection<r.seenConnection||(caller.connection==r.seenConnection&&r.disconnected))return{};
  if(caller.connection>r.seenConnection){r.seenConnection=caller.connection;r.disconnected=false;}
  if(r.active&&(!eligible(b)||now>=r.active->deadline)){auto ended=std::min(now,r.active->deadline);close(r,Phase::Failed,ended);}
  if(i.action==Action::Menu&&!r.active){r.final=Phase::Unavailable;return snapshot(r,b,now);}
  if(i.action==Action::Cancel){if(r.active)close(r,Phase::Failed,now);return snapshot(r,b,now);}
  if(i.action==Action::Start&&!r.active&&eligible(b)&&now>=r.retryAt){
   auto selection=choose(bank_,random_);if(!selection||!hooks_.reserve(caller,now))return snapshot(r,b,now);
   Attempt a{caller,now+Duration,nonce(),{},0,true};auto const& mc=selection->mc;auto const& ty=selection->typed;
   for(unsigned n=0;n<8;++n){const auto correct=bank_.mc[mc[n]].correct;std::array<unsigned,5> other{};unsigned z=0;for(unsigned k=0;k<6;++k)if(k!=correct)other[z++]=k;std::shuffle(other.begin(),other.end(),random_);Item x{false,mc[n],{correct,other[0],other[1],other[2]},nonce()};std::shuffle(x.order.begin(),x.order.end(),random_);a.items.push_back(x);}for(unsigned n=0;n<2;++n)a.items.push_back({true,ty[n],{},nonce()});r.final=Phase::Unavailable;r.receiptToken=0;r.active=std::move(a);
  }else if(r.active&&(i.action==Action::Choice||i.action==Action::Text)){
   auto&a=*r.active;auto const&x=a.items[a.at];if(i.attempt!=a.id||i.promptToken!=x.token||x.typed!=(i.action==Action::Text))return snapshot(r,b,now);
   const bool correct=x.typed?typedCorrect(bank_.typed[x.index],i.text):x.order[i.choice]==bank_.mc[x.index].correct;a.perfect=a.perfect&&correct;++a.at;
   if(a.at==a.items.size()){bool won=a.perfect&&b.chips<=ChipLimit-Reward&&hooks_.creditChips(caller,a.id,Reward);close(r,won?Phase::Passed:Phase::Failed,now);}
  }
  return snapshot(r,b,now);
 }
 // Authenticated disconnect event, with connection generation; stale events can't close newer sessions.
 void disconnect(Session s){std::scoped_lock guard(lock_);auto i=players_.find(s.identity);if(s.authenticated&&i!=players_.end()&&i->second.seenConnection==s.connection){auto&r=i->second;if(r.active&&r.active->session==s)close(r,Phase::Failed,std::min(now_(),r.active->deadline));r.disconnected=true;}}
 // Host frame poll expires inactive sessions even if no packet arrives.
 bool active(Identity id){std::scoped_lock guard(lock_);auto i=players_.find(id);return i!=players_.end()&&i->second.active.has_value();}
 void expire(){std::scoped_lock guard(lock_);auto now=now_();for(auto&[id,r]:players_)if(r.active&&(now>=r.active->deadline||!eligible(hooks_.read(r.active->session)))){auto ended=std::min(now,r.active->deadline);close(r,Phase::Failed,ended);}}
};
}
