#include "CashierAccess.h"
#include "CasinoArrival.h"
#include "CashierWire.h"
#include "RecoveryClipboard.h"
#include "RoomPokerTables.h"
#include "WalkController.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
namespace A=CashierAccess;namespace Q=ServiceQueues;namespace G=GrandStations;namespace C=CasinoInteriorStairs;
Net::Pose pose(glm::vec3 p,unsigned motion=0){
 Net::Pose n{};n.x=p.x;n.y=p.y;n.z=p.z;n.active=true;n.scene=Net::PoseScene::Interior;n.motion=motion;return n;
}
glm::vec3 eye(glm::vec3 p){return p+glm::vec3(0,C::eyeHeight,0);}
bool step(glm::vec3 a,glm::vec3 b){
 WalkController w{};w.eye=eye(a);w.grandStations=true;w.pinballPreview=true;w.pinballOnline=true;w.bubblePreview=true;
 w.crapsPreview=true;w.roomSupport=C::support;w.roomNavigation=CasinoGameplayLayout::permitsFeet;w.halfWidth=49;w.halfDepth=45;
 Net::Pose n{};
 return w.supportedStep(eye(b))&&Net::decodePose(Net::encodePose(pose(b)),n)&&CasinoArrival::admitPose(1,pose(a),n);
}
int main(){
 Slots::Cabinet::enabled=true;
 assert(G::count(true,G::Cashier)==5&&G::count(true,G::Prize)==2&&G::count(true,G::Jukebox)==2);
 for(auto kind:{G::Cashier,G::Prize,G::Jukebox})assert(G::count(false,kind)==1);
 static_assert(Q::queues[0].postCount==16&&Q::queues[0].railCount==14);
 static_assert(Q::queues[2].postCount==9&&Q::queues[2].railCount==6&&Q::queues[2].rugCount==2);
 static_assert(Q::cashWindowNumbers[0]==2&&Q::cashWindowNumbers[1]==4);
 unsigned approaches=0,routes=0,denied=0,wrong=0;
 auto at=[](float a,float b){return Q::main.at(a,0,b);};
 auto traverse=[&](glm::vec3 from,glm::vec3 to){
   unsigned n=std::max(1u,unsigned(std::ceil(glm::length(to-from)/.04f)));auto prev=from;
   for(unsigned k=1;k<=n;++k){auto p=glm::mix(from,to,float(k)/n);assert(step(prev,p));++routes;prev=p;}
 };
 // Existing #48 queue route from the outer entry all the way to the
 // common guest apron. The same continuous route also permits departure.
 const std::array queueRoute{at(5.90f,4.25f),at(5.90f,.20f),at(4.50f,.20f),
    at(4.50f,3.f),at(3.10f,3.f),at(3.10f,.20f),at(1.80f,.20f)};
 for(unsigned i=1;i<queueRoute.size();++i){traverse(queueRoute[i-1],queueRoute[i]);traverse(queueRoute[i],queueRoute[i-1]);}
 for(unsigned t=0;t<G::count(true,G::Cashier);++t){
   const float b=Q::cashTellers[t];
   const auto target=Q::main.at(Q::mainFront,1.27f,b);
   assert(glm::distance(G::bounds(true,G::Cashier,t).center,target)<.00001f);
   assert(G::nearest(true,G::Cashier,target)==G::prop(true,G::Cashier,t).center());
   // Sample five actual guest front depths by five lateral positions; both
   // current controller and authenticated host pose must admit each.
   for(float a:{1.50f,1.60f,1.70f,1.80f,1.90f})for(float off:{-.36f,-.18f,0.f,.18f,.36f}){
     const auto p=at(a,b+off),e=eye(p),fwd=glm::normalize(target-e);
     assert(step(p,p)&&!Q::blocksAtFloor(e,0.f));
     assert(G::reachableStation(true,G::Cashier,e)==t);
     assert(A::reachable(true,e)==A::Site::Ground&&A::peerSite(true,pose(p))==A::Site::Ground);
     assert(G::aim(true,G::Cashier,e,fwd,e)==t&&A::aim(true,e,fwd,e)==A::Site::Ground);
     assert(!RecoveryClipboard::publicReach(true,e)&&!G::reachable(true,G::Prize,e));
     assert(!G::aim(true,G::Cashier,e,-fwd,e));
     for(unsigned other=0;other<5;++other)if(other!=t){
       assert(!GroundCashier::guestZone(e,other));
       auto wrongTarget=G::bounds(true,G::Cashier,other).center;
       assert(G::aim(true,G::Cashier,e,glm::normalize(wrongTarget-e),e)!=other);++wrong;
     }
     ++approaches;
   }
   // Last normal queue aisle exit (local tangent .2), common apron across
   // front of cage, every window, and return along same unobstructed apron.
   traverse(at(1.80f,.20f),at(1.80f,b));
   traverse(at(1.80f,b),at(1.50f,b));
   traverse(at(1.50f,b),at(1.80f,b));
   traverse(at(1.80f,b),at(1.80f,.20f));
   for(float a:{-2.f,-1.1f,0.f,.6f,1.10f,1.26f,1.41f,4.f,5.6f,7.f}){
     auto p=at(a,b),e=eye(p);
     assert(!A::reachable(true,e)&&!A::peerSite(true,pose(p))&&!A::aim(true,e,glm::normalize(target-e),e));++denied;
   }
   auto p=at(1.75f,b),e=eye(p),backEye=Q::main.at(-.5f,1.464f,b);
   assert(!G::aim(true,G::Cashier,backEye,glm::normalize(target-backEye),e));++denied;
   for(unsigned motion:{3u,4u,5u,6u}){
     assert(!A::peerSite(true,pose(p,motion)));++denied;
   }
   auto forged=pose(p);forged.scene=Net::PoseScene::Exterior;assert(!A::peerSite(true,forged));++denied;
   forged=pose(p);forged.active=false;assert(!A::peerSite(true,forged));++denied;
   forged=pose(p);forged.y=.22f;assert(!A::peerSite(true,forged));++denied;
   forged=pose(p);forged.y=5.44f;assert(!A::peerSite(true,forged));++denied;
 }
 // The small midpoint gaps prevent an overlapping service lane even
 // with the existing authenticated pose allowance.
 for(float b:{-1.572f,-.524f,.524f,1.572f}){
   auto p=at(1.75f,b),e=eye(p);assert(step(p,p));
   assert(!A::reachable(true,e)&&!A::peerSite(true,pose(p)));++denied;
 }
 // Queue rope starts in front, denies standing on the rope and reaching
 // through it. Check every first-row window-aligned segment.
 for(float b:{1.0f,1.4f,1.8f,2.2f,2.6f,3.f,3.4f}){
   auto p=at(2.4f,b);assert(Q::blocksAtFloor(p,0.f));assert(!A::peerSite(true,pose(p)));++denied;
 }
 for(float b:{-3.55f,-3.30f,-3.08f}){
   auto p=at(.20f,b);assert(RecoveryClipboard::publicReach(true,eye(p)));assert(!A::peerSite(true,pose(p)));++denied;
 }
 Phase2::RoomPokerTables host;host.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
 auto state=[&](unsigned peer){
   auto s=host.cashierState(peer);assert(s);
   auto decoded=CashierWire::decodeState(CashierWire::encodeState(*s));
   assert(decoded&&decoded->recipient==peer);return *decoded;
 };
 unsigned seq[2]={1,1},exchanges=0;
 for(unsigned t=0;t<5;++t)for(unsigned peer=0;peer<2;++peer){
   auto p=at(1.80f,Q::cashTellers[t]);auto e=eye(p);
   auto initial=state(peer),other=state(1-peer);
   auto send=[&](CashierRequest r,glm::vec3 pos,bool committed=false){
     auto wire=CashierWire::decodeRequest(CashierWire::encodeRequest(r));assert(wire&&*wire==r);
     const auto site=peer==0?A::reachable(true,eye(pos)):A::peerSite(true,pose(pos));
     return host.submitCashier(int(peer),*wire,A::permits(site,*wire)&&!committed);
   };
   CashierRequest buy{seq[peer]++,ExchangeDirection::BuyChips,137};
   assert(send(buy,p)==ExchangeResult::Applied);
   assert(state(peer).money==initial.money-137&&state(peer).chips==initial.chips+137);
   assert(send(buy,p)==ExchangeResult::AlreadyApplied&&state(peer).chips==initial.chips+137);
   assert(state(1-peer)==other);
   CashierRequest sale{seq[peer]++,ExchangeDirection::SellChips,137};
   assert(send(sale,p)==ExchangeResult::Applied&&state(peer).money==initial.money&&state(peer).chips==initial.chips);
   assert(send({seq[peer]++,ExchangeDirection::BuyChips,1},at(-.8f,Q::cashTellers[t]))==ExchangeResult::Unavailable);
   assert(send({seq[peer]++,ExchangeDirection::BuyChips,1},p,true)==ExchangeResult::Unavailable);
   assert(state(peer).money==initial.money&&state(peer).chips==initial.chips&&state(1-peer)==other);
   ++exchanges;
 }
 std::cout<<approaches<<" current five-register local/host guest approaches, "<<wrong<<" wrong-teller rejects, "<<routes<<" continuous local/host apron steps, "<<denied<<" invalid/rope/rear/clipboard/forged pose denials; "<<exchanges<<" actual host/guest wallet buy/sell rounds with exact 137 chip results and no duplicate/cross-peer mutation PASS\n";
}
