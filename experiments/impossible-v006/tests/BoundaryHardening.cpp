#include "RecoveryImpossibleUi.h"
#include "RecoveryImpossibleIntegration.h"
#include <cassert>
#include <iostream>
using namespace Poker3D::RecoveryImpossible;
int main(){
 Bank b;for(int n=0;n<8;++n)b.mc.push_back({"Synthetic multiple choice "+std::to_string(n),{"right","wrong a","wrong b","wrong c","wrong d","wrong e"},0});
 b.typed.push_back({"Synthetic name",{"sampleword"},Match::UniqueWord,{"sampleward"}});b.typed.push_back({"Synthetic code",{"Q-42"},Match::ExactCode,{}});
 Balance funds{100,100,0,true,true,false};Tick t{};bool reserved=false;unsigned credits=0;Session p{1,1,true};
 Authority a(b,{[&](Session){return funds;},[&](Session,Tick){return reserved?false:(reserved=true);},[&](Session){reserved=false;},[&](Session,std::uint64_t,int c){assert(reserved&&eligible(funds)&&c==Reward);++credits;funds.chips+=c;return true;}},[&]{return t;},42);
 auto v=a.apply(p,{Action::Start,0,0,0,{}});for(unsigned j=0;j<8;++j){assert(v.phase==Phase::MultipleChoice);auto it=std::find(v.choices.begin(),v.choices.end(),"right");assert(it!=v.choices.end());v=a.apply(p,{Action::Choice,v.attempt,v.promptToken,unsigned(it-v.choices.begin()),{}});}
 assert(v.phase==Phase::Typed);Controller c;c.receive(v,t);
 for(std::string x:{""," ","  "}){Intent blank{Action::Text,v.attempt,v.promptToken,0,x};assert(!validIntent(blank));a.apply(p,blank);assert(a.apply(p,{Action::Poll,0,0,0,{}}).promptToken==v.promptToken);c.input(x);assert(!c.render(t).enabled&&!c.submit(t));}
 assert(!c.openNotes(t));for(unsigned j=0;j<2;++j){assert(v.phase==Phase::Typed);auto answer=v.prompt=="Synthetic name"?"sampleword":"Q-42";v=a.apply(p,{Action::Text,v.attempt,v.promptToken,0,answer});}
 assert(v.phase==Phase::Passed&&v.chipsAwarded==Reward&&credits==1&&funds.chips==5100&&!reserved);assert(v.studyNotesAvailable);
 auto get=[&](){return a.apply(p,{Action::Poll,0,0,0,{}});};
 funds.clear=false;assert(!get().studyNotesAvailable);funds.clear=true;funds.escrow=1;assert(!get().studyNotesAvailable);funds.escrow=0;assert(get().studyNotesAvailable);
 assert(a.apply(p,{Action::Start,0,0,0,{}}).phase==Phase::Passed);assert(credits==1);
 std::cout<<"PASS blank/space-only host and UI rejection without prompt advance; perfect award exact once; high bankroll notes allowed only when standing/clear/no escrow\n";
}
