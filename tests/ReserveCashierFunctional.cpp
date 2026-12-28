#include "CashierAccess.h"
#include "CasinoArrival.h"
#include "WalkController.h"
#include "RoomPokerTables.h"
#include "CashierWire.h"
#include <iostream>
#include <cassert>
using namespace Poker3D;namespace A=CashierAccess;namespace Q=ServiceQueues;namespace C=CasinoInteriorStairs;
Net::Pose pose(glm::vec3 p,unsigned motion=0){Net::Pose n{};n.x=p.x;n.y=p.y;n.z=p.z;n.active=true;n.scene=Net::PoseScene::Interior;n.motion=motion;return n;}
bool step(glm::vec3 a,glm::vec3 b){WalkController w{};w.eye=a+glm::vec3(0,C::eyeHeight,0);w.grandStations=true;w.roomSupport=C::support;w.roomNavigation=CasinoGameplayLayout::permitsFeet;w.halfWidth=49;w.halfDepth=45;Net::Pose n{};return w.supportedStep(b+glm::vec3(0,C::eyeHeight,0))&&Net::decodePose(Net::encodePose(pose(b)),n)&&CasinoArrival::admitPose(1,pose(a),n);}
int main(){Slots::Cabinet::enabled=true;unsigned approach=0,apron=0,paths=0,denied=0;
 auto at=[](float a,float b){return Q::reserve.at(a,0,b);};
 auto eye=[](glm::vec3 p){return p+glm::vec3(0,C::eyeHeight,0);};
 for(unsigned teller=0;teller<2;++teller){const float z=A::reserveTellers[teller];
 for(float a:{1.50f,1.65f,1.8f,1.95f,2.1f,2.25f,2.4f})for(float off:{-.28f,-.14f,0.f,.14f,.28f}){
  auto p=at(a,z+off);auto e=eye(p);auto target=Q::reserve.at(Q::reserveFront,1.27f,z);
  assert(step(p,p)&&A::reachable(true,e)==A::Site::Reserve&&A::peerSite(true,pose(p))==A::Site::Reserve);
  assert(A::aim(true,e,glm::normalize(target-e),e)==A::Site::Reserve&&A::reserveAim(e,glm::normalize(target-e),e)==teller);
  assert(!A::aim(true,e,glm::normalize(e-target),e));assert(!A::peerSite(false,pose(p)));
  ++approach;
 }}
 for(float a:{1.50f,1.70f,1.90f,2.10f,2.30f,2.50f})for(int z=-16;z<=16;z++){auto p=at(a,float(z)*.1f);assert(step(p,p));++apron;}
 // Each register gets its own independent lane, front apron and lateral exit.
 auto traverse=[&](std::initializer_list<glm::vec3> points){auto i=points.begin(),j=i+1;for(;j!=points.end();++i,++j){const unsigned n=unsigned(std::ceil(glm::length(*j-*i)/.04f));auto prev=*i;for(unsigned k=1;k<=n;++k){auto p=glm::mix(*i,*j,float(k)/n);assert(step(prev,p));++paths;prev=p;}}};
 for(float z:A::reserveTellers){float side=z>0?2.15f:-2.15f;
    for(float offset:{-.30f,0.f,.30f})for(float a=2.95f;a<=5.75f;a+=.10f){auto p=at(a,z+offset);assert(step(p,p));}
    traverse({at(6.25f,z),at(2.15f,z),at(1.65f,z),at(1.65f,side),at(6.25f,side)});
    traverse({at(6.25f,side),at(2.10f,side),at(2.10f,z),at(1.65f,z),at(2.15f,z),at(6.25f,z)});
 }
 // A player may not cross the center or outer rail through the queue.
 for(float a:{3.2f,4.35f,5.55f})for(float b:{-1.6f,0.f,1.6f}) {
  auto l=at(a,b-.5f),r=at(a,b+.5f);assert(step(l,l)&&step(r,r));
  assert(!step(l,r)&&!step(r,l));++denied;
 }
 traverse({at(1.75f,-1.35f),at(1.75f,1.35f)});traverse({at(2.25f,1.35f),at(2.25f,-1.35f)});
 for(float a:{-.9f,.3f,1.0f,1.20f,3.f,4.5f,6.3f})for(float z:{-.8f,0.f,.8f}){auto p=at(a,z);assert(!A::peerSite(true,pose(p)));++denied;}
 for(unsigned mode:{3u,4u,5u,6u}){assert(!A::peerSite(true,pose(at(1.7f,.8f),mode)));++denied;}
 auto wrong=pose({at(1.7f,.8f).x,0,at(1.7f,.8f).z});assert(A::peerSite(true,wrong)!=A::Site::Reserve);wrong=pose(at(1.7f,.8f));wrong.scene=Net::PoseScene::Exterior;assert(!A::peerSite(true,wrong));wrong=pose(at(1.7f,.8f));wrong.active=false;assert(!A::peerSite(true,wrong));
 // Existing ground teller gate unchanged.
 for(unsigned i=0;i<2;++i){auto e=GrandStations::approach(true,GrandStations::Cashier,i,1.8f);auto q=GrandStations::bounds(true,GrandStations::Cashier,i).center;assert(A::reachable(true,e)==A::Site::Ground&&A::aim(true,e,glm::normalize(q-e),e)==A::Site::Ground);}
 LocalWallet local;int c=490;auto ui=A::displayRules(local.cashierRules(),true);assert(ui.moneyPerLot==100&&ui.chipsPerLot==100);assert(CashierAmount::maximum(250,490,ui,ExchangeDirection::BuyChips)==2);assert(CashierAmount::maximum(250,490,ui,ExchangeDirection::SellChips)==4);assert(!CashierAmount::exactLots("137",4,100)&&CashierAmount::exactLots("200",4,100)==2);
 auto r=A::toWire({1,ExchangeDirection::BuyChips,1},true);assert(r&&r->lots==100&&A::permits(A::Site::Reserve,*r));assert(local.exchange(0,*r,c,true,0)==ExchangeResult::Applied&&c==590);assert(!A::toWire({2,ExchangeDirection::BuyChips,10001},true));
 Phase2::RoomPokerTables host;host.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});assert(host.setRouletteChips(0,490)&&host.setRouletteChips(1,490));
 auto send=[&](unsigned p,CashierRequest r,Net::Pose from,bool other=false){auto req=CashierWire::decodeRequest(CashierWire::encodeRequest(r));assert(req&&*req==r);auto site=A::peerSite(true,from);auto result=host.submitCashier(p,*req,A::permits(site,*req)&&!other);auto state=host.cashierState(p);auto pkt=CashierWire::decodeState(CashierWire::encodeState(*state));assert(pkt&&pkt->recipient==p&&pkt->receipt.sequence==r.sequence);return result;};
 for(unsigned p=0;p<2;++p){auto from=pose(at(1.7f,A::reserveTellers[p]));assert(send(p,{1,ExchangeDirection::BuyChips,137},from)==ExchangeResult::Unavailable&&host.cashierState(p)->chips==490);assert(send(p,{2,ExchangeDirection::BuyChips,100},from)==ExchangeResult::Applied&&host.cashierState(p)->chips==590);assert(send(p,{2,ExchangeDirection::BuyChips,100},from)==ExchangeResult::AlreadyApplied&&host.cashierState(p)->chips==590);assert(send(p,{3,ExchangeDirection::SellChips,200},from,true)==ExchangeResult::Unavailable&&host.cashierState(p)->chips==590);assert(send(p,{4,ExchangeDirection::SellChips,200},from)==ExchangeResult::Applied&&host.cashierState(p)->chips==390);assert(send(p,{5,ExchangeDirection::SellChips,400},from)==ExchangeResult::InsufficientChips&&host.cashierState(p)->chips==390);assert(send(p,{6,ExchangeDirection::BuyChips,6000},from)==ExchangeResult::InsufficientMoney&&host.cashierState(p)->chips==390);assert(send(p,{7,ExchangeDirection::BuyChips,100},pose(at(.5f,A::reserveTellers[p])))==ExchangeResult::Unavailable&&host.cashierState(p)->chips==390);}
 std::cout<<approach<<" exact actual Reserve teller from local and host authenticated pose+aim, "<<apron<<" free two-way apron points, "<<paths<<" continuous actual upper controller+host codec path steps, "<<denied<<" invalid reach/airborne rejected. Two-peer actual ledger 100-unit exchange, forged137/blocked/insufficient/no duplicate, unchanged wire/ground PASS\n";
}
