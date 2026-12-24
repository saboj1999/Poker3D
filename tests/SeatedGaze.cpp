#include "SeatedGaze.h"
#include "PokerWire.h"
#include <iostream>
#include <stdexcept>

int main() {
    using namespace Poker3D;
    const auto need=[](bool ok,const char* reason) { if(!ok) throw std::runtime_error(reason); };
    try {
        const auto left=SeatedGaze::fromView(120.f,28.f,0.f);
        const auto right=SeatedGaze::fromView(45.f,-37.f,0.f);
        need(left.yaw<0 && left.pitch>0 && right.yaw>0 && right.pitch<0,"left/right/up/down");
        const auto upper=SeatedGaze::fromView(-5.f,89.f,0.f);
        const auto lower=SeatedGaze::fromView(185.f,-89.f,0.f);
        need(upper.yaw==SeatedGaze::maxYaw && upper.pitch==SeatedGaze::maxUp &&
             lower.yaw==-SeatedGaze::maxYaw && lower.pitch==-SeatedGaze::maxDown,"head rotation clamps");
        need(std::abs(SeatedGaze::fromView(-90.f,0,3.14f).yaw)<.003f,"seat wrap");
        for(auto look:{left,right,upper,lower}) {
            Net::Pose sent{1.f,0.f,0.f,0.f,.42f,Net::seatedPoseMotion,true,look.encode()}, received{};
            need(Net::decodePose(Net::encodePose(sent),received),"pose decodes");
            need(received.phase==sent.phase && received.yaw==sent.yaw,"unchanged clip phase and body direction");
            const auto remote=SeatedGaze::decode(received.gaze);
            need(std::abs(remote.yaw-look.yaw)<.005f && std::abs(remote.pitch-look.pitch)<.004f,"gaze accuracy");
            const auto parent=glm::translate(glm::mat4(1),{1,0,0});
            const glm::vec4 neck(0,1.292f,0,1),nose(0,1.292f,1,1);
            need(glm::length(remote.headOnly(parent)*neck-parent*neck)<.001f,"neck anchor moved");
            const auto direction=remote.headOnly(parent)*nose-parent*neck;
            need(direction.x*look.yaw>0.f && direction.y*look.pitch>0.f,"head turns correctly");
        }
        const auto neutral=SeatedGaze::decode({});
        need(neutral.yaw==0.f && neutral.pitch==0.f,"zero gaze is neutral");
        Net::Pose input{0,0,0,0,0,Net::seatedPoseMotion,true,{0,-128}}, output{};
        need(!Net::decodePose(Net::encodePose(input),output),"reserved byte rejected");
        input.motion=0; input.gaze={1,0};
        need(!Net::decodePose(Net::encodePose(input),output),"standing gaze rejected");
        std::cout<<"Seated gaze PASS: four directions, clamps, neck anchor, malformed rejection, real pose round-trip.\n";
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n';return 1; }
}
