#pragma once
#include "SkylinePhysics.h"
#include "ArcadeScoreUi.h"
#include <memory>
namespace SkylineLab {
namespace AS=Poker3D::ArcadeHighScores;
struct Inputs {AS::ScoreKeys score;bool plunger{},left{},right{},restart{},quit{};};
class Game {
 Board b_;std::unique_ptr<Physics> p_;AS::HostStore& store_;AS::ScoreController scores_;
 std::string run_,notice_;unsigned seed_{},serial_=1000,index_=0;bool armed_=false,charging_=false,saved_=false;double accumulator_=0,charge_=0,clock_=0;Inputs prior_{};
 static constexpr AS::BoardKey key{AS::Variant::SkylineCircuit,2,AS::Mode::Solo};
 static constexpr AS::BoardKey previousKey{AS::Variant::SkylineCircuit,1,AS::Mode::Solo};
 bool neutral(Inputs const& k)const{return !k.plunger&&!k.left&&!k.right&&!k.restart&&!k.quit&&!k.score.enter&&!k.score.escape&&!k.score.board&&!k.score.left&&!k.score.right&&!k.score.up&&!k.score.down&&std::none_of(k.score.letters.begin(),k.score.letters.end(),[](bool x){return x;});}
 void body(){p_=std::make_unique<Physics>(b_,seed_+index_*1739,serial_+index_,clock_+.7);}
 void complete(uint64_t now){if(saved_||b_.state!=BallState::Ended||b_.balls!=0||run_.empty())return;try{auto r=store_.complete(run_,AS::localSoloOwner,b_.score,now);scores_.offer(r);run_.clear();saved_=true;notice_="FINAL SCORE RECORDED";}catch(AS::StoreError const&){notice_="SCORE SAVE UNAVAILABLE | ENTER RETRY";}}
public:
 explicit Game(AS::HostStore& s):store_(s),scores_(s,std::string(AS::localSoloOwner),key,previousKey){}
 ~Game(){try{abandon();}catch(...){}}
 void abandon(){if(!run_.empty()){store_.abandon(run_,AS::localSoloOwner);run_.clear();}p_.reset();b_=Board{};armed_=charging_=saved_=false;accumulator_=charge_=clock_=0;}
 void open(uint64_t now){scores_.open(now);armed_=false;}
 bool start(unsigned seed,uint64_t now){(void)now;if(scores_.captures()||!run_.empty()||p_&&b_.state!=BallState::Ended)return false;run_=store_.begin(key,AS::localSoloOwner);b_=Board{};seed_=seed;serial_+=4;index_=0;clock_=0;body();armed_=charging_=saved_=false;accumulator_=charge_=0;notice_.clear();return true;}
 const Board& board()const{return b_;} const Physics* physics()const{return p_.get();} double charge()const{return charge_;} bool charging()const{return charging_;} auto panel()const{return scores_.panel();} const std::string& notice()const{return notice_;}
 void step(Inputs k,double seconds,uint64_t now,unsigned seed){
  auto old=prior_;prior_=k;
  if(!k.score.focus){armed_=charging_=false;charge_=accumulator_=0;scores_.update(k.score,now,false);return;}
  bool captured=scores_.captures();scores_.update(k.score,now,!p_||b_.state==BallState::Ended||!p_->fault.empty());
  if(captured||scores_.captures()){armed_=charging_=false;charge_=accumulator_=0;return;}
  if(!armed_){if(neutral(k))armed_=true;return;}
  if((k.quit&&!old.quit)||(k.score.escape&&!old.score.escape)){abandon();scores_.close();return;}
  if(!p_||b_.state==BallState::Ended||!p_->fault.empty()){
   if((k.score.enter&&!old.score.enter)||(k.restart&&!old.restart)){if(p_&&b_.state==BallState::Ended&&!saved_){complete(now);return;}if(p_&&!p_->fault.empty())abandon();start(seed,now);}return;}
  if(!std::isfinite(seconds)||seconds<0||seconds>.25){accumulator_=0;return;}
  if(b_.state==BallState::Ready||b_.state==BallState::Returned){if(k.plunger){charging_=true;charge_=std::min(1.,charge_+seconds/.85);}else if(charging_){if(charge_>0)p_->launch(charge_);charging_=false;charge_=0;}return;}
  accumulator_+=seconds;while(accumulator_+1e-10>=dt){accumulator_-=dt;p_->step(k.left,k.right);
   if(!p_->fault.empty()){notice_="PHYSICAL FAULT | R RESTART";store_.abandon(run_,AS::localSoloOwner);run_.clear();return;}
   if(b_.state==BallState::Ended){complete(now);return;}
   if(b_.state==BallState::Ready){clock_=p_->ht;index_++;body();armed_=false;accumulator_=0;return;}
   if(b_.state==BallState::Returned){armed_=false;accumulator_=0;return;}
  }
 }
};
}
