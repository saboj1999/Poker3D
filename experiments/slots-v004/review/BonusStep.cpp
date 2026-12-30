// Explicitly opt-in standalone developer console. No Steam, engine, account,
// project save, real-money operations, or room/player wallet access.
#include "SlotBonusUi.h"
#include <charconv>
#include <iostream>
#include <sstream>
#include <string_view>
using namespace Poker3D::Slots;
namespace B=Poker3D::Slots::Bonus;
struct SandboxWallet {
 int chips=500000;Serial pending{};int reserved{};std::map<Serial,int> receipt;
 B::WalletHooks hooks(){return {
  [&](B::Identity i)->std::optional<int>{if(i!=1)return {};return chips;},
  [&](B::Identity i,Serial tx,int expected,int stake,int gross,int maxBonus,bool bonus){
   if(i!=1||pending||receipt.contains(tx)||expected!=chips||stake<=0||chips<stake||gross<0||maxBonus<0||bonus!=(maxBonus>0)||std::int64_t(chips)-stake+gross+maxBonus>cap)return false;
   chips+=gross-stake;if(bonus){pending=tx;reserved=maxBonus;}else receipt[tx]=gross;return true;},
  [&](B::Identity i,Serial tx,int gross){
   if(i!=1||gross<0)return false;
   if(auto old=receipt.find(tx);old!=receipt.end())return old->second==gross;
   if(tx!=pending||gross>reserved||std::int64_t(chips)+gross>cap)return false;
   chips+=gross;receipt[tx]=gross;pending=0;reserved=0;return true;}
 };}
};
int main(int argc,char** argv){
 unsigned machine=5;
 if(argc>2){std::cerr<<"usage: slot_bonus_step [cabinet 0..32]\n";return 2;}
 if(argc==2){std::string_view arg=argv[1];auto [last,err]=std::from_chars(arg.data(),arg.data()+arg.size(),machine);if(err!=std::errc{}||last!=arg.data()+arg.size()||machine>=machineCount){std::cerr<<"invalid cabinet\n";return 2;}}
 SandboxWallet wallet;B::Host host(wallet.hooks(),[&](B::Session s,unsigned m){return s.identity==1&&m==machine;},machine+11037);
 B::Session p{1,1,true};if(!host.connect(p))return 2;Serial seq=0;Time time=0;
 std::mt19937 rng(machine+9213);auto natural=[&]{return draw(rng);};
 auto view=[&]{return host.snapshot(p,machine,time).value();};
 auto send=[&](B::Action action,unsigned value=0){auto v=view();auto result=host.consume(p,{machine,v.round,action==B::Action::Claim?0:v.seat,++seq,action,value,action==B::Action::Choose?v.revision:0},time,natural);std::cout<<"ACTION "<<unsigned(action)<<" -> "<<(result==B::Status::Applied?"APPLIED":"REJECTED")<<'\n';return result==B::Status::Applied;};
 auto show=[&]{auto v=view();auto s=B::screen(v);std::cout<<"\nVIRTUAL CHIPS "<<wallet.chips<<" | "<<s.title<<" | "<<s.sub<<"\n"<<s.detail<<" "<<s.clock<<"\n"<<s.result<<"\n";for(unsigned i=0;i<6;++i)if(!s.buttons[i].empty())std::cout<<i+1<<": "<<s.buttons[i]<<(s.enabled[i]?" [choose]":" [display]")<<'\n';};
 std::cout<<"DEVELOPER STEP-THROUGH ONLY. The ledger is local and thrown away at exit.\n"
          <<"Clock is manually stepped; memory preview remains in terminal scrollback. Not native gameplay.\n"
          <<"Commands: spin <stake>, choose <1..6>, next, rules, leave, quit.\n";
 if(!send(B::Action::Claim))return 2;show();
 for(std::string line;std::getline(std::cin,line);){
  std::istringstream in(line);std::string command;unsigned value=0;in>>command;
  if(command=="quit"){send(B::Action::Leave);break;}
  if(command=="rules")std::cout<<B::rules(machine)<<'\n';
  else if(command=="spin"){if(in>>value&&send(B::Action::Spin,value)){time+=spinMs;host.update(time);}else std::cout<<"Spin requires a permitted idle cabinet and stake.\n";}
  else if(command=="choose"){if(in>>value&&value>=1&&value<=6)send(B::Action::Choose,value-1);else std::cout<<"Choose a displayed option 1..6.\n";}
  else if(command=="next"){auto v=view();if(v.remaining>0){time+=v.remaining;host.update(time);}}
  else if(command=="leave"){send(B::Action::Leave);break;}
  else std::cout<<"Unknown command.\n";
  show();
 }
 // EOF still gracefully stands so any pending award follows the authority's default.
 host.stand(p,time);if(wallet.pending){std::cerr<<"Unexpected pending transaction on exit\n";return 1;}
 std::cout<<"SESSION ENDED | VIRTUAL CHIPS "<<wallet.chips<<" | no saved balance\n";return 0;
}
