#include "RecoveryClipboard.h"
#include "GroundCashier.h"
#include "RecoveryQuizUi.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace C=RecoveryClipboard;namespace Q=RecoveryQuiz;
int main(){
 unsigned good=0,bad=0;
 for(float a:{.04f,.15f,.25f,.35f,.48f})for(float b:{-3.04f,-3.16f,-3.28f,-3.4f,-3.60f}){
  auto eye=C::frame.at(a,1.464f,b);auto target=C::frame.at(C::front,C::top+.322f,C::side-.008f);auto f=glm::normalize(target-eye);
  assert(C::publicReach(true,eye)&&C::aimed(true,eye,eye,f)&&!C::aimed(true,eye,eye,-f));assert(!GroundCashier::guestZone(eye,0)&&!GroundCashier::guestZone(eye,1));assert(!ServiceQueues::blocksAtFloor(eye,0));++good;
 }
 for(float a:{-.5f,-.05f,.6f,1.3f,1.85f})for(float b:{-3.04f,-3.30f,-3.60f}){assert(!C::publicReach(true,C::frame.at(a,1.464f,b)));++bad;}
 for(float b:{-3.66f,-3.01f,-2.9f,-2.1f,0.f,3.3f}){assert(!C::publicReach(true,C::frame.at(C::front,1.464f,b)));++bad;}
 // The rejected front-edge position and both ordinary tellers never enter the quiz.
 for(float b:{-2.1f,-1.048f,1.048f}){assert(!C::publicReach(true,C::frame.at(1.8f,1.464f,b)));++bad;}
 auto eye=C::frame.at(C::front,1.464f,-3.3f);assert(!C::publicReach(false,eye));assert(!C::publicReach(true,C::frame.at(C::front,6.904f,-3.3f)));assert(!C::aimed(true,eye,C::frame.at(C::front,1.464f,0),glm::vec3(-1,0,0)));
 C::OpenKey key;Q::Controller ctrl;Q::Input i{};i.focused=true;i.permitted=true;
 i.open=key.poll(true,true);assert(i.open);assert(!ctrl.update(i).intent&&!ctrl.open()); // ineligible/inaccurate aim
 i.mayEnter=true;i.open=key.poll(true,true);assert(!i.open&&!ctrl.update(i).intent); // holding E while moving/looking cannot open
 i.open=key.poll(false,true);assert(!ctrl.update(i).intent);i.open=key.poll(true,true);auto r=ctrl.update(i);assert(ctrl.open()&&r.intent&&r.intent->action==Q::Wire::Action::Open);
 i.open=key.poll(true,false);i.focused=false;r=ctrl.update(i);assert(!ctrl.open()&&r.intent&&r.intent->action==Q::Wire::Action::Cancel);i.focused=true;i.open=key.poll(true,true);assert(!i.open);assert(ctrl.update(i).consume);
 i.neutral=true;i.open=key.poll(false,true);ctrl.update(i);i.neutral=false;i.open=key.poll(true,true);assert(ctrl.update(i).intent&&ctrl.open());
 // Full desk entry -> private wire request -> authority/ledger -> real UI receipt.
 for(int initial:{0,999,1000}){
  Q::Authority authority(42);Q::Controller client;C::OpenKey physical;Q::Balance funds{initial,0,0,C::publicReach(true,eye)};
  Q::Input u{};u.permitted=u.focused=true;u.mayEnter=Q::eligible(funds)&&C::aimed(true,eye,eye,glm::normalize(C::origin-eye));u.open=physical.poll(true,true);
  auto enter=client.update(u);if(initial==1000){assert(!enter.intent&&!client.open());assert(Q::Wire::apply(authority,44,{Q::Wire::Action::Gift},funds,1,[](int){assert(false);return true;}).phase==Q::Phase::Locked);continue;}
  assert(enter.intent&&enter.intent->action==Q::Wire::Action::Open);
  auto credit=[&](int c){funds.money+=c;return true;};
  auto transfer=[&](Q::Controller::Result r,Q::Tick now){assert(r.intent);auto view=Q::Wire::apply(authority,44,*r.intent,funds,now,credit);auto packet=Q::Wire::decodeView(Q::Wire::encode(0,view));assert(packet);client.receive(std::move(*packet),now);return view;};
  assert(transfer(enter,1).phase==Q::Phase::Ready);u.open=physical.poll(false,true);u.gift=true;
  auto received=transfer(client.update(u),2);assert(received.phase==Q::Phase::Completed&&received.reward==100&&funds.money==initial+100);
  u.mayEnter=false;u.gift=false;u.now=3;assert(client.update(u).consume&&client.open()&&client.view().reward==100);
  assert(Q::Wire::apply(authority,44,{Q::Wire::Action::Gift},funds,3,credit).reward!=100||funds.money==initial+100);assert(funds.money==initial+100);
  u.close=true;u.neutral=false;auto leave=client.update(u);assert(leave.intent&&leave.intent->action==Q::Wire::Action::Cancel&&!client.open()&&leave.capture==true);
  u.close=false;u.neutral=true;client.update(u);u.mayEnter=Q::eligible(funds);u.open=physical.poll(true,true);auto retry=client.update(u);
  if(initial==999){assert(!retry.intent&&!client.open());continue;}
  assert(transfer(retry,4).phase==Q::Phase::Ready);u.open=physical.poll(false,true);u.keys[0]=true;auto q=transfer(client.update(u),5);
  assert(q.phase==Q::Phase::Question);
  for(unsigned question=1;question<=5;++question){
   u.keys.fill(false);client.update(u);auto stem=std::find_if(Q::bank.begin(),Q::bank.end(),[&](auto& item){return item.text==q.prompt.text;});assert(stem!=Q::bank.end());
   auto option=std::find(q.prompt.choices.begin(),q.prompt.choices.end(),stem->choices[stem->correct]);assert(option!=q.prompt.choices.end());u.keys[option-q.prompt.choices.begin()]=true;
   q=transfer(client.update(u),5+question);
  }
  assert(q.phase==Q::Phase::Completed&&q.correct==5&&q.reward==100&&funds.money==200);
 }
 assert(C::front+.24f<ServiceQueues::mainFront&&C::side-.030f<-ServiceQueues::mainHalfWidth);
 assert(ServiceQueues::blocksAtFloor(C::frame.at(C::front,1.464f,-2.99f),0.f));assert(!ServiceQueues::blocksAtFloor(C::frame.at(C::front,1.464f,-3.02f),0.f));
 std::cout<<good<<" exact front pose/ray/teller-independent positions and "<<bad+2<<" invalid/floor/noncasino; no held E enter or focus replay; fail-closed eligibility PASS\n";
}
