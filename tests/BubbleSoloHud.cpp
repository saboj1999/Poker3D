#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#include "BubbleSoloStation.h"
#include "WalletHud.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <map>
using namespace Poker3D;
struct W{int chips=1000;struct P{int tickets(){return 17;}} p;int localStack()const{return chips;}
 bool handActive()const{return false;}P& soloPrizes(){return p;}bool applyRouletteBalance(int n,int t){assert(t==17);chips=n;return true;}};
struct Rect{float x=1e9f,y=1e9f,r=-1e9f,b=-1e9f;bool overlaps(Rect q)const{return x<q.r&&r>q.x&&y<q.b&&b>q.y;}};
int main(int argc,char**argv){
 W wallet;BubbleSolo::Station<W> st(wallet);unsigned draws=0;
 auto step=[&](BubbleSolo::Tick t,CrapsSolo::Keys k={}){st.update(k,t,true,0,true,[&]{++draws;return CrapsRound::Dice{3,3};});};
 struct Sample{std::string label;CrapsSoloHud::Text t;int chips;};std::vector<Sample> states;
 auto record=[&](const char* label){auto t=st.text();if(st.view().phase==BubbleSolo::Phase::Shooter||st.view().phase==BubbleSolo::Phase::Rolling||st.view().phase==BubbleSolo::Phase::Result){assert(t.selection.find("X take")==std::string::npos);assert(t.selection.find("ADD ")==std::string::npos);assert(t.controls.find("Undo")==std::string::npos);}states.push_back({label,t,wallet.chips});};
 step(0,{.enter=true});record("waiting");step(1);step(2,{.pass=true});record("betting");
 step(3);step(15002);record("shooter");assert(st.view().shooter==0);
 step(15003,{.roll=true});record("rolling");assert(!st.view().settledDice&&!draws);
 step(15903);record("result");assert(st.view().settledDice&&draws==1);
 step(18403);record("new-betting");step(18404,{.rules=true});record("rules");
 assert(st.rulePage()==1);step(33403);step(38403);step(39303);assert(draws==2&&st.state().point()==0);
 step(39304);step(39305,{.rules=true});assert(!st.rulePage());record("result-no-escrow");assert(st.text().controls.find("returns to READY")!=std::string::npos);
 step(39306);step(39307,{.rules=true});assert(st.rulePage()==1);
 for(unsigned page=2;page<=7;++page){step(39307+page*2);step(39308+page*2,{.right=true});assert(st.rulePage()==page);assert(st.text().selection.find("Take down anytime")==std::string::npos);assert(st.text().selection.find("X take down")==std::string::npos);record(("rules-"+std::to_string(page)).c_str());}
 unsigned checks=0;
 for(const auto& sample:states)for(auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{720,960},std::pair{1024,768},std::pair{2560,1080},std::pair{800,600}}){
  Caldera::Engine::Engine e;NeutralHud hud(e);LocalWallet walletStub;WalletHud money(hud,walletStub);
  money.refreshBalances(5000,sample.chips,17,true);hud.setTracker("tracker.zero","Other round ended\nResult confirmed",HudAnchor::TopRight,-18,350);
  CrapsSoloHud::draw(hud,true,false,true,sample.t);hud.draw(w,h);
  std::map<std::string,Rect> groups;for(auto& [k,s]:e.s.sprites){
   assert(s.x>=0&&s.y>=0&&s.x+s.w<=w+.02f&&s.y+s.h<=h+.02f);
   auto& b=groups[k.substr(0,k.find(".styled."))];b.x=std::min(b.x,s.x);b.y=std::min(b.y,s.y);b.r=std::max(b.r,s.x+s.w);b.b=std::max(b.b,s.y+s.h);
  }
  const float scale=HudViewport::scale(w,h),hw=(53+66*4)*scale;
  Rect hot{(w-hw)*.5f,h-80*scale,(w+hw)*.5f,float(h)};
  for(auto [name,a]:groups)if(name.starts_with("craps.")){assert(!a.overlaps(hot));for(auto [other,b]:groups)if(name!=other&&a.overlaps(b)){
    std::cerr<<sample.label<<" "<<w<<" "<<name<<" overlaps "<<other<<"\n";assert(false);}}
  if(argc>1){std::ofstream out(std::string(argv[1])+"/"+sample.label+"-"+std::to_string(w)+".tsv");for(auto& [k,s]:e.s.sprites){std::string t;for(auto [n,id]:e.textures)if(id==s.tex)t=n;out<<k<<"\t"<<t<<"\t"<<s.x<<"\t"<<s.y<<"\t"<<s.w<<"\t"<<s.h<<"\t"<<s.u<<"\t"<<s.v<<"\t"<<s.u1<<"\t"<<s.v1<<"\n";}}
  ++checks;
 }
 std::cout<<"Bubble actual source HUD "<<checks<<" view states PASS; waiting, first bet, shooter, pending roll, settled result, next betting, rules while timer continues; wallet/trackers/hotbar no overlap.\n";
}
