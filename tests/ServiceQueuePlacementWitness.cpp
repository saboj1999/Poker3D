#include "../src/ServiceQueues.h"
#include <iostream>
#include <iomanip>
using namespace Poker3D::ServiceQueues;
int main(){std::cout<<std::setprecision(9);auto emit=[](const char* m,glm::vec3 p,float a){std::cout<<m<<','<<p.x<<','<<p.y<<','<<p.z<<','<<a<<'\n';};emit(mainReturn,Poker3D::ServiceQueues::main.origin,Poker3D::ServiceQueues::main.yaw);emit(prizeModel,prize.origin,prize.yaw);for(auto& q:queues){for(unsigned i=0;i<q.postCount;++i)emit(postModel,q.toWorld(q.posts[i]),0);for(unsigned i=0;i<q.railCount;++i)emit(ropeModel,q.midpoint(q.rails[i]),q.ropeYaw(q.rails[i]));for(unsigned i=0;i<q.rugCount;++i)emit(q.rug,q.rugPosition(i),q.frame.yaw);}}
