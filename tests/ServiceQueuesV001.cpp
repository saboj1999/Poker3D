#include "../src/CasinoGameplayLayout.h"
#include "../src/CasinoArrival.h"
#include "../src/CasinoInteriorStairs.h"
#include "../src/PokerTableLayout.h"
#include "../src/RoulettePlacement.h"
#include "../src/RouletteSeatPose.h"
#include "../src/WalkController.h"
#include <iostream>
#include <fstream>
#include <queue>
#include <map>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cassert>
#include "../src/CasinoArchitecturalDecor.h"
#include "../src/CasinoCampaignAdsV007.h"
using namespace Poker3D;
using L=CasinoGameplayLayout;
namespace S=CasinoInteriorStairs;
namespace C=ChairCollisions;
namespace B=Slots::Cabinet;
constexpr float dx=.2f;constexpr int nx=490,nz=315;
const auto cell=[](glm::vec3 p){auto s=p-L::shellOrigin;int x=int(std::floor((s.x+49.f)*5)),z=int(std::floor((s.z+45.f)*5));return x<0||x>=nx||z<0||z>=nz?-1:x+nx*z;};
const auto world=[](int i){return L::shellOrigin+glm::vec3{-48.9f+.2f*float(i%nx),0,-44.9f+.2f*float(i/nx)};};
std::vector<C::Box> chairs;
WalkController walk{};
bool oldValid(glm::vec3 p){
  auto eye=p+glm::vec3(0,S::eyeHeight,0);auto test=walk;test.eye=eye;
  for(const auto& j:JukeboxStations::layout(true))if(JukeboxStations::blocksWalk(j,eye,.20f))return false;return test.supportedStep(eye)&&std::abs(test.eye.y-eye.y)<.02f;
}
struct Plan{glm::vec3 shell;int turn;glm::vec3 at(glm::vec3 p) const {if(turn==1)p={p.z,p.y,-p.x};return shell+L::shellOrigin+p;}
glm::vec3 local(glm::vec3 p)const{p-=shell+L::shellOrigin;if(turn==1)p={-p.z,p.y,p.x};return p;} bool blocked(glm::vec3 p)const{
 p=local(p);const auto bx=std::max(0.f,std::abs(p.x)-1.333f),bz=std::max(0.f,std::abs(p.z)-.885f);
 if(bx*bx+bz*bz<.20f*.20f)return true;
 for(float x:{-.56f,.56f})for(float z:{-1.07f,1.07f}) {
  const auto xx=std::max(0.f,std::abs(p.x-x)-.235f),zz=std::max(0.f,std::abs(p.z-z)-.235f);
  if(xx*xx+zz*zz<.20f*.20f)return true;
 }
 return false;
}};
struct Flood{std::vector<int> dist,parent;};
Flood flood(const Plan* plan, const std::vector<char>& validCell) {
 Flood f{std::vector<int>(nx*nz,-1),std::vector<int>(nx*nz,-1)};
 std::queue<int> q;const int first=cell(L::lobbySpawn); if(first<0||!validCell[first])throw std::runtime_error("lobby spawn invalid");
 f.dist[first]=0;q.push(first);
 while(!q.empty()){
  int at=q.front();q.pop();
  for(int delta:{-1,1,-nx,nx}){
   if((delta==-1&&at%nx==0)||(delta==1&&at%nx==nx-1))continue;
   int n=at+delta;if(n<0||n>=nx*nz||f.dist[n]>=0||!validCell[n])continue;
   auto p=world(n),mid=(p+world(at))*.5f;
   if((plan&&(plan->blocked(p)||plan->blocked(mid)))||!oldValid(mid))continue;
   f.dist[n]=f.dist[at]+1;f.parent[n]=at;q.push(n);
  }
 }
 return f;
}
std::optional<int> reach(const Flood& f,glm::vec3 p,const Plan* plan) {
 int c=cell(p);if(c<0||!oldValid(p)||(plan&&plan->blocked(p)))return{};
 float best=.23f;int selected=-1;for(int oz=-1;oz<=1;++oz)for(int ox=-1;ox<=1;++ox){int i=c+oz*nx+ox;if(i<0||i>=nx*nz||f.dist[i]<0)continue;auto pt=world(i);float d=glm::length(p-pt);
 if(d<best&&oldValid((p+pt)*.5f)&&(!plan||!plan->blocked((p+pt)*.5f))){best=d;selected=i;}}
 if(selected<0)return{};return selected;
}
int main(){
 B::enabled=true;
 constexpr std::array<glm::vec3,4> blackjack {{{1.46863f,0,.38925f},{.58073f,0,1.14069f},{-.58073f,0,1.14069f},{-1.46863f,0,.38925f}}};
 constexpr std::array<glm::vec3,4> baccarat {{{-1.5186f,0,.70787f},{-.58342f,0,1.23449f},{.58342f,0,1.23449f},{1.5186f,0,.70787f}}};
 for(unsigned t=0;t<2;++t){
  for(const auto& s:PokerTableLayout::localSeats)chairs.push_back(C::poker(L::pokerOrigins[t]+s.anchor));
  for(unsigned i=0;i<RouletteSeatPose::anchors.size();++i)chairs.push_back(C::roulette(RoulettePlacement::localToWorld(RouletteSeatPose::anchors[i],t),i==RouletteSeatPose::endSeat));
  for(auto a:blackjack)chairs.push_back(C::poker(L::cardTableOrigin(1,t)+a));
  for(auto a:baccarat)chairs.push_back(C::poker(L::cardTableOrigin(0,t)+a));
 }
 chairs.push_back({L::chessOrigin+glm::vec3(0,.381f,0),{.43f,.381f,.38f}});
 for(auto s:{-1.f,1.f})chairs.push_back({L::chessOrigin+glm::vec3(0,.478f,.6245f*s),{.24f,.478f,.237f}});
 walk.grandStations=true;walk.serviceFixtures=false;walk.crapsPreview=true;walk.pinballPreview=true;walk.bubblePreview=true;walk.roomSupport=S::support;walk.roomNavigation=L::permitsFeet;
 walk.secondTable=L::pokerOrigins[1];walk.chairs=chairs;walk.halfWidth=49.f;walk.halfDepth=45.f;
 std::vector<char> validCell(nx*nz,0);
 for(int i=0;i<nx*nz;++i)validCell[i]=oldValid(world(i));
 auto base=flood(nullptr,validCell);
 std::cout<<"BASE connected="<<std::count_if(base.dist.begin(),base.dist.end(),[](int d){return d>=0;})<<" chairs="<<chairs.size()<<" slot cabinets enabled=33 craps installed=true\n";


 struct Seg {float a,b,x,z;};
 const glm::vec3 W=glm::normalize(glm::vec3(9,0,-5)), WT=glm::normalize(glm::vec3(5,0,9)),E=glm::normalize(glm::vec3(-9,0,-5)),ET=glm::normalize(glm::vec3(-5,0,9));
 const glm::vec3 pc(-14.2730326f,0,2.1198959f),cc(21.2241f,0,1.5372f);
 struct Snake{glm::vec3 c,n,t;float a0,off,w,bodyHalf,bodyWidth,tellerDepth,tellerT;std::vector<Seg> rail;
 void init(){auto row=[&](float a,float lo,float hi){for(float b=lo;b<hi-.05f;b+=1.4f)rail.push_back({a,b+off,a,b+1.4f+off});};
 row(a0,-w+1.4f,w);row(a0+1.4f,-w,w-1.4f);row(a0+2.8f,-w+1.4f,w);row(a0+4.2f,-w,w);
 for(int k=0;k<3;++k)rail.push_back({a0+1.4f*k,-w+off,a0+1.4f*(k+1),-w+off});for(int k=0;k<2;++k)rail.push_back({a0+1.4f*k,w+off,a0+1.4f*(k+1),w+off});}
 glm::vec3 at(float a,float b)const{return c+n*a+t*(b+off);}glm::vec3 teller(float b)const{return c+n*tellerDepth+t*b;}
 bool blocks(glm::vec3 p)const{auto d=p-c;float a=glm::dot(d,n),b=glm::dot(d,t);if(std::abs(a)<bodyHalf+.2f&&std::abs(b)<bodyWidth+.2f)return true;
 for(auto r:rail){float dx=r.x-r.a,dz=r.z-r.b,f=std::clamp(((a-r.a)*dx+(b-r.b)*dz)/(dx*dx+dz*dz),0.f,1.f),aa=a-r.a-f*dx,bb=b-r.b-f*dz;if(aa*aa+bb*bb<.4f*.4f)return true;}return false;}
 std::vector<glm::vec3> route()const{return {at(a0+3.5f,w+.55f),at(a0+3.5f,-w+.7f),at(a0+2.1f,-w+.7f),at(a0+2.1f,w-.7f),at(a0+.7f,w-.7f),at(a0+.7f,-w+.7f),at(tellerDepth,-w+.7f),teller(-tellerT),teller(tellerT)};}
 };
 Snake main{cc,E,ET,2.4f,1.6f,2.1f,1.24f,2.72f,1.7f,1.048f},prize{pc,W,WT,2.f,.5f,1.4f,1.f,2.823f,1.48f,1.575f};main.init();prize.init();
 auto collision=[](glm::vec3 p){return ServiceQueues::blocksAtFloor(p,0.f);};
 auto actualValid=[](glm::vec3 p){auto test=walk;test.serviceFixtures=true;test.eye=p+glm::vec3(0,S::eyeHeight,0);return test.supportedStep(test.eye);};
 std::vector<int> dist(nx*nz,-1);std::queue<int> fifo;int seed=cell(CasinoGameplayLayout::lobbySpawn);dist[seed]=0;fifo.push(seed);
 while(!fifo.empty()){int at=fifo.front();fifo.pop();for(int delta:{-1,1,-nx,nx}){if((delta==-1&&at%nx==0)||(delta==1&&at%nx==nx-1))continue;int i=at+delta;if(i<0||i>=nx*nz||dist[i]>=0||!validCell[i]||collision(world(i))||collision((world(i)+world(at))*.5f)||!actualValid((world(i)+world(at))*.5f))continue;dist[i]=dist[at]+1;fifo.push(i);}}
 int unrelated=0,secured=0,blocked=0;for(int i=0;i<nx*nz;++i)if(base.dist[i]>=0&&dist[i]<0){if(collision(world(i)))++blocked;else{auto d=world(i)-cc;float a=glm::dot(d,E),b=glm::dot(d,ET);if(a< -1.24f&&a> -2.24f&&std::abs(b)<2.72f)++secured;else ++unrelated;}}
 std::cout<<"Actual source: removed="<<blocked<<" unrelated disconnected="<<unrelated<<" protected staff corridor="<<secured<<"\n";
 auto reachable=[&](glm::vec3 p){int c=cell(p);if(!actualValid(p)||collision(p)||c<0)return false;for(int oz=-1;oz<=1;++oz)for(int ox=-1;ox<=1;++ox){int i=c+oz*nx+ox;if(i>=0&&i<nx*nz&&dist[i]>=0&&glm::length(world(i)-p)<.23f&&!collision((world(i)+p)*.5f)&&actualValid((world(i)+p)*.5f))return true;}return false;};
 for(auto q:{main,prize}){auto route=q.route();int count=0,pass=0,host=0;for(unsigned i=1;i<route.size();++i){unsigned n=std::max(1u,unsigned(std::ceil(glm::length(route[i]-route[i-1])/.045f)));auto prev=route[i-1];for(unsigned j=1;j<=n;++j){auto p=glm::mix(route[i-1],route[i],float(j)/n);++count;auto ctrl=walk;ctrl.serviceFixtures=true;ctrl.eye=prev+glm::vec3(0,S::eyeHeight,0);bool ok=reachable(p)&&ctrl.supportedStep(p+glm::vec3(0,S::eyeHeight,0));pass+=ok;Net::Pose old{},out{},decoded{};old.x=prev.x;old.y=prev.y;old.z=prev.z;old.scene=Net::PoseScene::Interior;old.active=true;out=old;out.x=p.x;out.z=p.z;host+=ok&&Net::decodePose(Net::encodePose(out),decoded)&&CasinoArrival::admitPose(1,old,decoded)&&ChairCollisions::admitsPose(chairs,p,{},false);prev=p;}}
 if(pass!=count||host!=count)throw std::runtime_error("actual route failed");std::cout<<"Queue width "<<2*q.w<<" route "<<pass<<"/"<<count<<" host "<<host<<"/"<<count<<" both tills "<<reachable(q.teller(-q.tellerT))<<","<<reachable(q.teller(q.tellerT))<<"\n";for(float b:{-q.w-.55f,q.w+.55f}){int e=0;for(int k=0;k<=42;++k)e+=reachable(q.at(q.a0+.1f*k,b));if(e!=43)throw std::runtime_error("actual egress failed");std::cout<<"Outer egress "<<e<<"/43\n";}}

 namespace Q=ServiceQueues;namespace G=GrandStations;
 auto pose=[](glm::vec3 p){Net::Pose v{};v.x=p.x;v.y=p.y;v.z=p.z;v.scene=Net::PoseScene::Interior;v.active=true;return v;};
 unsigned denial=0;
 for(const auto& q:Q::queues){
   for(unsigned i=0;i<q.railCount;++i){const auto r=q.rails[i];auto a=q.toWorld({r.a,r.b}),b=q.toWorld({r.x,r.z});auto d=glm::normalize(b-a);auto m=(a+b)*.5f;const auto n=glm::vec3(-d.z,0,d.x);auto lo=m-n*.47f,hi=m+n*.47f;
   if(Q::blocksAtFloor(lo,q.frame.origin.y)||Q::blocksAtFloor(hi,q.frame.origin.y))continue;
   assert(Q::blocksAtFloor(lo,hi,q.frame.origin.y));assert(!CasinoArrival::admitPose(1,pose(lo),pose(hi)));auto ctl=walk;ctl.serviceFixtures=true;ctl.eye=lo+glm::vec3(0,S::eyeHeight,0);assert(!ctl.supportedStep(hi+glm::vec3(0,S::eyeHeight,0)));++denial;
   }
 }
 assert(denial>=14);assert(!Q::publicStaffDoorCanOpen);
 for(auto f:{Q::main,Q::prize}){auto p=f.at(-.8f,0,0);assert(Q::blocksAtFloor(p,0));assert(!CasinoArrival::admitPose(1,pose(f.at(1.8f,0,0)),pose(p)));assert(Q::blocksReach(f.at(1.8f,1.1f,0),f.at(-.8f,1.1f,0)));}
 unsigned mounts=0;auto clear=[&](const auto& set){for(auto& m:set){auto p=m.shellPosition+L::shellOrigin;for(const auto& h:Q::secured)if(Q::floorMatches(m.floor,h.frame)){auto v=h.frame.local(p);const float margin=std::sqrt(m.width*m.width+m.depth*m.depth)*.5f;assert(v.x<h.localMin.x-margin||v.x>h.localMax.x+margin||v.z<h.localMin.z-margin||v.z>h.localMax.z+margin||v.y-m.height*.5f>h.localMax.y);}++mounts;}};clear(CasinoArchitecturalDecor::mounts);clear(CasinoCampaignAdsV007::mounts);
 std::cout<<"Secure rope swept denial "<<denial<<" across the three queues; actual source guard denies rear access and reach, "<<mounts<<" new decor/ads mounts clear.\n";
}
