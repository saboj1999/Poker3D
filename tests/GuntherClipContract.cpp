#include "CatClipContract.h"
#include <iostream>
#include <stdexcept>
using namespace Poker3D;
int main() {
 unsigned valid=0, next=0;
 for(unsigned i=0;i<static_cast<unsigned>(CatMotion::Count);++i){
  const auto m=static_cast<CatMotion>(i);const auto c=catClip(m);
  if(c.first!=next)throw std::runtime_error("noncontiguous clip");
  next+=c.count;if(!c.count)continue;++valid;
  if(catFrameIndex(m,0)!=c.first||catFrameIndex(m,1)!=c.first+c.count-1||
     catFrameIndex(m,-1)!=c.first||catFrameIndex(m,2)!=c.first+c.count-1)
   throw std::runtime_error("clip sampling failed");
 }
 if(fullGuntherV059 ? valid!=35||next!=1596||catClip(CatMotion::Dance).count!=161 : valid!=28||next!=787)
  throw std::runtime_error("clip contract mismatch");
 std::cout<<(fullGuntherV059?"full1596":"baseline787")<<" slots="<<valid<<" frames="<<next<<" PASS\n";
}
