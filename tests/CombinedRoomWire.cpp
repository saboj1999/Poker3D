#include "AvatarPreview.h"
#include "PokerPhase2.h"
#include <chrono>
#include <cstdlib>
#include <iostream>

using namespace Poker3D;
using namespace Poker3D::Net;
static void check(bool b,const char* msg){if(!b){std::cerr<<msg<<'\n';std::exit(1);}}
int main() {
    Pose intent{.4f,0.f,-.2f,0.f,0.f,seatedPoseMotion,true};
    intent.gaze=SeatedGaze{.6f,-.3f}.encode();
    intent.equipped=EquippedVisual::RubberDuck;
    check(static_cast<unsigned char>(magic[3])==0x0d && poseBytes==25,"missing combined protocol version/size");
    auto movement=encodePose(intent);
    check(movement.size()==5+poseBytes,"guest intent carries unintended equipment or misses gaze");
    Pose received;
    check(decodePose(movement,received)&&received.gaze.yaw==intent.gaze.yaw&&received.gaze.pitch==intent.gaze.pitch&&
          received.equipped==EquippedVisual::Empty,"host accepted guest-owned equipment or lost head gaze");
    Room authority{};
    authority[1]=received;
    refreshEquipped(authority,[](unsigned peer){return peer==1?EquippedVisual::TestCube:EquippedVisual::RubberDuck;});
    const auto snapshot=encodeRoom(authority);
    check(snapshot.size()==5+capacity*(poseBytes+1),"public frame needs gaze and host equipment");
    Room view{};
    check(decodeRoom(snapshot,view)&&view[1].gaze.yaw==intent.gaze.yaw&&view[1].gaze.pitch==intent.gaze.pitch&&
          remoteEquipped(&view,1,0)==EquippedVisual::TestCube&&remoteEquipped(&view,1,1)==EquippedVisual::Empty&&
          remoteEquipped(&view,2,0)==EquippedVisual::Empty,"observer lost public features or saw local/inactive duplicate");
    auto old=movement;old[3]='\x0c';check(!decodePose(old,received)&&otherProtocol(old),"old protocol accepted");
    auto invalid=snapshot;invalid[5+poseBytes]=1;
    check(!decodeRoom(invalid,authority),"inactive peer accepted held visual");

    Phase2::HostTable table;
    const auto zero=Phase2::HostTable::Clock::time_point{};
    table.sync({true,true,true,false},{-1,0,1,-1});
    check(!table.updateAutoStart(zero,4821),"dealt before countdown");
    auto poker=Phase2::encodeSnapshot(table.snapshot(1));
    Phase2::Snapshot peer{};
    check(poker.size()==114&&Phase2::decodeSnapshot(poker,peer)&&peer.countdownSeconds==15&&
          Phase2::countdownNotice(peer)=="Poker starts in 15 seconds"&&!decodeRoom(poker,authority),
          "poker countdown collided with room pose/equipment packet");
    const auto wallet=table.cashierState(1);
    const auto privatePacket=CashierWire::encodeState(*wallet);
    check(CashierWire::decodeState(privatePacket)==wallet&&!Phase2::decodeSnapshot(privatePacket,peer)&&
          !decodeRoom(privatePacket,authority),"existing private wallet packet collided with combined frames");

    // Actual merged renderer's per-avatar socket, using mocked render objects.
    Caldera::Engine::Engine e;
    AvatarPreview unturned(e,1,2,true),turned(e,1,2,true),noGaze(e,1,2,true);
    const glm::vec3 anchor{view[1].x,view[1].y,view[1].z};
    auto rotated=view, neutral=view;
    constexpr float yaw=1.57079632679f;
    rotated[1].yaw=yaw; neutral[1].gaze={};
    for(auto* p:{&unturned,&turned,&noGaze}) p->setItemHeld(1,true);
    for(int i=0;i<30;++i) {
        unturned.advance(1.f/60.f,false,{},0.f,Motion::Idle,0.f,0.f,0,&view);
        turned.advance(1.f/60.f,false,{},0.f,Motion::Idle,0.f,0.f,0,&rotated);
        noGaze.advance(1.f/60.f,false,{},0.f,Motion::Idle,0.f,0.f,0,&neutral);
    }
    const auto a=unturned.heldItemSocket(1),b=turned.heldItemSocket(1),n=noGaze.heldItemSocket(1);
    const auto rotation=glm::rotate(glm::mat4(1.f),yaw,{0.f,1.f,0.f});
    for(int axis=0;axis<3;++axis)
        check(glm::distance(glm::vec3(b[axis]),glm::vec3(rotation*a[axis]))<.001f,"remote palm did not rotate");
    check(glm::distance(glm::vec3(b[3])-anchor,glm::vec3(rotation*glm::vec4(glm::vec3(a[3])-anchor,0.f)))<.001f,
          "remote held grip position not rotated with torso");
    for(int axis=0;axis<4;++axis)
        check(glm::distance(a[axis],n[axis])<.001f,"head-only gaze leaked into held socket");
    std::cout<<"Integrated 0b room wire: client gaze, host-only remote equipment, wallet isolation, independent poker countdown frame and rotating remote palm PASS\n";
}
