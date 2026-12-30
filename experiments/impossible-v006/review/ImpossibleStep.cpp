// Isolated synthetic developer runner. No live bank, network, native game,
// real wallet, persistent account files or player data.
#include "RecoveryImpossibleUi.h"
#include "RecoveryImpossibleIntegration.h"
#include <iostream>
#include <sstream>
using namespace Poker3D::RecoveryImpossible;
#if __has_include("RecoveryStudyNotes.inl")
inline constexpr std::array notes{
#include "RecoveryStudyNotes.inl"
};
#else
inline constexpr std::array<std::string_view,2> notes{"SYNTHETIC PREVIEW NOTES","Public approved notes are provisioned separately."};
#endif
Bank makeSynthetic(){Bank b;for(unsigned i=0;i<12;++i)b.mc.push_back({"Synthetic exercise "+std::to_string(i)+": select the word correct.",{"correct","sample A","sample B","sample C","sample D","sample E"},0});b.typed.push_back({"Synthetic practice: type SAMPLEWORD",{"sampleword"},Match::UniqueWord,{"sampleward"}});b.typed.push_back({"Synthetic practice: type Q-42",{"Q-42"},Match::ExactCode,{}});return b;}
Intent action(Action a){Intent i;i.action=a;return i;}
int main(){
 Bank bank=makeSynthetic();Balance funds{100,100,0,true,true,false};Tick now{};Session p{1,1,true};SharedRecoveryGate gate;std::set<std::uint64_t> receipts;unsigned credits=0;Controller c;unsigned page=0;
 Authority a(bank,{[&](Session s){auto b=funds;b.otherRecoveryActive=gate.normalBusy(s);return b;},[&](Session s,Tick){return gate.reserveImpossible(s);},[&](Session s){gate.releaseImpossible(s);},[&](Session s,std::uint64_t r,int amount){if(!gate.impossibleBusy(s)||!eligible(funds)||amount!=Reward||!receipts.insert(r).second)return false;funds.chips+=amount;++credits;return true;}},[&]{return now;},42);
 auto receive=[&](Intent i){auto v=a.apply(p,i);c.receive(v,now);};
 auto show=[&]{
  auto s=c.render(now);std::cout<<"STATE BEGIN\nTITLE "<<s.title<<"\n"<<s.headline<<"\n";if(!s.promptLabel.empty())std::cout<<"LABEL "<<s.promptLabel<<"\n";if(!s.clock.empty())std::cout<<"CLOCK "<<s.clock<<"\n";if(!s.field.empty())std::cout<<"FIELD "<<s.field<<"\n";
  for(unsigned i=0;i<4;++i)if(!s.options[i].empty())std::cout<<"OPTION "<<i+1<<" "<<s.options[i]<<"\n";
  std::cout<<"BUTTON "<<s.submit<<(s.enabled?" [enabled]":" [disabled]")<<"\nNOTES "<<(s.notesAvailable?"available":"closed")<<"\n";
  if(s.notesOpen){std::cout<<"NOTE PAGE "<<page+1<<"/"<<notes.size()<<"\n"<<notes.at(page)<<"\n";}
  std::cout<<"VIRTUAL CHIPS "<<funds.chips<<" CASH "<<funds.money<<" CREDITS "<<credits<<"\nSTATE END\n"<<std::flush;
 };
 std::cout<<"SYNTHETIC DEVELOPER STEP-THROUGH ONLY; no live question bank, no saved wallet.\nClock only advances with tick. Commands: begin, choose N, type TEXT, submit, notes, next, prev, return, tick N, cancel, wealth N, quit.\n";
 receive(action(Action::Poll));show();
 for(std::string line;std::getline(std::cin,line);){
  std::istringstream in(line);std::string op;unsigned n=0;in>>op;
  if(op=="quit"){receive(c.cancel());break;}
  else if(op=="begin"){auto v=c.submit(now);if(v&&v->action==Action::Start)receive(*v);}
  else if(op=="choose"){if(in>>n&&n>=1&&n<=4)c.select(n-1);}
  else if(op=="type"){std::string sample;std::getline(in,sample);if(!sample.empty()&&sample[0]==' ')sample.erase(0,1);c.input(sample);}
  else if(op=="submit"){if(auto v=c.submit(now))receive(*v);}
  else if(op=="notes"){if(c.openNotes(now))page=0;}
  else if(op=="next"){if(c.render(now).notesOpen&&page+1<notes.size())++page;}
  else if(op=="prev"){if(c.render(now).notesOpen&&page>0)--page;}
  else if(op=="return"){if(c.render(now).notesOpen)c.closeNotes();else if(auto v=c.submit(now))receive(*v);}
  else if(op=="tick"){if(in>>n&&n<=3600){now+=std::chrono::seconds(n);a.expire();receive(action(Action::Poll));}}
  else if(op=="cancel")receive(c.cancel());
  else if(op=="wealth"){if(in>>n&&n<=ChipLimit&&!gate.impossibleBusy(p)){funds.chips=int(n);receive(action(Action::Poll));}}
  show();
 }
 if(gate.impossibleBusy(p))receive(c.cancel());
 std::cout<<"SESSION ENDED; VIRTUAL CREDITS "<<credits<<" ONLY; no saved balance\n";return 0;
}
