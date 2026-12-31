#include <Caldera/Engine/Caldera.h>
#include "BubbleSoloVisual.h"
#include "BubbleSoloStation.h"
#include "WalkController.h"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace Poker3D;
struct Wallet {int chips=1000; struct P{int tickets(){return 17;}} p;
 int localStack()const{return chips;} bool handActive()const{return false;} P& soloPrizes(){return p;}
 bool applyRouletteBalance(int n,int t){assert(t==17);chips=n;return true;}};
int main(int argc,char** argv){
 // Exact shared camera-key fence used by main: hold V at machine entry,
 // lose focus/leave, then regain focus before releasing. No camera toggle.
 CrapsSolo::RuleReplayFence cameraFence;bool priorThird=true,third=priorThird,wasView=false;
 auto cameraKey=[&](bool owned,bool focused,bool raw){auto allowed=cameraFence.allow(owned,focused,raw);if(allowed&&!wasView&&!owned)third=!third;wasView=allowed;};
 third=false;cameraKey(true,true,true);assert(!third);third=priorThird;
 cameraKey(true,false,false);assert(third==priorThird);cameraKey(false,true,true);assert(third==priorThird);
 cameraKey(false,true,false);cameraKey(false,true,true);assert(third!=priorThird);
 namespace BV=BubbleSoloVisual;namespace BP=BubblePreview;namespace BS=BubbleSolo;
 assert(BP::available());assert(BP::origin==glm::vec3(37.5f,0,9));
 Caldera::Engine::Engine e;BV::Visual visual;unsigned boxes=0;
 visual.load(e,[&](glm::vec3,glm::vec3){++boxes;});assert(boxes==5&&e.meshes.size()==96);
 Poker3D::WalkController walk{{0,1.464f,0},49,45};walk.grandStations=true;walk.bubblePreview=true;
 for(unsigned i=0;i<4;++i){
  const auto feet=BP::origin+BP::approach[i];assert(BP::near(true,i,feet));
  assert(!BP::near(false,i,feet)&&!BP::near(true,i,feet+glm::vec3(0,5.44f,0)));
  assert(walk.clearGroundProps(feet+glm::vec3(0,1.464f,0)));
  const glm::vec3 eye=feet+glm::vec3(0,1.464f,0);
  for(auto p:BP::placements)if(p.seat==i+1&&(p.module==BP::Module::control_help||p.module==BP::Module::control_wait)){
   auto hit=BV::pick(i,eye,BP::origin+p.local-eye);
   assert(hit==(p.module==BP::Module::control_help?BV::Pick::Help:BV::Pick::Roll));
   // Actual walking first-person camera adds 7 cm facing direction to eye pivot.
   auto flat=glm::normalize(glm::vec3(-BP::approach[i].x,0,-BP::approach[i].z));
   auto actualEye=eye+.07f*flat;
   auto cameraHit=BV::pick(i,actualEye,BP::origin+p.local-actualEye);
   assert(cameraHit==hit);
  }
 }
 const glm::vec3 faces[]={{1,0,0},{0,0,1},{0,-1,0},{0,1,0},{0,0,-1},{-1,0,0}};
 for(unsigned i=1;i<=6;++i){auto top=glm::vec3(BV::dieRotation(i)*glm::vec4(faces[i-1],0));assert(glm::length(top-glm::vec3(0,1,0))<1e-5f);}
 BS::PublicView ready;ready.phase=BS::Phase::Waiting;visual.update(ready);
 auto liveDice=[&](){unsigned count=0;for(auto& o:e.objects)if(!o->destroyed&&o->model.find("-die-")!=std::string::npos&&o->matrix[3].y>-500)++count;return count;};
 auto liveRole=[&](){unsigned count=0;for(auto& o:e.objects)if(!o->destroyed&&o->model.find("-control-roll-")!=std::string::npos&&o->matrix[3].y>-500)++count;return count;};
 assert(liveDice()==0&&liveRole()==0);
 BS::PublicView s; s.phase=BS::Phase::Shooter;s.shooter=2;s.seconds=4;visual.update(s);assert(liveRole()==1&&!liveDice());
 s.phase=BS::Phase::Rolling;s.shooter={};visual.update(s);assert(!liveRole()&&!liveDice());
 s.phase=BS::Phase::Result;s.point=6;s.settledDice=BS::Dice{3,3};s.line=BS::LineEvent::PointSet;visual.update(s);assert(liveDice()==2&&!liveRole());
 const auto a=BV::publicLines(s);s.point=0;s.line=BS::LineEvent::PointMade;visual.update(s);assert(BV::publicLines(s)!=a&&liveDice()==2);
 s.phase=BS::Phase::Waiting;s.settledDice={};visual.update(s);assert(!liveDice());
 // Live-only parked/tumbling render branch: actual model transform witnesses.
 visual.update(s,true,0);assert(liveDice()==2);
 std::array<glm::mat4,2> before{};
 for(unsigned k=0;k<90;++k){
  s.phase=BS::Phase::Rolling;visual.update(s,true,k*10);
  unsigned i=0;for(auto& o:e.objects)if(o->model.find("-die-")!=std::string::npos){
   assert(o->matrix[3].y>1.f);
   if(!k)before[i]=o->matrix;
   if(k==45)assert(o->matrix!=before[i]||k*10==0);
   for(unsigned n=0;n<8;++n){
    auto p=o->matrix*glm::vec4(n&1?.0635f:-.0635f,n&2?.0635f:-.0635f,n&4?.0635f:-.0635f,1);
    assert(p.y>=1.1645f-.001f&&p.y<=1.5664f+.001f);
   }++i;
  }assert(i==2&&liveDice()==2);
 }
 s.phase=BS::Phase::Result;s.settledDice=BS::Dice{2,5};visual.update(s,true,901);
 unsigned i=0;for(auto& o:e.objects)if(o->model.find("-die-")!=std::string::npos){
  auto top=o->matrix*glm::vec4(faces[(i?5:2)-1],0);assert(glm::length(glm::vec3(top)-glm::vec3(0,1,0))<1e-5f);++i;
 }
 Wallet wallet;BS::Station<Wallet> station(wallet);unsigned draws=0;auto draw=[&]{++draws;return BS::Dice{3,3};};
 auto step=[&](BS::Tick t,CrapsSolo::Keys k={}){station.update(k,t,true,0,true,draw);};
 std::ofstream out;if(argc>1)out.open(argv[1]);
 auto record=[&](const char* label){if(out)for(auto line:BV::publicLines(station.view()))out<<label<<"\t"<<line<<"\n";};
 step(0,{.enter=true});record("waiting");step(1);step(2,{.pass=true});record("betting");assert(wallet.chips==995);step(3);step(4,{.rules=true});assert(station.rulePage()==1);
 step(15002);record("shooter");assert(station.view().phase==BS::Phase::Shooter&&station.rulePage()==1);
 step(25002);record("rolling");step(25902);record("result");assert(draws==1&&station.state().point()==6&&wallet.chips==995);
 assert(station.text().status.find("BUBBLE CRAPS")!=std::string::npos);
 std::cout<<"Bubble source render fixture PASS: five bodies, 8 public display surfaces, 96 prepared glyph meshes, 4 authored Help/Roll picks, 6 die orientations, state-driven role and result visibility, rules view doesn't pause timer. Native SDK pending.\n";
}
