#pragma once
#include "SinkBallPhysics.h"
#include "ArcadeScoreUi.h"
#include <memory>
namespace SinkBallLab {
namespace AS=Poker3D::ArcadeHighScores;
struct Inputs { AS::ScoreKeys score; bool plunger{},left{},right{},restart{},quit{};};
class Game {
 SinkBallV003::Session session_; std::unique_ptr<Physics> physics_; AS::HostStore& store_; AS::ScoreController scores_;
 std::string run_,notice_; unsigned seed_{},serial_=1000,ballIndex_=0; bool armed_=false,charging_=false,finished_=false;double accumulator_=0,charge_=0; Inputs prior_{};
 static constexpr AS::BoardKey board{AS::Variant::SinkABall,2,AS::Mode::Solo};
 bool neutral(Inputs const& k)const{return !k.plunger&&!k.left&&!k.right&&!k.restart&&!k.quit&&!k.score.enter&&!k.score.escape&&!k.score.board&&!k.score.left&&!k.score.right&&!k.score.up&&!k.score.down&&std::none_of(k.score.letters.begin(),k.score.letters.end(),[](bool b){return b;});}
 int ballSeed()const{return int((seed_+1)*9187+ballIndex_*1739);}
 void newBody(){physics_=std::make_unique<Physics>(session_,session_.body);physics_->ready(ballSeed());}
 void complete(uint64_t now){if(finished_||session_.state!=SinkBallV003::State::GameOver||session_.drainedCount!=3)return;try{auto r=store_.complete(run_,AS::localSoloOwner,session_.score,now);scores_.offer(r);run_.clear();finished_=true;notice_="FINAL SCORE RECORDED";}catch(AS::StoreError const&){notice_="SCORE SAVE UNAVAILABLE | ENTER RETRY";}}
public:
 explicit Game(AS::HostStore& store):store_(store),scores_(store,std::string(AS::localSoloOwner),board,AS::BoardKey{AS::Variant::SinkABall,1,AS::Mode::Solo}){}
 ~Game(){try{abandon();}catch(...){}}
 void abandon(){if(!run_.empty()){store_.abandon(run_,AS::localSoloOwner);run_.clear();}physics_.reset();session_=SinkBallV003::Session{};charging_=armed_=finished_=false;accumulator_=charge_=0;}
 void open(uint64_t now){scores_.open(now);armed_=false;}
 bool start(unsigned seed,uint64_t now){if(scores_.captures()||!run_.empty()||session_.state!=SinkBallV003::State::Idle&&session_.state!=SinkBallV003::State::GameOver&&session_.state!=SinkBallV003::State::Fault)return false;run_=store_.begin(board,AS::localSoloOwner);seed_=seed;ballIndex_=0;serial_+=4;session_.Begin(5,serial_);newBody();charging_=armed_=finished_=false;accumulator_=charge_=0;notice_.clear();return true;}
 const auto& session()const{return session_;} const Physics* physics()const{return physics_.get();} double charge()const{return charge_;} bool charging()const{return charging_;} bool completeSaved()const{return finished_;} auto scorePanel()const{return scores_.panel();} const std::string& notice()const{return notice_;}
 void step(Inputs k,double dt,uint64_t now,unsigned seed){
  Inputs old=prior_;prior_=k;
  if(!k.score.focus){armed_=false;charging_=false;charge_=accumulator_=0;scores_.update(k.score,now,false);return;}
  const bool capture=scores_.captures();scores_.update(k.score,now,session_.state==SinkBallV003::State::Idle||session_.state==SinkBallV003::State::GameOver||session_.state==SinkBallV003::State::Fault);
  if(capture||scores_.captures()){armed_=false;charging_=false;charge_=accumulator_=0;return;}
  if(!armed_){if(neutral(k))armed_=true;return;}
  if(k.quit&&!old.quit||k.score.escape&&!old.score.escape){abandon();scores_.close();return;}
  if(session_.state==SinkBallV003::State::Idle||session_.state==SinkBallV003::State::Fault||session_.state==SinkBallV003::State::GameOver){
   if(k.score.enter&&!old.score.enter||k.restart&&!old.restart){if(session_.state==SinkBallV003::State::GameOver&&!finished_){complete(now);return;}if(session_.state==SinkBallV003::State::Fault)abandon();start(seed,now);}return;
  }
  if(!std::isfinite(dt)||dt<0||dt>.25){accumulator_=0;return;}
  if(session_.state==SinkBallV003::State::Ready||session_.state==SinkBallV003::State::RetryReady){
   if(k.plunger){charging_=true;charge_=std::min(1.,charge_+dt/.85);}else if(charging_){physics_->launch(ballSeed(),charge_);charging_=false;charge_=0;}return;
  }
  accumulator_+=dt;while(accumulator_+1e-10>=fixedStep){accumulator_-=fixedStep;physics_->step({k.left,k.right});
   auto const& reason=physics_->reason;
   if(!reason.empty()&&reason!="center-drain"&&reason!="outside-bypass-drain"){session_.state=SinkBallV003::State::Fault;notice_="PHYSICAL FAULT | R RESTART";store_.abandon(run_,AS::localSoloOwner);run_.clear();return;}
   if(session_.state==SinkBallV003::State::GameOver){complete(now);return;}
   if(session_.state==SinkBallV003::State::Ready&&session_.body==0){session_.SupplyNewBody(serial_+ ++ballIndex_);newBody();armed_=false;accumulator_=0;return;}
   if(session_.state==SinkBallV003::State::RetryReady){armed_=false;accumulator_=0;return;}
  }
 }
};
}
