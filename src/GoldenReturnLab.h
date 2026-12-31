#pragma once
// Opt-in single-local-player developer-only laboratory. The private solver is
// provisioned separately; this public adapter owns no geometry or asset bytes.
#include "ArcadeHighScores.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <optional>
#include <cstdint>
#include <string_view>
namespace Poker3D::GoldenReturnLab {
namespace HS=ArcadeHighScores;
inline constexpr unsigned ballsPerGame=3;
inline constexpr HS::BoardKey board{HS::Variant::GoldenReturn,2,HS::Mode::Solo};
enum class Phase {Ready,Playing,Finished,Fault,Abandoned};
struct BallFrame {
 double x{},s{},height{},vx{},vs{},leftAngle{},rightAngle{};
 unsigned score{},rampEntries{},rampExits{},rampRollbacks{},returns{},leftHits{},rightHits{},rampAward{};
 bool rampMoving{};
 std::string reason;
};
struct View {
 Phase phase=Phase::Ready;unsigned ball=1,drains{};std::uint64_t score{};
 double charge{};BallFrame motion{};
};
template<class Solver>class Session {
 static_assert(Solver::fixedHz==480);
 HS::HostStore& store_;std::string owner_,run_;int seed_;View state_{};
 std::uint64_t settledScore_{};
 std::unique_ptr<Solver> solver_;
 std::optional<HS::Receipt> receipt_;
 void abandonRun(){if(!run_.empty()){store_.abandon(run_,owner_);run_.clear();}}
public:
 Session(HS::HostStore& store,std::string owner,int seed):store_(store),owner_(std::move(owner)),seed_(seed){
  if(!HS::ownerId(owner_)||seed_<0||seed_>1000000000)throw std::invalid_argument("invalid developer owner/seed");
  run_=store_.begin(board,owner_);
 }
 ~Session(){try{abandonRun();}catch(...){}}
 Session(const Session&)=delete;Session& operator=(const Session&)=delete;
 const View& view()const{return state_;}
 const std::optional<HS::Receipt>& receipt()const{return receipt_;}
 bool holdCharge(unsigned ticks){
  if(state_.phase!=Phase::Ready||!ticks||ticks>Solver::fixedHz)return false;
  state_.charge=std::min(1.,state_.charge+double(ticks)/Solver::fixedHz);return true;
 }
 bool release(){
  if(state_.phase!=Phase::Ready)return false;
  solver_=std::make_unique<Solver>(seed_+int(state_.ball-1)*899,state_.charge);
  state_.motion=solver_->frame();state_.charge=0.;state_.phase=Phase::Playing;return true;
 }
 bool step(bool left,bool right,unsigned ticks=1){
  if(state_.phase!=Phase::Playing||!ticks||ticks>Solver::fixedHz)return false;
  for(unsigned n=0;n<ticks&&state_.phase==Phase::Playing;++n){
   const bool moving=solver_->step(left,right);
   state_.motion=solver_->frame();
   if(state_.motion.score>HS::scoreLimit(board)-settledScore_){state_.phase=Phase::Fault;abandonRun();return false;}
   state_.score=settledScore_+state_.motion.score;
   if(!moving){
    if(state_.motion.reason!="center-drain"){state_.phase=Phase::Fault;abandonRun();return false;}
    settledScore_=state_.score;++state_.drains;
    if(state_.drains==ballsPerGame){state_.phase=Phase::Finished;return true;}
    ++state_.ball;state_.phase=Phase::Ready;state_.charge=0.;
    return true;
   }
  }
  return true;
 }
 // Only completed three real center drains may register a score result. A
 // cosmetic, side escape, stall, early close or aborted run never qualifies.
 std::optional<HS::Receipt> finish(std::uint64_t now){
  if(state_.phase!=Phase::Finished||state_.drains!=ballsPerGame)return {};
  if(receipt_)return receipt_;
  if(run_.empty())return {};
  receipt_=store_.complete(run_,owner_,state_.score,now);run_.clear();return receipt_;
 }
 std::optional<HS::Receipt> initials(std::string_view value,std::uint64_t now){
  if(!receipt_||receipt_->status!=HS::Status::Pending||!HS::initials(value))return {};
  receipt_=store_.claim(receipt_->ticket,owner_,value,now);return receipt_;
 }
 void leave(){if(state_.phase!=Phase::Finished){abandonRun();state_.phase=Phase::Abandoned;}}
};
}
