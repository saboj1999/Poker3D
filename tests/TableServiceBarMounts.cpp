#include "TableServiceVisuals.h"
#include "CasinoBarLayout.h"
#include "CasinoGameplayLayout.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Poker3D;
int main(){
 constexpr const auto& p=TableService::visuals;
 static_assert(p.size()==4);
 constexpr glm::vec3 expected[]{{-1.25f,1.2035f,-37.35f},{-1.33f,1.224f,-37.35f},{-.75f,1.2035f,-37.35f}};
 for(unsigned i=0;i<3;++i){
   assert(glm::distance(p[i].shell,expected[i])<.00001f);
   const auto actual=CasinoGameplayLayout::shellOrigin+p[i].shell;
   assert(std::abs(actual.z+29.35f)<.00001f);
   assert(p[i].yaw==0.f);
 }
 assert(std::abs(p[0].shell.y-1.203f-.0005f)<.00001f);
 assert(std::abs(p[1].shell.y-p[0].shell.y-.0205f)<.00001f);
 assert(p[3].shell==glm::vec3(-35.88f,6.6405f,-11.20f)&&p[3].yaw==1.57079632679f);
 assert(std::string_view(p[3].model)==TableService::reserveCoaster);
 std::cout<<"Table service: three main props follow B+ counter root once, exact 0.5mm contact lifts, Reserve comparator unchanged PASS\n";
}
