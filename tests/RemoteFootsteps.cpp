#include "RemoteFootsteps.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;
using namespace std::chrono_literals;
int main(){
    RemoteFootsteps steps;
    const auto begin=std::chrono::steady_clock::time_point{};
    const auto step=[&](float x,int time,bool walking=true,bool sprint=false,
                        Net::PoseScene scene=Net::PoseScene::Interior,unsigned peer=1,float range=2.f){
        Net::Pose p{};p.active=true;p.x=x;p.scene=scene;
        return steps.observe(peer,p,range,begin+std::chrono::milliseconds(time),walking,sprint);
    };
    assert(step(0,0).clip.empty());
    assert(step(.30f,100).clip.empty());
    assert(step(.30f,150).clip.empty());
    assert(step(.65f,200).clip=="step-1");
    assert(step(.65f,250).clip.empty());
    assert(step(1.30f,300).clip=="step-2");
    assert(step(2.00f,350,false).clip.empty()); // idle / sitting / airborne
    assert(step(3.00f,400).clip.empty()); // resume baseline
    assert(step(8.00f,450).clip.empty()); // teleport
    assert(step(8.70f,900).clip.empty()); // stale stream
    assert(step(9.40f,950,true,false,Net::PoseScene::Exterior).clip.empty());
    assert(step(10.1f,1000,true,false,Net::PoseScene::Exterior,1,12.f).clip.empty());
    assert(step(10.8f,1050,true,false,Net::PoseScene::Exterior,2).clip.empty()); // different peer baseline
    steps.reset();
    assert(step(0,1100,true,true).clip.empty());
    assert(step(.70f,1150,true,true).clip.empty());
    const auto near=step(.90f,1200,true,true);
    assert(near.clip=="step-1" && near.gain==footstepGain);
    assert(remoteFootstepGain(6.f)<near.gain && remoteFootstepGain(10.f)==0.f);
    std::cout<<"Remote footsteps: duplicates, independent peers, idle/seat/jump, teleport, stale/scene change and attenuation verified.\n";
}
