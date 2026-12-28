#pragma once
#include "BubbleSolo.h"
#include "CrapsSoloStation.h"
#include "CrapsSoloHud.h"
namespace Poker3D::BubbleSolo {
template<class Wallet> class Station {
 Machine<Wallet> machine_;
 std::array<bool,13> previous_{};
 unsigned rulePage_{},denomination_=1;
 Bet selected_=Bet::Pass;
 bool enterFence_{};
 std::string notice_;
public:
 explicit Station(Wallet& w):machine_(w){}
 bool active()const{return machine_.active();} bool busy()const{return machine_.busy();}
 bool consumeEnter()const{return active()||enterFence_;}
 auto view()const{return machine_.view();} auto seat()const{return machine_.seat();}
 const auto& state()const{return machine_.state();}
 unsigned amount()const{return CrapsRound::denominations[denomination_];}
 unsigned rulePage()const{return rulePage_;}
 auto selected()const{return selected_;}
 auto text()const{
  const auto v=view();auto t=CrapsSoloHud::active(state(),amount(),notice_,selected_,rulePage_);
  t.status="BUBBLE CRAPS | "+std::string(phaseLabel(v.phase))+"\n"+
    (v.point?"POINT "+std::to_string(v.point):"POINT OFF")+"  |  "+(v.seconds?std::to_string(v.seconds)+"s":"WAITING")+
    "\n"+(v.settledDice?"Dice "+std::to_string(v.settledDice->first)+" + "+std::to_string(v.settledDice->second)+" = "+std::to_string(v.settledDice->total()) :(notice_.empty()?"No settled result":notice_))+
    "\n"+(v.phase==Phase::Result?"LINE: "+std::string(eventLabel(v.line)):"Shooter "+(v.shooter?std::to_string(*v.shooter+1):std::string("NONE")))+
    "\nLIVE "+std::to_string(state().total())+"  LAST RETURN "+std::to_string(state().report().returned)+" NET "+std::to_string(state().report().net);
  if(rulePage_){
    // Traditional table is untimed; Bubble changes are allowed only before lock.
    auto replace=[&](std::string_view from,std::string_view to){if(auto at=t.selection.find(from);at!=std::string::npos)t.selection.replace(at,from.size(),to);};
    replace("Take down anytime; no new at point","Take down while open; no new at point");
    replace("Take down anytime; whole chips","Take down while open; whole chips");
    replace("Linked base required; X take down","Linked base; take down while open");
    t.controls="LEFT / RIGHT Page   R Back\nMachine timer continues while reading\nE / ESC Leave";
   }
  else if(v.phase==Phase::Waiting||v.phase==Phase::Betting)
    t.controls="LEFT / RIGHT Bet   UP / DOWN Size\nB Add bet   X Take down   BACKSPACE Undo\nR Rules   E Leave";
  else {
    const auto start=t.selection.find("ADD ");
    if(start!=std::string::npos){const auto end=t.selection.find("  |",start);if(end!=std::string::npos)t.selection.replace(start,end-start,"BET LOCKED");}
    // Preserve current bet and held amounts, but never advertise edits while locked.
    for(auto phrase:{"X takes this bet down","X take down","ENTER: free point roll"}){
      if(auto at=t.selection.find(phrase);at!=std::string::npos)t.selection.replace(at,std::char_traits<char>::length(phrase),"Changes closed");
    }
    t.controls=v.phase==Phase::Shooter&&v.shooter==seat()?"ENTER / ROLL button: launch\nBets closed; machine rolls at timeout\nR / HELP Rules   E Leave":
        v.phase==Phase::Rolling?"Dice rolling; bets locked\nNo result until settlement\nR / HELP Rules   E Leave":
        v.phase==Phase::Fault?"Machine fault; escrow retained\nNo automatic retry or duplicate debit\nR / HELP Rules   E Leave":
        (state().hasWagers()&&active()?"Result; next betting window after display\nR / HELP Rules   E Leave":"Result; returns to READY after display\nR / HELP Rules   E Leave");
  }
  if(!rulePage_&&v.phase==Phase::Waiting&&state().point()&&!state().hasWagers())
    t.controls+="\nENTER Free point continuation";
  return t;
 }
 template<class Draw> void update(CrapsSolo::Keys keys,Tick now,bool permitted,std::optional<unsigned> near,bool aimed,Draw&& draw){
  // Timers always run, even if the player is reading or moves away.
  machine_.tick(now,draw);
  const auto raw=keys.bits();auto edge=raw;
  for(unsigned i=0;i<edge.size();++i)edge[i]=raw[i]&&!previous_[i];previous_=raw;
  if(!keys.enter)enterFence_=false;
  if(active()){
   if(!permitted||near!=machine_.seat()||edge[0]||edge[1]){
    machine_.leave(now);rulePage_=0;enterFence_=keys.enter;return;
   }
  }else{
   if(permitted&&near&&aimed&&edge[0]&&machine_.enter(*near,now,true)){enterFence_=true;notice_="Choose a bet; first accepted starts 15s";}
   return;
  }
  if(edge[12]){rulePage_=rulePage_?0:1;return;}
  if(rulePage_){if(edge[8]!=edge[9])rulePage_=edge[8]?(rulePage_+rulePageCount-2)%rulePageCount+1:rulePage_%rulePageCount+1;return;}
  const auto options=state().menu();auto it=std::find(options.begin(),options.end(),selected_);if(it==options.end()){selected_=options.front();it=options.begin();}
  if(edge[8]!=edge[9]){const auto n=unsigned(it-options.begin());selected_=options[edge[8]?(n+options.size()-1)%options.size():(n+1)%options.size()];}
  if(edge[2]&&!edge[3]&&denomination_+1<CrapsRound::denominations.size())++denomination_;
  if(edge[3]&&!edge[2]&&denomination_)--denomination_;
  unsigned actions=unsigned(edge[4])+unsigned(edge[5])+unsigned(edge[6])+unsigned(edge[7])+unsigned(edge[10])+unsigned(edge[11]);
  if(actions!=1)return;
  if(edge[4])selected_=Bet::Pass;if(edge[5])selected_=Bet::DontPass;
  if(edge[7]){notice_=machine_.shoot(*machine_.seat(),now)?"Roll accepted":machine_.freePoint(now)?"Free continuation; no chips at risk":"Wait for your shooter window";return;}
  auto v=state().version();
  const auto r=edge[6]?machine_.undo(now,v):edge[11]?machine_.remove(now,v,selected_):machine_.add(now,v,selected_,amount());
  notice_=statusText(r);
 }
};
}
