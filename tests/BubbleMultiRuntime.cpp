#include <Caldera/Engine/Caldera.h>
#include "BubbleMultiRuntimeVisual.h"
#include "BubbleMultiRuntimeStation.h"
#include "BubbleMultiSeatPose.h"
#include "CasinoInteriorStairs.h"
#include "WalkController.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace R=BubbleMultiRuntimeStation;namespace V=BubbleMultiRuntimeVisual;namespace F=BubbleMultiFocus;
namespace A=BubbleMultiAssetGate;namespace B=BubbleSolo;
struct Wallet {int chips=1000;struct P{int tickets(){return 17;}} p;
 int localStack()const{return chips;}bool handActive()const{return false;}
 P& soloPrizes(){return p;}bool applyRouletteBalance(int n,int t){assert(t==17);chips=n;return true;}};
int main(){
 assert(A::digest({})=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
 assert(A::digest({'a','b','c'})=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
 assert(A::exact());
 assert(!A::exact("../nonexistent"));
 R::CaptureFence release;
 assert(!release.update(false,true,false));
 assert(release.update(true,true,true)&&release.pending());
 assert(release.update(false,false,false)&&release.pending());
 assert(release.update(false,true,true)&&release.pending());
 assert(release.update(false,true,false)&&!release.pending());
 assert(!release.update(false,true,false));
 Caldera::Engine::Engine e;V::Visual visual;unsigned bodies=0;
 visual.load(e,[&](glm::vec3 center,glm::vec3 half){assert(center.y>=0&&half.x>0&&half.y>0&&half.z>0);++bodies;});
 assert(visual.loaded()&&bodies==11&&e.meshes.size()==95);
 WalkController walk{{0,1.464f,0},49,45};walk.grandStations=true;walk.roomNavigation=CasinoGameplayLayout::permitsFeet;
 walk.bubblePreview=true;walk.crapsPreview=true;walk.bubbleMultiPreview=true;
 walk.pinballPreview=true;walk.pinballOnline=true;walk.roomSupport=CasinoInteriorStairs::support;
 namespace S=BubbleMultiSeatPose;
 unsigned seatedPoses=0,egress=0;
 for(auto id:{R::Id::Crown,R::Id::Personal})for(unsigned i=0;i<BubbleMultiMachine::seatCount(id);++i){
   const auto stand=F::P::stand(id,i),face=F::P::facing(id,i);
   auto pose=S::visual({id,i});assert(pose);
   assert(std::abs(pose->root.y+S::sitRigHipBottom-S::cushionTop)<.00001f);
   assert(glm::distance(glm::vec3(std::sin(pose->yaw),0,std::cos(pose->yaw)),face)<.00001f);
   assert(F::P::blocksFeet(id,true,{pose->root.x,0,pose->root.z}));
   assert(!F::P::blocksFeet(id,true,stand));
   auto e=stand+glm::vec3(0,1.464f,0);walk.eye=e;
   assert(walk.supportedStep(e));++seatedPoses;
   // Replay actual current service/Pinball-aware controller egress directly
   // backward from each legal approach, not through the console or chair.
   for(unsigned n=1;n<=8;++n){auto next=e-face*(float(n)*.025f);
       assert(walk.supportedStep(next));++egress;}
 }
 assert(seatedPoses==5&&egress==40&&!S::visual({R::Id::Crown,4})&&!S::visual({R::Id::Personal,1})&&!S::visual({R::Id::Existing,0}));
 for(auto id:{R::Id::Crown,R::Id::Personal}){
   for(unsigned i=0;i<BubbleMultiMachine::seatCount(id);++i)
      assert(walk.usable(F::P::stand(id,i)+glm::vec3(0,1.464f,0)));
   for(auto box:F::P::body(id))assert(!walk.clearGroundProps({box.center.x,1.464f,box.center.z}));
 }
 walk.bubbleMultiPreview=false;
 for(auto id:{R::Id::Crown,R::Id::Personal})assert(walk.clearGroundProps(F::P::origin(id)+glm::vec3(0,1.464f,0)));
 unsigned models=0,displays=0,signs=0,dice=0;
 for(const auto& o:e.objects)if(!o->model.empty()){
  ++models;assert(o->model.find("-offline-")==std::string::npos&&o->model.find("-glass-")==std::string::npos);
  displays+=o->model.find("-display-live-")!=std::string::npos;
  signs+=o->model.find("-sign-live-")!=std::string::npos;
  if(o->model.find("-die-")!=std::string::npos){assert(o->matrix[3].y<-500);++dice;}
 }
 assert(models==28&&displays==5&&signs==2&&dice==4);
 auto visibleDice=[&](std::string_view machine){unsigned n=0;for(auto& o:e.objects)if(!o->destroyed&&o->model.find(machine)!=std::string::npos&&o->model.find("-die-")!=std::string::npos&&o->matrix[3].y>-500)++n;return n;};
 Wallet w;R::Station<Wallet> station(w);std::array<unsigned,3> draws{};
 auto draw=[&](R::Id id){++draws[BubbleMultiMachine::index(id)];return B::Dice{3,3};};
 const F::View relaxed{PlayView::look({40,1.464f,10},{41,1.4f,10}),64.f,16.f/9.f};
 unsigned controls=0;B::Tick now=0;
 for(auto id:{R::Id::Crown,R::Id::Personal})for(unsigned s=0;s<BubbleMultiMachine::seatCount(id);++s){
   F::Seat seat{id,s};auto feet=F::P::stand(id,s),forward=F::P::facing(id,s);
   auto step=[&](CrapsSolo::Keys keys={},bool click=false,glm::vec2 ndc={},bool permit=true,bool focused=true){
      auto camera=station.view(relaxed.ratio).value_or(relaxed);
      station.update({keys,focused,permit,click,ndc},now,feet,forward,camera,true,draw);
      for(auto machine:{R::Id::Crown,R::Id::Personal})visual.update(machine,*station.publicView(machine));
   };
   auto pick=[&](F::V::Role role){auto view=station.view(relaxed.ratio);assert(view);auto face=F::V::face(id,s,role);assert(face);return PlayView::project(view->basis,F::P::origin(id)+face->at(.5f,.5f),view->lens,view->ratio);};
   step({.enter=true});assert(station.active()&&station.seat()==seat&&station.view(relaxed.ratio));++now;step();
   // Physical help; no wager, real timers keep advancing.
   ++now;step({},true,pick(F::V::Role::Help));assert(station.rulePage()==1);
   ++now;step({},true,pick(F::V::Role::Help));assert(station.rulePage()==1);++now;step();
   ++now;step({},true,pick(F::V::Role::Help));assert(station.rulePage()==1);++now;step();
   // Explicit overlay navigation (not the covered world key).
   auto cam=station.view(relaxed.ratio).value();
   station.update({{},true,true,true,{2,2},R::ModalAction::Next},++now,feet,forward,cam,true,draw);assert(station.rulePage()==2);
   ++now;step();station.update({{},true,true,true,{2,2},R::ModalAction::Close},++now,feet,forward,cam,true,draw);
   assert(!station.rulePage());++now;step();++controls;
   // Field bet only, rolls lose automatically on six; no independent other wallet.
   const auto before=w.chips;
   ++now;step({.pass=true});assert(w.chips==before-5);const auto accepted=now;
   ++now;step();now=accepted+B::bettingMs;step();assert(station.publicView(id)->phase==B::Phase::Shooter);
   ++now;step({},true,pick(F::V::Role::Roll));assert(station.publicView(id)->phase==B::Phase::Rolling);++controls;
   now+=B::rollingMs;step();assert(station.publicView(id)->phase==B::Phase::Result);
   assert(station.state(id)->point()==6);assert(visibleDice(id==R::Id::Crown?"crown":"personal")==2);
   assert(visibleDice(id==R::Id::Crown?"personal":"crown")==0);
   // Come-back point made, existing wager settles once.
   now+=B::resultMs;step();now+=B::bettingMs;step();assert(station.publicView(id)->phase==B::Phase::Shooter);
   ++now;step({},true,pick(F::V::Role::Roll));now+=B::rollingMs;step();
   assert(station.publicView(id)->phase==B::Phase::Result&&w.chips==before+5&&!station.state(id)->hasWagers());
   ++now;step();++now;step({},true,pick(F::V::Role::Leave));
   assert(!station.active());auto old=station.takeRestored();assert(old&&old->lens==relaxed.lens&&old->basis.eye==relaxed.basis.eye);++controls;
   now+=B::resultMs;step();assert(!station.busy());++now;
 }
 assert(controls==15&&draws[0]==0&&draws[1]==8&&draws[2]==2&&w.chips==1025);
 auto crown=F::P::stand(R::Id::Crown,0),crownForward=F::P::facing(R::Id::Crown,0);
 auto personal=F::P::stand(R::Id::Personal,0),personalForward=F::P::facing(R::Id::Personal,0);
 auto at=[&](glm::vec3 feet,glm::vec3 forward,CrapsSolo::Keys keys,bool focused=true){
   auto camera=station.view(relaxed.ratio).value_or(relaxed);
   station.update({keys,focused,true,false,{}},++now,feet,forward,camera,true,draw);
 };
 at(crown,crownForward,{.enter=true});assert(station.active());at(crown,crownForward,{});
 at(crown,crownForward,{.pass=true});assert(station.busy()&&station.state(R::Id::Crown)->total()==5);
 at(crown,crownForward,{.enter=true},false);assert(!station.active()&&station.takeRestored()&&station.busy());
 at(personal,personalForward,{.enter=true});assert(!station.active());at(personal,personalForward,{});
 at(personal,personalForward,{.enter=true});assert(!station.active()&&station.state(R::Id::Personal)->total()==0);
 at(crown,crownForward,{});at(crown,crownForward,{.enter=true});assert(station.active());
 visual.clear();assert(!visual.loaded());
 for(const auto& o:e.objects)assert(o->destroyed);
 std::cout<<"57 exact SHA pins; 5 measured Sit poses and 40 live-source egress steps; 28 unique live modules, 5 screens, 11 colliders, 15 real focus-controlled clicks, 10 authoritative dice settlements, one shared wallet, no legacy machine changes PASS\n";
}
