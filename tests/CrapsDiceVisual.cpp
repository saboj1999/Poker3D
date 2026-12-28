#include "CrapsDiceVisual.h"
#include <cassert>
#include <set>
#include <iostream>
int main(){
 using namespace Poker3D::CrapsDiceVisual;
 for(unsigned t=1;t<=6;++t){
  const auto f=faces(t);assert(f[2]==t);
  const std::set<unsigned> distinct(f.begin(),f.end());assert(distinct.size()==6&&*distinct.begin()==1&&*distinct.rbegin()==6);
  for(unsigned i=0;i<6;i+=2)assert(f[i]+f[i+1]==7);
  for(const auto number:f){const auto p=face(number);assert(p.count==number);std::set<std::pair<int,int>> seen;
   for(unsigned j=0;j<p.count;++j){assert(seen.emplace(p.pips[j].x,p.pips[j].z).second);
    assert(pipGap*std::abs(p.pips[j].x)+pipRadius<half&&pipGap*std::abs(p.pips[j].z)+pipRadius<half);}
  }
 }
 assert(face(0).count==0&&faces(7)==(std::array<unsigned,6>{}));
 std::cout<<"Dice geometry PASS: 6 top orientations, all 36 face witnesses, distinct in-bounds pips and opposite sums\n";
}
