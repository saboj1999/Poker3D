#include "CrapsStandLayout.h"
#include "CasinoInteriorStairs.h"
#include "WalkController.h"
#include <cassert>
#include <iostream>
namespace S=Poker3D::CrapsStandLayout;
namespace P=Poker3D::CrapsPreview;
namespace I=Poker3D::CasinoInteriorStairs;
using L=Poker3D::CasinoGameplayLayout;
int main(){
 Poker3D::WalkController walk{L::lobbySpawn+glm::vec3(0,I::eyeHeight,0),49,45,{},L::pokerOrigins[1],L::permitsFeet};
 walk.roomSupport=I::support;walk.grandStations=true;walk.crapsPreview=true;
 unsigned samples=0;
 for(unsigned id=0;id<S::standCount;++id){
  const auto center=P::origin+P::stands[id];const float direction=P::stands[id].z>0?1.f:-1.f;
  assert(S::near(true,id,center)&&!S::near(false,id,center));
  assert(!S::near(true,id,center+glm::vec3(0,5.44f,0)));
  assert(!S::near(true,id,center+glm::vec3(0,0,-.2f*direction)));
  assert(!S::near(true,4,center));
  for(int x=-11;x<=11;++x)for(int z=0;z<=49;++z){
   const auto feet=center+glm::vec3(.01f*x,0,.01f*z*direction);
   assert(S::near(true,id,feet));
   const auto eye=feet+glm::vec3(0,I::eyeHeight,0);
   const auto support=I::support(eye,eye);
   assert(support&&std::abs(support->y-I::eyeHeight)<.02f&&walk.clearGroundProps(feet));
   for(unsigned other=0;other<S::standCount;++other)if(other!=id)assert(!S::near(true,other,feet));
   for(const auto& b:P::bodies){
    const auto d=glm::abs(feet-b.center)-b.half;
    assert(glm::length(glm::max(glm::vec2(d.x,d.z),glm::vec2(0)))>=.20f);
   }
   ++samples;
  }
 }
 const auto dealer=P::origin+P::stands[4];for(unsigned id=0;id<S::standCount;++id)assert(!S::near(true,id,dealer));
 std::cout<<"Craps four exact independent ground standing approaches: "<<samples<<" current support/controller/collision samples PASS, dealer excluded\n";
}
