#include "CasinoInteriorStairs.h"
#include "ReserveCashier.h"
#include <cassert>
#include <iostream>
#include <string_view>
int main(){
 using namespace Poker3D;
 namespace R=ReserveCashier;
 assert(R::origin==glm::vec3(-43.28f,5.44f,-14.f));
 assert(R::min==R::origin+glm::vec3(-1.080f,0.f,-1.615f));
 assert(R::max==R::origin+glm::vec3(1.105f,2.630f,1.600f));
 assert(std::string_view(R::model).find("combined-v009")!=std::string_view::npos);
 assert(std::string_view(R::doorModel).find("reserve-staff-door")!=std::string_view::npos);
 assert(R::doorOrigin==glm::vec3(-43.015f,5.44f,-15.590f));
 assert(std::abs(R::doorYaw-1.57079632679f)<1.e-6f);
 // Exact raw vertex-transformed axis bounds of closed staff leaf, outward
 // rounded to 1mm. All contained in existing closed public-player guard.
 const glm::vec3 low{-43.870f,5.439f,-15.596f},high{-43.010f,7.723f,-15.457f};
 assert(low.x>R::min.x&&low.z>R::min.z&&high.x<R::max.x&&high.z<R::max.z);
 unsigned walk=0,guarded=0;
 for(float x=-44.8f;x<-41.8f;x+=.01f)for(float z=-16.3f;z<-12.f;z+=.01f){
  glm::vec3 p{x,6.904f,z};
  if(!CasinoInteriorStairs::support(p,p))continue;
  if(R::blocksWalk(p,.20f)){++guarded;continue;}
  ++walk;
  float dx=std::max({low.x-x,x-high.x,0.f}),dz=std::max({low.z-z,z-high.z,0.f});
  assert(dx*dx+dz*dz>=.20f*.20f);
 }
 assert(walk>0&&guarded>0);
 std::cout<<"Reserve cashier closed leaf within unchanged guard; "<<walk<<" valid exterior controller centers clear, "<<guarded<<" guarded points unchanged. PASS\n";
}
