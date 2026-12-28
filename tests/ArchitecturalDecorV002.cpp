#include "CasinoArchitecturalDecor.h"
#include "CasinoGameplayLayout.h"
#include "CasinoInteriorStairs.h"
#include "PokerTableLayout.h"
#include "RoulettePlacement.h"
#include "RouletteSeatPose.h"
#include "WalkController.h"
#include "JumpController.h"
#include <cassert>
#include <iostream>
#include <queue>
#include <vector>
#include <limits>
using namespace Poker3D;
using L=CasinoGameplayLayout;
namespace S=CasinoInteriorStairs;
namespace D=CasinoArchitecturalDecor;
namespace C=ChairCollisions;
namespace R=RoulettePlacement;
int main(){
 std::vector<C::Box> chairs;
 std::vector<glm::vec3> seats;
 constexpr const auto& roulette=RouletteSeatPose::anchors;
 constexpr std::array<glm::vec3,4> blackjack {{{1.46863f,0,.38925f},{.58073f,0,1.14069f},{-.58073f,0,1.14069f},{-1.46863f,0,.38925f}}};
 constexpr std::array<glm::vec3,4> baccarat {{{-1.5186f,0,.70787f},{-.58342f,0,1.23449f},{.58342f,0,1.23449f},{1.5186f,0,.70787f}}};
 for(unsigned t=0;t<2;++t){
  for(auto s:PokerTableLayout::localSeats){auto p=L::pokerOrigins[t]+s.anchor;chairs.push_back(C::poker(p));seats.push_back(p);}
  for(unsigned i=0;i<roulette.size();++i){auto p=R::localToWorld(roulette[i],t);chairs.push_back(C::roulette(p,i==RouletteSeatPose::endSeat));seats.push_back(p);}
  for(auto a:blackjack){auto p=L::cardTableOrigin(1,t)+a;chairs.push_back(C::poker(p));seats.push_back(p);}
  for(auto a:baccarat){auto p=L::cardTableOrigin(0,t)+a;chairs.push_back(C::poker(p));seats.push_back(p);}
 }
 chairs.push_back({L::chessOrigin+glm::vec3(0,.381f,0),{.43f,.381f,.38f}});
 for(float side:{1.f,-1.f}){auto p=L::chessOrigin+glm::vec3(0,0,.60f*side);chairs.push_back({p+glm::vec3(0,.478f,.0245f*side),{.24f,.478f,.237f}});seats.push_back(p);}
 for(const auto& p:VipSeating::props)for(const auto& a:p.seats){
  const float yaw=VipSeating::yaw(p),c=std::cos(yaw),s=std::sin(yaw);
  const auto q=a.surface;seats.push_back(p.origin+glm::vec3(c*q.x+s*q.z,q.y,-s*q.x+c*q.z)+L::shellOrigin);
 }
 WalkController walk{L::lobbySpawn+glm::vec3(0,S::eyeHeight,0),49.f,45.f,{},L::pokerOrigins[1],L::permitsFeet};
 walk.roomSupport=S::support;walk.chairs=chairs;walk.grandStations=true;walk.crapsPreview=true;
 const auto valid=[&](glm::vec3 shell,float floor){
  const auto eye=glm::vec3(shell.x,floor+S::eyeHeight,shell.z)+L::shellOrigin;
  auto p=S::support(eye,eye);
  if(!p || std::abs(p->y-eye.y)>.015f || !walk.clearJukeboxes(*p) || ReserveCashier::blocksWalk(*p,.20f))return false;
  if(Slots::Cabinet::blocksAtFloor(*p,floor))return false;
  return floor>1.f || walk.clearGroundProps(*p);
 };
 constexpr int nx=490,nz=315;
 auto cell=[](glm::vec3 p){const int x=int(std::floor((p.x+49.f)*5)),z=int(std::floor((p.z+45.f)*5));return x<0||x>=nx||z<0||z>=nz?-1:x+nx*z;};
 auto world=[](int q){return glm::vec3{-48.9f+.2f*float(q%nx),0,-44.9f+.2f*float(q/nx)};};
 auto bfs=[&](glm::vec3 start,float floor){
  std::vector<int> d(nx*nz,-1);std::queue<int> q;int first=cell(start);
  assert(first>=0&&valid(world(first),floor));d[first]=0;q.push(first);
  while(!q.empty()){const auto a=q.front();q.pop();for(int delta:{-1,1,-nx,nx}){
   if((delta==-1&&a%nx==0)||(delta==1&&a%nx==nx-1))continue;
   const auto b=a+delta;if(b<0||b>=int(d.size())||d[b]>=0||!valid(world(b),floor)||!valid((world(b)+world(a))*.5f,floor))continue;
   d[b]=d[a]+1;q.push(b);
  }}return d;
 };
 unsigned triangles=0;for(auto& m:D::mounts){triangles+=m.triangles;assert(m.depth+.002f<=D::maxProjection);}
 assert(triangles==6004);
 for(bool enabled:{false,true}){
  Slots::Cabinet::enabled=enabled;
  const auto ground=bfs(L::lobbySpawn-L::shellOrigin,0.f);
  const auto upper=bfs({-25.75f,0,-8.f},5.44f);
  for(auto& m:D::mounts){
   auto tangent=glm::cross(glm::vec3(0,1,0),m.normal);
   const auto foot=glm::vec3(m.shellPosition.x,m.floor,m.shellPosition.z);
   float nearest=1e6f;
   for(auto p:seats)if(std::abs(p.y-m.floor)<1.f){p-=foot+L::shellOrigin;nearest=std::min(nearest,std::hypot(p.x,p.z));}
    assert(nearest>(m.floor>1.f?1.5f:4.f));
   unsigned approach=0;int route=-1;float minReach=999.f;
   glm::vec3 front{},oblique{};float frontScore=1e9f,obliqueScore=1e9f;
   for(float lateral=-.5f*m.width-.3f;lateral<=.5f*m.width+.31f;lateral+=.05f){
    for(float depth=0;depth<=1.60f;depth+=.005f){
     auto p=foot+tangent*lateral+m.normal*depth;
     if(!valid(p,m.floor))continue;
     minReach=std::min(minReach,depth);
     if(depth<.8f||depth>1.5f)continue;
     const int q=cell(p);const auto& d=(m.floor>1?upper:ground);
     if(q>=0&&d[q]>=0){
       ++approach;if(route<0||d[q]<route)route=d[q];
       // Camera evidence uses the same actual controller-approved reachable
       // cells, not arbitrary positions in shell or furniture.
       const float f=lateral*lateral+(depth-1.50f)*(depth-1.50f);
       const float o=(lateral-.45f)*(lateral-.45f)+(depth-1.35f)*(depth-1.35f);
       if(f<frontScore){frontScore=f;front=p;}
       if(o<obliqueScore){obliqueScore=o;oblique=p;}
     }
    }
   }
    assert(approach>20&&route>=0&&frontScore<1e9f&&obliqueScore<1e9f);
   // No new avatar obstruction: enough horizontal clearance for normal
   // controller, OR mounted above the full standing+jump envelope.
   const float horizontal=minReach-.20f-m.depth;
   const float vertical=m.shellPosition.y-m.floor-PlayerColliderDebug::standingGuide-JumpController::apexHeight;
   assert(horizontal>.009f || vertical>.12f);
   if(enabled)std::cout<<"VIEW "<<m.label<<"|"<<front.x<<","<<front.y+S::eyeHeight<<","<<front.z<<"|"
                 <<oblique.x<<","<<oblique.y+S::eyeHeight<<","<<oblique.z<<"\n";
   std::cout<<m.label<<" slots "<<enabled<<" nearest chair "<<nearest<<" m, closest valid eye to mount "<<minReach<<" m, "<<approach<<" reachable approach samples, route "<<route*.2f<<" m; clearance H "<<horizontal<<" / V "<<vertical<<" m\n";
  }
 }
 Slots::Cabinet::enabled=false;
 std::cout<<"Decor 21 render-only mounts, both slot modes, ground/upper source approach route and chair separation PASS\n";
}
