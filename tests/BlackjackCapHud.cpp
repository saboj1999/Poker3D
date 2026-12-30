#define POKER3D_SCREEN_HUD 1
#define POKER3D_SCREEN_SPRITES 1
#define GLFW_KEY_UP 265
#define GLFW_KEY_END 269
#define GLFW_KEY_LEFT_SHIFT 340
#define GLFW_KEY_RIGHT_SHIFT 344
#define GLFW_KEY_DOWN 264
#define GLFW_KEY_N 78
#define GLFW_KEY_H 72
#define GLFW_KEY_S 83
#define GLFW_KEY_D 68
#define GLFW_KEY_P 80
#include "BlackjackTableUi.h"
#include <cassert>
#include <algorithm>
#include <fstream>
#include <iostream>
using namespace Poker3D;
static std::string glyphs(Caldera::Engine::Engine& e,std::string prefix){
 std::vector<std::pair<int,char>> seen;auto tex=e.textures.at(DecoHudArt::glyphAtlas);
 for(auto&[k,s]:e.s.sprites)if(k.starts_with(prefix)&&s.tex==tex){
  bool found=false;char c='?';
  for(unsigned ch=33;ch<=126&&!found;++ch)for(unsigned tone=0;tone<4;++tone){
   auto t=DecoHudArt::inkGlyph(ch,tone);
   if(std::abs(t.u-s.u)<1e-6&&std::abs(t.v-s.v)<1e-6&&std::abs(t.u1-s.u1)<1e-6&&std::abs(t.v1-s.v1)<1e-6){c=char(ch);found=true;break;}
  }
  assert(found);seen.push_back({std::stoi(k.substr(k.rfind('.')+1)),c});
 }
 std::sort(seen.begin(),seen.end());std::string out;for(auto[i,c]:seen)out+=c;return out;
}
int main(int argc,char**argv){
 auto rig=BlackjackRound::shuffled(1);auto a=rig.begin();
 for(auto c:{Card{5,0},Card{10,0},Card{6,0},Card{7,0},Card{10,1}}){auto f=std::find(a,rig.end(),c);assert(f!=rig.end());std::iter_swap(a++,f);}
 for(auto name:{"cap-five","cap-one","double-blocked","normal"}){
  Caldera::Engine::Engine e;NeutralHud hud(e);BlackjackTableUi ui;ui.seated=true;std::string n=name;int chips=100;
  if(n=="cap-five"){chips=sharedChipLimit-5;ui.clock.seated(0,ui.round);}
  if(n=="cap-one"){chips=sharedChipLimit-1;ui.clock.seated(0,ui.round);}
  if(n=="double-blocked"){chips=sharedChipLimit-15;assert(ui.round.start(10,chips,rig));}
  ui.hud(hud,false,chips,true,0,true);hud.draw(1920,1080);
  auto controls=glyphs(e,"blackjack.controls.styled.");
  if(n=="cap-five")assert(controls.find("Chipbalancelimit")!=std::string::npos&&controls.find("Deal|Bet")==std::string::npos);
  if(n=="cap-one")assert(controls.find("Chipbalancelimit")!=std::string::npos&&controls.find("Deal|Bet")==std::string::npos);
  if(n=="double-blocked")assert(controls.find("Double")==std::string::npos&&controls.find("Hit")!=std::string::npos&&controls.find("Stand")!=std::string::npos);
  if(n=="normal")assert(controls.find("Deal|Bet10")!=std::string::npos);
  if(argc>1)for(auto&[key,s]:e.s.sprites){std::string tex;for(auto&[x,id]:e.textures)if(id==s.tex)tex=x;std::cout<<n<<','<<key<<','<<tex<<','<<s.x<<','<<s.y<<','<<s.w<<','<<s.h<<','<<s.u<<','<<s.v<<','<<s.u1<<','<<s.v1<<'\n';}
 }
 // Real source-generated pending display: no card score or settlement, and no hidden action.
 {Caldera::Engine::Engine e;NeutralHud hud(e);BlackjackTableUi ui;ui.seated=true;int chips=100;
  assert(ui.round.start(10,chips,rig));const auto prior=chips;
  ui.poll([](int key){return key==GLFW_KEY_S;});assert(!ui.act(chips,0,true,{},false,false)&&chips==prior);
  ui.hud(hud,false,chips,true,0,true,false,false);hud.draw(640,480);
  auto status=glyphs(e,"blackjack.status.styled."),controls=glyphs(e,"blackjack.controls.styled.");
  assert(status.find("Revealingcards")!=std::string::npos&&status.find("Dealer")==std::string::npos);
  assert(controls.find("Waitingforcards")!=std::string::npos&&controls.find("Hit")==std::string::npos);
  ui.poll([](int key){return key==GLFW_KEY_S;});assert(!ui.act(chips,0,true,{},false,true)); // held input never replays
  ui.poll([](int){return false;});ui.poll([](int key){return key==GLFW_KEY_S;});assert(ui.act(chips,0,true,{},false,true));
  assert(ui.round.phase()==BlackjackRound::Phase::Result);
  ui.hud(hud,false,chips,true,0,true,false,false);hud.draw(640,480);status=glyphs(e,"blackjack.status.styled.");
  assert(status.find("Revealingcards")!=std::string::npos&&status.find("returned")==std::string::npos);
  ui.hud(hud,false,chips,true,0,true,false,true);hud.draw(640,480);status=glyphs(e,"blackjack.status.styled.");
  assert(status.find("returned")!=std::string::npos);}
 std::cerr<<"Blackjack cap HUD PASS: feasible stake downselect, blocked at cap, extra action hidden and normal stake unchanged\n";
}
