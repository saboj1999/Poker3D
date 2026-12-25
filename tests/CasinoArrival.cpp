#include "../src/CasinoArrival.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace Poker3D;
 using namespace Net;
 using namespace CasinoArrival;
 const auto make=[](glm::vec3 p,PoseScene scene){
    Pose q; q.x=p.x;q.y=p.y;q.z=p.z;q.active=true;q.scene=scene; return q;
 };
 for(unsigned i=0;i<capacity;++i){
    const auto p=spawnFeet(i);
    assert(std::isfinite(p.y) && p.z>=22.f && Entrance::walkable(Entrance::Scene::Exterior,p,Entrance::authoredExterior));
    auto pose=make(p,PoseScene::Exterior),out=Pose{};
    assert(decodePose(encodePose(pose),out) && admitPose(i,{},out) && renderPosition(out).z>Door::outsideOrigin.z);
    for(unsigned j=0;j<i;++j) assert(!closeEnough(p,spawnFeet(j),.65f));
    auto shifted=pose;
    shifted.z+=Door::outsideOrigin.z; assert(!decodePose(encodePose(shifted),out));
    auto seated=pose; seated.motion=seatedPoseMotion; assert(!valid(seated));
 }
 const auto lobby=make(CasinoGameplayLayout::lobbySpawn,PoseScene::Interior);
 assert(valid(lobby) && !admitPose(1,{},lobby));
 assert(!admitPose(1,make(spawnFeet(1),PoseScene::Exterior),lobby));
 auto near=Door::outsideReturn; near.y=Entrance::exteriorGround(near);
 const auto porch=make(near,PoseScene::Exterior);
 assert(admitPose(1,porch,lobby) && admitPose(1,lobby,porch));
 auto encoded=encodePose(porch); encoded[3]='\x0e'; Pose rejected;
 assert(otherProtocol(encoded) && !decodePose(encoded,rejected));
 auto room=Room{}; room[0]=lobby; room[1]=porch; Room received;
 assert(decodeRoom(encodeRoom(room),received) && received[0].scene==PoseScene::Interior &&
        received[1].scene==PoseScene::Exterior && !received[2].active);
 assert(titleDirection.z<0.f && titleEye.z>Door::outsideOrigin.z && titleEye.z<Door::outsideOrigin.z+26.f);
 std::cout<<"PASS: four safe plaza arrivals, scene-bounded codec and transitions, title camera facing casino, old protocol rejected.\n";
}
