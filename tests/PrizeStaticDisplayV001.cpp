#include "../src/PrizeStaticDisplayV001.h"
#include "../src/GrandStations.h"
#include "../src/CasinoGameplayLayout.h"
#include "../src/CasinoArchitecturalDecor.h"
#include "../src/CasinoCampaignAdsV007.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
int main(int argc,char** argv){
 namespace Q=ServiceQueues;namespace P=PrizeStaticDisplayV001;
 assert(P::mounts.size()==3 && P::required.size()==56);assert(P::mounts[0].position==Q::prize.origin&&P::mounts[0].yaw==Q::prize.yaw);
 // The two separate wall panels are 1.456 x1.0185 x.025m, rear at wall
 // plane +3mm, with no protrusion in front of cage/queue paths.
 for(unsigned i=1;i<3;++i){const auto local=Q::prize.local(P::mounts[i].position);assert(local.x-.728f>Q::prizeHalfWidth+.59f);assert(local.z< Q::prizeRear);assert(P::mounts[i].yaw==Q::prize.yaw);
   for(float x:{-.728f,0.f,.728f})for(float z:{-.0125f,.0125f}){auto q=Q::prize.at(local.z+z,0,local.x+x);assert(!Q::blocksQueue(Q::queues[1],q,q,.2f));}}
 assert(GrandStations::count(true)==2);
 for(unsigned i=0;i<2;++i){const auto eye=Q::prize.at(1.48f,1.464f,Q::prizeTellers[i]);assert(GrandStations::reachableStation(true,GrandStations::Prize,eye)==i);assert(GrandStations::aim(true,GrandStations::Prize,eye,-Q::prize.normal,eye)==i);}
 if(argc>1){std::filesystem::current_path(argv[1]);assert(P::filesPresent());}
 std::cout<<"Static props same facade; two panels behind front, queue clear, both stable teller IDs and front aim retained; 56 exact gate rows. PASS\n";
}
