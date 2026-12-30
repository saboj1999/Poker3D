#pragma once
#include "ArcadeHighScores.h"
#include <chrono>
#include <memory>
#include <set>
namespace Poker3D::ArcadeHighScores {
// Stable per-OS-user local profile only. SHA-256 of the fixed app-local profile
// namespace, never a Steam id, player name, machine serial or network identity.
inline constexpr std::string_view localSoloOwner="17cf3adf33f5635b4c3d7500cd3db3d296dbf29f6a7e0b3eecf0a5d009b9a8f4";
inline uint64_t utcNow(){auto t=std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();return t>0?uint64_t(t):0;}
struct ScoreKeys {std::array<bool,26> letters{};bool left{},right{},up{},down{},enter{},escape{},board{},focus=true;};
struct ScorePanel {std::string text,compact;bool capture{};};
class ScoreController {
 HostStore& store_;std::string owner_;BoardKey current_;std::optional<BoardKey> historical_;std::optional<Receipt> pending_;InitialEditor editor_;ScoreKeys prev_{};bool armed_=false;unsigned page_=0;std::string notice_;std::vector<PublicScore> currentRows_,pastRows_;bool cached_{};uint64_t lastRefresh_{};
 bool neutral(ScoreKeys const& k){return !k.left&&!k.right&&!k.up&&!k.down&&!k.enter&&!k.escape&&!k.board&&std::none_of(k.letters.begin(),k.letters.end(),[](bool v){return v;});}
 void refresh(uint64_t now){currentRows_=store_.leaderboard(current_,now);if(historical_)pastRows_=store_.leaderboard(*historical_,now);cached_=true;lastRefresh_=now;}
 void nextPending(uint64_t now){if(pending_)return;auto list=store_.resume(owner_,now);auto found=std::find_if(list.begin(),list.end(),[&](auto const&r){return r.board==current_||(historical_&&r.board==*historical_);});if(found!=list.end())offer(*found);}
public:
 ScoreController(HostStore& s,std::string owner,BoardKey current,std::optional<BoardKey> historical={}):store_(s),owner_(std::move(owner)),current_(current),historical_(historical){}
 void open(uint64_t now){armed_=false;page_=0;try{nextPending(now);refresh(now);}catch(StoreError const&){notice_="SCOREBOARD UNAVAILABLE | TRY H AGAIN";}}
 void close(){page_=0;armed_=false;prev_={};}
 void offer(Receipt const&r){if(r.status==Status::Pending&&(r.board==current_||(historical_&&r.board==*historical_))&&!pending_){pending_=r;editor_={};page_=0;armed_=false;notice_.clear();}}
 bool pending()const{return pending_.has_value();}bool captures()const{return pending_||page_!=0;}
 void error(std::string s){notice_=std::move(s);}
 std::optional<Receipt> pendingReceipt()const{return pending_;}
 // Focused entry only. Genuine key release is required after the panel opens;
 // one rising edge per key. No auto-submit and no supplied score.
 void update(ScoreKeys k,uint64_t now,bool allowBoard){
  ScoreKeys prev=prev_;prev_=k;
  if(!k.focus){armed_=false;return;}
  if(!armed_){if(neutral(k))armed_=true;return;}
  const auto edge=[](bool a,bool b){return a&&!b;};
  if(pending_){
   try{
    if(now>=pending_->expires){store_.cancel(pending_->ticket,owner_,now);pending_.reset();notice_="HIGH SCORE ENTRY EXPIRED";armed_=false;nextPending(now);return;}
    if(edge(k.escape,prev.escape)){auto r=store_.cancel(pending_->ticket,owner_,now);pending_.reset();notice_=r.status==Status::Saved?"SCORE ALREADY SAVED":"HIGH SCORE SKIPPED";armed_=false;nextPending(now);return;}
    if(edge(k.enter,prev.enter)){auto r=store_.claim(pending_->ticket,owner_,editor_.value(),now);pending_.reset();notice_=r.status==Status::Saved?(r.rank?"SCORE SAVED | RANK "+std::to_string(*r.rank):"SCORE SAVED | OUTSIDE TOP 10"):"HIGH SCORE ENTRY EXPIRED";armed_=false;refresh(now);nextPending(now);return;}
    if(edge(k.left,prev.left))editor_.key(InitialInput::Left);
    if(edge(k.right,prev.right))editor_.key(InitialInput::Right);
    if(edge(k.up,prev.up))editor_.key(InitialInput::Up);
    if(edge(k.down,prev.down))editor_.key(InitialInput::Down);
    for(unsigned i=0;i<26;++i)if(edge(k.letters[i],prev.letters[i]))editor_.type(char('A'+i));
   }catch(StoreError const&){notice_="SAVE UNAVAILABLE | ENTER RETRY / ESC SKIP";}
   return;
  }
  if(page_&&edge(k.escape,prev.escape)){page_=0;armed_=false;return;}
  if(allowBoard&&edge(k.board,prev.board)) {try{refresh(now);nextPending(now);if(!pending_)page_=(page_+1)%(historical_?3:2);}catch(StoreError const&){notice_="SCOREBOARD UNAVAILABLE | H RETRY";}armed_=false;return;}
  // Refresh only when entering H or once per 15 seconds during a focused session;
  // no disk access every render frame. Leave/return invokes explicit open().
  if(now>=lastRefresh_+15){try{refresh(now);}catch(StoreError const&){cached_=false;lastRefresh_=now;} }
 }
 ScorePanel panel()const{ScorePanel p;p.capture=captures();if(!currentRows_.empty())p.compact="BEST "+currentRows_[0].initials+" "+std::to_string(currentRows_[0].score);else p.compact=cached_?"BEST --":"SCORES UNAVAILABLE";if(notice_.starts_with("SCORES UNAVAILABLE"))p.compact="SCORES UNAVAILABLE";
  if(pending_){p.text="NEW HIGH SCORE\n"+std::string(label(pending_->board.variant))+"\n"+std::to_string(pending_->score)+" POINTS\n\nENTER 3 INITIALS\n";auto value=editor_.value();for(unsigned i=0;i<3;++i){p.text+=(i==editor_.cursor()?"[":" ");p.text+=value[i];p.text+=(i==editor_.cursor()?"]":" ");p.text+=' ';}p.text+="\n\nTYPE A-Z OR ARROW KEYS\nENTER SAVE | ESC SKIP";if(!notice_.empty())p.text+="\n"+notice_;return p;}
  if(page_){p.text=std::string(label(current_.variant))+"\n"+(page_==2?"PREVIOUS RULES | TOP 10":"SOLO HIGH SCORES | TOP 10")+"\n\n";auto const& rows=page_==2?pastRows_:currentRows_;for(unsigned i=0;i<10;++i){p.text+=std::to_string(i+1);p.text+=(i<9?".  ":". ");p.text+=i<rows.size()?rows[i].initials+"  "+std::to_string(rows[i].score):"---  --";p.text+='\n';}p.text+="\nH NEXT | ESC CLOSE";return p;}
  p.text=notice_;return p;
 }
};
}
