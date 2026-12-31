#include <Caldera/Engine/Caldera.h>
#include "BubbleLegacySeat.h"
#include "BubbleRoomClient.h"
#include "BubbleRoomWire.h"
#include "BubbleSoloVisual.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace L=BubbleLegacySeat;namespace BR=BubbleRoom;namespace BP=BubblePreview;namespace BW=BubbleRoomWire;
int main(){
 Phase2::RoomPokerTables wallet(2);
 std::array<bool,4> connected{true,true,true,false};wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});
 BR::Host host(wallet);L::Fence fence;
 std::array<Net::Pose,4> poses{};
 for(unsigned p=0;p<3;++p){
  assert(host.connect(p));const auto a=BP::origin+BP::approach[p];
  poses[p]={a.x,a.y,a.z,0,0,0,true,{}, {},0,Net::PoseScene::Interior};
 }
 auto permit=[&](unsigned p,unsigned seat){return BP::near(true,seat,{poses[p].x,poses[p].y,poses[p].z});};
 auto other=[](unsigned){return 0ull;};unsigned rng=0;
 auto dice=[&]{++rng;return BR::Dice{3,3};};
 std::array<BR::Serial,4> sequence{};
 auto send=[&](unsigned p,BR::Action a,unsigned seat,BR::Tick t,BR::Bet bet=BR::Bet::Pass,unsigned amount=0){
  const auto own=host.own(p);assert(own);
  auto cmd=BW::decodeIntent(BW::encodeIntent({own->version,++sequence[p],own->token,a,seat,bet,amount}));assert(cmd);
  auto result=host.consume(p,*cmd,t,permit,other);
  if(result==BR::Status::Applied&&a==BR::Action::Claim)fence.capture(p,{poses[p].x,poses[p].y,poses[p].z});
  if(result==BR::Status::Applied&&a==BR::Action::Leave)fence.clear(p);
  return result;
 };
 auto read=[&](unsigned p){auto own=host.own(p);assert(own);auto s=BW::decodeStateFor(BW::encodeState(*own),p,host.generation(p));assert(s);return *s;};
 assert(host.tick(1000,permit,other,dice));
 for(unsigned p=0;p<3;++p){
  assert(send(p,BR::Action::Claim,p,1000)==BR::Status::Applied);
  assert(fence.admit(p,p,poses[p]));auto invalid=poses[p];invalid.z+=.2f;assert(!fence.admit(p,p,invalid));
  invalid=poses[p];invalid.scene=Net::PoseScene::Exterior;assert(!fence.admit(p,p,invalid));
  invalid=poses[p];invalid.motion=Net::seatedPoseMotion;assert(!fence.admit(p,p,invalid));
  invalid=poses[p];invalid.phase=1.f;assert(!fence.admit(p,p,invalid));
  auto vis=L::visual(p);assert(vis&&std::abs(vis->root.y-.170f)<.0001f);
  assert(glm::distance(vis->root,BP::origin+BP::seat[p]+glm::vec3(0,.170f,0))<.0001f);
 }
 const auto start=read(2);for(unsigned p=0;p<3;++p)assert(L::occupied(start,p)==p);
 assert(send(0,BR::Action::Place,0,1001,BR::Bet::Pass,10)==BR::Status::Applied);
 const auto before=read(0);assert(before.balance==990&&!before.display.settledDice);
 assert(host.consume(0,{before.version,sequence[0],before.token,BR::Action::Place,0,BR::Bet::Pass,10},1002,permit,other)==BR::Status::Stale);
 assert(host.tick(16001,permit,other,dice));assert(!rng);
 auto shooter=read(0),observer=read(1);
 BR::ClientControls controls;assert(controls.text(shooter).status.find("YOUR TURN")!=std::string::npos);
 assert(controls.text(observer).status.find("WAIT FOR SHOOTER")!=std::string::npos);
 assert(send(1,BR::Action::Shoot,1,16002)==BR::Status::Locked);
 assert(send(0,BR::Action::Shoot,0,16002)==BR::Status::Applied);
 assert(!read(2).display.settledDice&&!rng);
 connected[3]=true;wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});assert(host.connect(3));
 auto late=read(3);assert(late.display.phase==BR::Phase::Rolling&&!late.display.settledDice&&!late.ownLast&&BR::ClientControls::stake(late)==0);
 assert(L::occupied(late,0)==0&&!BW::decodeStateFor(BW::encodeState(late),0));
 const auto lastSeat=BP::origin+BP::approach[3];poses[3]={lastSeat.x,lastSeat.y,lastSeat.z,0,0,0,true,{}, {},0,Net::PoseScene::Interior};
 assert(send(3,BR::Action::Claim,3,16003)==BR::Status::Applied);
 assert(host.tick(16901,permit,other,dice)&&!rng);
 assert(host.tick(16902,permit,other,dice)&&rng==1);
 assert(read(0).display.point==6&&read(0).display.settledDice->total()==6);
 assert(host.tick(21902,permit,other,dice));
 assert(send(0,BR::Action::Leave,0,21903)==BR::Status::Applied&&host.busy(0));
 assert(!fence.admit(0,0,poses[0])&&!L::occupied(read(2),0));
 // Delayed/duplicate private state must not regress a later accepted ACK or countdown.
 auto fresh=read(1),stale=fresh;stale.acknowledged=0;assert(!L::accept(fresh,stale));
 stale=fresh;stale.display.seconds++;assert(!L::accept(fresh,stale));
 stale=fresh;stale.version.revision--;assert(!L::accept(fresh,stale));
 assert(L::accept(fresh,fresh));
 assert(host.tick(36902,permit,other,dice));assert(host.tick(46902,permit,other,dice));
 assert(host.tick(47802,permit,other,dice)&&rng==2);
 assert(read(0).balance==1010&&!host.busy(0)&&read(0).ownLast->net==10);
 auto old=read(1);assert(host.departResetSession(1,host.generation(1)));fence.clear(1);wallet.peerDisconnected(1);
 connected[1]=false;wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});connected[1]=true;wallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});assert(host.connect(1));
 assert(L::accept(old,read(1))&&!L::accept(read(1),old));
 // Actual authored button centers are projected and picked with the same view.
 unsigned picks=0;
 for(unsigned i=0;i<4;++i)for(float ratio:{.75f,1.f,1.333f,1.777f,2.333f}){
  auto v=L::focus(i,ratio);assert(v);
  for(auto p:BP::placements)if(p.seat==i+1&&(p.module==BP::Module::control_help||p.module==BP::Module::control_wait)){
   auto world=BP::origin+p.local;
   auto ndc=PlayView::project(v->basis,world,v->lens,ratio);
   assert(std::abs(ndc.x)<1&&std::abs(ndc.y)<1);
   auto hit=BubbleSoloVisual::pick(i,v->basis.eye,PlayView::ray(v->basis,ndc,v->lens,ratio),6);
   assert(hit&&*hit==(p.module==BP::Module::control_help?BubbleSoloVisual::Pick::Help:BubbleSoloVisual::Pick::Roll));++picks;
  }
 }
 // Waiting/free point action is intentionally permitted to reach host.
 std::optional<BR::OwnState> free=read(2);free->display.phase=BR::Phase::Waiting;free->display.point=6;free->ownBets={};free->ownTravel={};
 BR::ClientControls freeUI;auto no=[](const BR::Intent&){return false;};freeUI.update({},true,2,free,50000,no);
 BR::Intent intent;assert(freeUI.update({.roll=true},true,2,free,50001,[&](auto x){intent=x;return true;}));assert(intent.action==BR::Action::Shoot);
 // Genuine host free-point continuation: Field resolves at point 6, no wagers remain.
 Phase2::RoomPokerTables freeWallet(2);freeWallet.sync(connected,Phase2::RoomPokerTables::SeatMap{});
 BR::Host fh(freeWallet);assert(fh.connect(0));BR::Serial fsq=0;
 auto ft=[&](BR::Action a,BR::Tick t,BR::Bet b=BR::Bet::Pass,unsigned amount=0){
  const auto o=fh.own(0);return fh.consume(0,{o->version,++fsq,o->token,a,0,b,amount},t,permit,other);};
 assert(fh.tick(1,permit,other,dice));assert(ft(BR::Action::Claim,1)==BR::Status::Applied);
 assert(ft(BR::Action::Place,2,BR::Bet::Field,10)==BR::Status::Applied);
 assert(fh.tick(15002,permit,other,dice)&&fh.own(0)->display.phase==BR::Phase::Rolling);
 assert(fh.tick(15903,permit,other,dice));assert(fh.tick(20903,permit,other,dice));
 auto fs=fh.own(0);assert(fs&&fs->display.phase==BR::Phase::Waiting&&fs->display.point==6&&fs->balance==990&&BR::ClientControls::stake(*fs)==0);
 BR::ClientControls ui;ui.update({},true,0,fs,20904,no);
 assert(ui.update({.roll=true},true,0,fs,20905,[&](auto x){return fh.consume(0,x,20905,permit,other)==BR::Status::Applied;}));
 assert(fh.own(0)->balance==990&&fh.own(0)->display.phase==BR::Phase::Betting);
 assert(fh.tick(35905,permit,other,dice)&&fh.tick(36805,permit,other,dice));
 assert(fh.own(0)->balance==990&&fh.own(0)->display.point==0);
 std::cout<<"Legacy live PASS: measured seat roots, frozen upright wire, 3 peers and observer, delayed/duplicate state, away settlement, reconnect, "<<picks<<" exact control rays, free-point intent.\n";
}
