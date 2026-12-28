#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "CrapsSoloHud.h"
#include "CrapsSoloStation.h"
#include "WalletHud.h"
#include <cassert>
#include <iostream>
#include <string_view>
#include <fstream>
#include <map>
using namespace Poker3D;
struct Wallet{
 struct Prize{int tickets(){return 17;}} prize;
 int chips=1000;int localStack()const{return chips;}
 bool handActive()const{return false;}
 Prize& soloPrizes(){return prize;}
 bool applyRouletteBalance(int n,int t){if(t!=17)return false;chips=n;return true;}
};
struct Box{float x=1e9f,y=1e9f,r=-1e9f,b=-1e9f; bool overlaps(Box q)const{return x<q.r && r>q.x && y<q.b && b>q.y;}};
int main(int argc,char**argv){
 Wallet owner;CrapsSolo::Station station(owner);
 using K=CrapsSolo::Keys;using D=CrapsRound::Dice;
 D dice{2,2};
 auto step=[&](K k={}){station.update(k,true,0,true,0,[&]{return dice;});};
 step({.enter=true});step();step({.pass=true});step();step({.roll=true});
 struct Sample{std::string name;CrapsSoloHud::Text text;int balance;};
 std::vector<Sample> sample;
 auto record=[&](std::string name){sample.push_back({std::move(name),CrapsSoloHud::active(station.state(),station.amount(),station.notice(),station.selected()),owner.chips});};
 record("point");assert(sample.back().text.status.find("POINT 4")!=std::string::npos&&sample.back().text.status.find("Dice 2 + 2 = 4")!=std::string::npos&&sample.back().text.status.find("LIVE CHIPS 5")!=std::string::npos && sample.back().text.selection.find("Held 5")!=std::string::npos);
 step();step({.roll=true});record("win");assert(sample.back().text.status.find("Win +5")!=std::string::npos);
 step();step({.pass=true});step();dice={1,1};step({.roll=true});record("loss");assert(sample.back().text.status.find("Loss -5")!=std::string::npos);
 step();step({.dont=true});step();dice={6,6};step({.roll=true});record("push");assert(sample.back().text.status.find("Even / push")!=std::string::npos);
 // Actual rule-state samples for the new menu; all rendered by same code.
 CrapsSolo::Rules rich;CrapsRound::Ledger ledger{};ledger[0]={1,500000,0,true};
 using B=CrapsSolo::Bet;using S=CrapsRound::Status;
 auto add=[&](B b,unsigned chip){assert(rich.placeBet(rich.version(),0,1,b,chip,ledger)==S::Applied);};
 auto roll=[&](D d){assert(rich.hostRoll(rich.version(),d,ledger)==S::Applied);};
 auto rec=[&](std::string name,B b,std::string notice){sample.push_back({std::move(name),CrapsSoloHud::active(rich,5000,notice,b),static_cast<int>(ledger[0].chips)});};
 add(B::Pass,5000);roll({2,2});add(B::Come,1000);roll({3,3});add(B::ComeOdds6,1000);
 add(B::Field,5000);add(B::Place6,5000);
 rec("field",B::Field,"Confirmed");rec("place",B::Place6,"Confirmed");rec("comeodds",B::ComeOdds6,"Confirmed");
 roll({3,3});rec("richwin",B::Place6,"Win +"+std::to_string(rich.report().net));
 // Free continuation is clearly labeled with no pretend wager/payout.
 CrapsSolo::Rules emptyPoint;CrapsRound::Ledger ep{};ep[0]={1,1000,0,true};
 assert(emptyPoint.placeBet(emptyPoint.version(),0,1,B::Field,5,ep)==S::Applied);
 assert(emptyPoint.hostRoll(emptyPoint.version(),{3,3},ep)==S::Applied);
 auto freeText=CrapsSoloHud::active(emptyPoint,5,"ENTER: free point roll",B::Pass);
 assert(freeText.controls.find("ENTER Free roll")!=std::string::npos&&freeText.selection.find("No chips at risk")!=std::string::npos);
 sample.push_back({"freeroll",freeText,995});
 for(unsigned i=1;i<=CrapsSolo::rulePageCount;++i){
  auto t=CrapsSoloHud::active(rich,5000,"Confirmed",B::Pass,i);
  assert(t.selection.find("TABLE RULES "+std::to_string(i)+"/7")!=std::string::npos);
  assert(t.controls.find("Read only")!=std::string::npos);
  sample.push_back({"rules"+std::to_string(i),t,static_cast<int>(ledger[0].chips)});
 }
 unsigned checks=0;
 for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{720,960},std::pair{1024,768},std::pair{2560,1080},std::pair{800,600}})for(const auto& state:sample){
  Caldera::Engine::Engine e;NeutralHud hud(e);LocalWallet wallet;WalletHud money(hud,wallet);
  money.refreshBalances(5000,state.balance,17,true);
  // Actual game-tracker panel treatment and current right-side slot layout.
  hud.setTracker("tracker.zero","Prior game ended\nResult confirmed",HudAnchor::TopRight,-18,350);
  hud.setTracker("tracker.one","Prior game ended\nResult confirmed",HudAnchor::TopRight,-358,350);
  CrapsSoloHud::draw(hud,true,false,true,state.text);hud.draw(w,h);
  std::map<std::string,Box> groups;
  for(const auto& [k,s]:e.s.sprites){
   assert(s.x>=0&&s.y>=0&&s.x+s.w<=w+.01&&s.y+s.h<=h+.01);
   auto& b=groups[k.substr(0,k.find(".styled."))];b.x=std::min(b.x,s.x);b.y=std::min(b.y,s.y);b.r=std::max(b.r,s.x+s.w);b.b=std::max(b.b,s.y+s.h);
  }
  const auto scale=HudViewport::scale(w,h);
  // Exact InventoryReference::drawHotbar extent: 5 slots, 53 side, 66 step,
  // top y=height-80 scaled. Include hint under slots.
  const float hw=(53.f+66.f*4)*scale;
  Box hotbar{(w-hw)*.5f,h-80*scale,(w+hw)*.5f,float(h)};
  for(auto key:{"craps.status","craps.selection","craps.controls"}){
   assert(groups.count(key));assert(!groups[key].overlaps(hotbar));
   for(auto [other,b]:groups)if(other!=key)assert(!groups[key].overlaps(b));
  }
  if(argc>1){
   std::ofstream out(std::string(argv[1])+"/"+state.name+"-"+std::to_string(w)+".tsv");
   for(const auto& [k,s]:e.s.sprites){std::string texture;for(auto [name,id]:e.textures)if(id==s.tex)texture=name;
    out<<k<<"\t"<<texture<<"\t"<<s.x<<"\t"<<s.y<<"\t"<<s.w<<"\t"<<s.h<<"\t"<<s.u<<"\t"<<s.v<<"\t"<<s.u1<<"\t"<<s.v1<<"\n";}
  }
  CrapsSoloHud::draw(hud,false,false,false,{});hud.draw(w,h);
  for(auto [k,s]:e.s.sprites)assert(!k.starts_with("craps."));
  ++checks;
 }
 std::cout<<"Craps exact source NeutralHud: "<<checks<<" state/viewports, live point pair and line wagers, exact win/loss/push, no overlap with wallet, tracker or hotbar, complete removal\n";
}
