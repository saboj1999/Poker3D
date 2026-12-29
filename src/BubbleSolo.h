#pragma once
#include "CrapsSoloHost.h"
#include <cstdint>
#include <optional>
#include <string_view>
// Private fictional in-game electronic solo preview. Shared existing #39
// authority owns every exact bet, settlement and wallet transaction.
namespace Poker3D::BubbleSolo {
using namespace CrapsSolo;
using Tick=std::uint64_t;
enum class Phase {Waiting,Betting,Shooter,Rolling,Result,Fault};
enum class LineEvent {None,ComeoutDecision,PointSet,PointMade,SevenOut,PointRetained};
inline constexpr Tick bettingMs=15000,shooterMs=10000,rollingMs=900,resultMs=5000;
struct PublicView {
 Phase phase{};unsigned point{};std::optional<unsigned> shooter;
 unsigned seconds{};std::optional<Dice> settledDice;LineEvent line{};
 std::uint64_t revision{};
};
inline LineEvent lineEvent(unsigned prior,Dice d){
 const auto n=d.total();
 if(!prior)return numberIndex(n)?LineEvent::PointSet:LineEvent::ComeoutDecision;
 return n==prior?LineEvent::PointMade:n==7?LineEvent::SevenOut:LineEvent::PointRetained;
}
inline std::string_view eventLabel(LineEvent e){
 switch(e){case LineEvent::ComeoutDecision:return "COME-OUT DECISION";case LineEvent::PointSet:return "POINT SET";
 case LineEvent::PointMade:return "POINT MADE";case LineEvent::SevenOut:return "SEVEN OUT";
 case LineEvent::PointRetained:return "POINT RETAINED";default:return "";}
}
inline std::string_view phaseLabel(Phase p){
 switch(p){case Phase::Waiting:return "READY";case Phase::Betting:return "BETS OPEN";case Phase::Shooter:return "BETS CLOSED";case Phase::Rolling:return "ROLLING";case Phase::Result:return "RESULT";default:return "CHECK TABLE";}
}
template<class Wallet> class Machine{
 Host<Wallet> host_;
 std::optional<unsigned> seat_;
 bool claimed_{},freePoint_{},fault_{};
 Tick now_{},until_{};
 Phase phase_=Phase::Waiting;
 std::optional<Dice> settled_;
 LineEvent line_{};
 unsigned prior_{};
 std::uint64_t revision_{};
 bool qualifying()const{return host_.state().amount(Bet::Pass)||host_.state().amount(Bet::DontPass);}
 void set(Phase p,Tick duration=0){phase_=p;until_=now_+duration;++revision_;}
 void releaseIfEmpty(){if(!seat_&&claimed_&&!host_.state().hasWagers()&&(phase_==Phase::Waiting||phase_==Phase::Result)){host_.leave();claimed_=false;}}
 bool acceptTime(Tick t){if(t<now_)return false;now_=t;return true;}
 bool betting()const{return (phase_==Phase::Waiting||phase_==Phase::Betting)&&bool(seat_)&&!fault_;}
 void beginIfNeeded(){if(phase_==Phase::Waiting){settled_.reset();line_=LineEvent::None;set(Phase::Betting,bettingMs);}}
 void reconcileEmpty(){
  if(!host_.state().hasWagers()&&!freePoint_&&phase_==Phase::Betting)set(Phase::Waiting);
 }
 void beginRoll(){prior_=host_.state().point();settled_.reset();line_=LineEvent::None;set(Phase::Rolling,rollingMs);}
public:
 explicit Machine(Wallet& w):host_(w){}
 bool active()const{return seat_.has_value();}
 bool busy()const{return active()||host_.state().hasWagers()||phase_==Phase::Betting||phase_==Phase::Shooter||phase_==Phase::Rolling;}
 const auto& state()const{return host_.state();}
 std::optional<unsigned> seat()const{return seat_;}
 PublicView view()const{
  const auto seconds=until_>now_?unsigned((until_-now_+999)/1000):0;
  return {phase_,state().point(),phase_==Phase::Shooter?seat_:std::nullopt,seconds,
          phase_==Phase::Result?settled_:std::nullopt,phase_==Phase::Result?line_:LineEvent::None,revision_};
 }
 bool enter(unsigned seat,Tick t,bool permitted){
  if(!acceptTime(t)||!permitted||seat>=4||seat_||fault_)return false;
  if(!claimed_){if(!host_.claim(true))return false;claimed_=true;}
  seat_=seat;++revision_;if(phase_==Phase::Waiting&&state().hasWagers())beginIfNeeded();return true;
 }
 void leave(Tick t){if(!acceptTime(t)||!seat_)return;seat_.reset();++revision_;releaseIfEmpty();}
 Status add(Tick t,Version v,Bet b,unsigned amount){
  if(!acceptTime(t)||!betting()||(phase_==Phase::Betting&&now_>=until_))return Status::Locked;
  const auto r=host_.placeBet(v,b,amount,true,0);
  if(r==Status::Applied){beginIfNeeded();++revision_;}
  return r;
 }
 Status undo(Tick t,Version v){
  if(!acceptTime(t)||!betting()||(phase_==Phase::Betting&&now_>=until_))return Status::Locked;
  auto r=host_.undo(v,true,0);if(r==Status::Applied){++revision_;reconcileEmpty();}return r;
 }
 Status remove(Tick t,Version v,Bet b){
  if(!acceptTime(t)||!betting()||(phase_==Phase::Betting&&now_>=until_))return Status::Locked;
  auto r=host_.takeDown(v,b,true,0);if(r==Status::Applied){++revision_;reconcileEmpty();}return r;
 }
 // Explicit free continuation only if established point remains and no
 // escrow exists. Ordinary completely idle come-out cannot auto-roll.
 bool freePoint(Tick t){
  if(!acceptTime(t)||!betting()||phase_!=Phase::Waiting||state().hasWagers()||!state().point())return false;
  freePoint_=true;beginIfNeeded();return true;
 }
 bool shoot(unsigned seat,Tick t){
  if(!acceptTime(t)||phase_!=Phase::Shooter||seat_!=seat||now_>=until_||!qualifying())return false;
  beginRoll();return true;
 }
 template<class Draw> void tick(Tick t,Draw&& draw){
  if(!acceptTime(t)||fault_)return;
  if(phase_==Phase::Betting&&now_>=until_){
   if(!state().hasWagers()&&!freePoint_){set(Phase::Waiting);releaseIfEmpty();return;}
   if(seat_&&qualifying())set(Phase::Shooter,shooterMs);
   else beginRoll(); // no eligible shooter: machine launches at lock
   return;
  }
  if(phase_==Phase::Shooter&&(!seat_||now_>=until_)){beginRoll();return;}
  if(phase_==Phase::Rolling&&now_>=until_){
   if(!claimed_){fault_=true;set(Phase::Fault);return;}
   const auto status=host_.roll(state().version(),true,0,std::forward<Draw>(draw));
   if(status!=Status::Applied){fault_=true;set(Phase::Fault);return;}
   settled_=state().lastDice();line_=lineEvent(prior_,*settled_);freePoint_=false;set(Phase::Result,resultMs);releaseIfEmpty();return;
  }
  if(phase_==Phase::Result&&now_>=until_){
   settled_.reset();line_=LineEvent::None;set(Phase::Waiting);
   // At most one admitted roll while away; unresolved independent bets
   // remain escrowed and await explicit return. No surprise repeat debits.
   if(seat_&&state().hasWagers())beginIfNeeded();else releaseIfEmpty();
  }
 }
};
}
