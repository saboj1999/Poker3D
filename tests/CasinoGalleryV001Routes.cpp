#include "CasinoGalleryV001.h"
#include "CasinoArrival.h"
#include "CasinoGameplayLayout.h"
#include "WalkController.h"
#include "PokerTableLayout.h"
#include "RoulettePlacement.h"
#include "RouletteSeatPose.h"
#include <cassert>
#include <queue>
#include <vector>
#include <iostream>
using namespace Poker3D;
using L=CasinoGameplayLayout;namespace S=CasinoInteriorStairs;namespace C=ChairCollisions;
int main(){
 Slots::Cabinet::enabled=true;
 WalkController w{};w.grandStations=true;w.serviceFixtures=true;w.crapsPreview=true;w.bubblePreview=true;w.pinballPreview=true;w.pinballOnline=true;w.roomSupport=S::support;w.roomNavigation=L::permitsFeet;
 w.secondTable=L::pokerOrigins[1];w.halfWidth=49;w.halfDepth=45;
 std::vector<C::Box> chairs;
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
 w.chairs=chairs;
 constexpr int W=420,H=300;constexpr float step=.25f,x0=-48,z0=-46;
 auto p=[&](int i){return glm::vec3{x0+step*(i%W),0,z0+step*(i/W)};};
 auto idx=[&](glm::vec3 p){return int(std::lround((p.z-z0)/step))*W+int(std::lround((p.x-x0)/step));};
 auto valid=[&](glm::vec3 at){auto test=w;auto eye=at+glm::vec3(0,S::eyeHeight,0);test.eye=eye;return test.supportedStep(eye)&&std::abs(test.eye.y-eye.y)<.02f;};
 auto pose=[](glm::vec3 at){Net::Pose v{};v.x=at.x;v.y=0;v.z=at.z;v.active=true;v.scene=Net::PoseScene::Interior;return v;};
 auto host=[&](glm::vec3 a,glm::vec3 b){return CasinoArrival::admitPose(0,pose(a),pose(b));};
 std::vector<int> parent(W*H,-1);std::vector<char> good(W*H);
 for(int i=0;i<W*H;++i)good[i]=valid(p(i));
 const int start=idx(L::lobbySpawn);assert(good[start]);std::queue<int> q;q.push(start);parent[start]=start;
 while(!q.empty()){
  auto a=q.front();q.pop();
  for(int b:{a-1,a+1,a-W,a+W}){
   if(b<0||b>=W*H||std::abs(p(a).x-p(b).x)>step+.01f||!good[b]||parent[b]!=-1)continue;
   if(!valid((p(a)+p(b))*.5f)||!host(p(a),p(b)))continue;
   parent[b]=a;q.push(b);
  }
 }
 unsigned goodApproaches=0,blocked=0,sweeps=0;
 for(const auto& m:CasinoGalleryV001::mounts){
  auto n=glm::vec3(std::sin(m.yaw),0,std::cos(m.yaw));auto rt=glm::vec3(n.z,0,-n.x);auto c=m.shellPosition+L::shellOrigin;c.y=0;
  unsigned local=0;
  for(float dist:{1.4f,2.f,2.6f,3.2f})for(float x:{-m.width*.5f,0.f,m.width*.5f}){
   auto v=c+n*dist+rt*x;
   if(!valid(v)||!host(v,v)){++blocked;std::cout<<"BLOCK "<<dist<<" "<<x<<"\n";continue;}
   int grid=idx(v),reachable=-1;
   for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x){int i=grid+z*W+x;if(i>=0&&i<W*H&&parent[i]>=0&&glm::distance(p(i),v)<.38f&&valid((p(i)+v)*.5f)&&host(p(i),v))reachable=i;}
   if(reachable<0){++blocked;std::cout<<"NO PATH "<<dist<<" "<<x<<"\n";continue;}
   ++local;++goodApproaches;std::cout<<"OK "<<dist<<" "<<x<<"\n";
   int at=reachable;
   while(at!=start){int b=parent[at];auto a0=p(b),a1=p(at);
    for(unsigned j=0;j<=5;++j){auto k=glm::mix(a0,a1,j/5.f);assert(valid(k)&&host(a0,k));++sweeps;}at=b;
   }
  }
  std::cout<<m.model<<" "<<local<<"/12 full-furnished viewing approaches\n";
  assert(local==12);
 }
 assert(goodApproaches==60&&blocked==0);
 std::cout<<goodApproaches<<" current furnished approaches, "<<blocked<<" obstructed by existing fixtures, "<<sweeps<<" swept local/host samples, 35 chairs, 33 slots, four pinball cabinets, queue guards + integrated gallery unchanged collision\n";
}
