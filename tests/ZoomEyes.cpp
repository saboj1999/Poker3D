#include "../src/HoldZoom.h"
#include "../src/PokerWire.h"
#include "../src/ZoomEyes.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

using namespace Poker3D;
namespace N=Poker3D::Net;
static bool near(float a,float b,float tolerance=.001f) {return std::abs(a-b)<tolerance;}
int main() {
    constexpr float ordinary=90.f;
    HoldZoom input;
    const auto zoom=[&](bool allowed,bool held) {
        return HoldZoom::intensity(input.update(allowed,held,ordinary),ordinary);
    };
    assert(zoom(true,false)==0.f);
    const float medium=zoom(true,true);
    assert(medium>.5f && medium<.6f);
    input.scroll(true,1);
    const float stronger=zoom(true,true);
    assert(stronger>medium);
    input.scroll(true,1);
    const float strongerAgain=zoom(true,true);
    assert(strongerAgain>stronger);
    input.scroll(true,-2);
    assert(near(zoom(true,true),medium));
    input.scroll(true,-1000);
    const float weakest=zoom(true,true);
    assert(weakest>0.f && weakest<medium);
    input.scroll(true,1000);
    const float strongest=zoom(true,true);
    assert(near(strongest,1.f) && near(zoom(true,true),strongest));
    assert(HoldZoom::intensity(std::numeric_limits<float>::quiet_NaN(),ordinary)==0);

    N::Pose intent{.4f,0.f,-.2f,.5f,0.f,N::seatedPoseMotion,true,{35,13}};
    intent.eyeZoom=N::packEyeZoom(strongerAgain);
    intent.equipped=N::EquippedVisual::RubberDuck; // not guest-owned
    assert(N::packEyeZoom(weakest)<N::packEyeZoom(medium) &&
           N::packEyeZoom(medium)<N::packEyeZoom(strongerAgain) && N::packEyeZoom(strongest)==100);
    assert(N::packEyeZoom(-1.f)==0 && N::packEyeZoom(2.f)==100);
    const auto payload=N::encodePose(intent);
    assert(payload.size()==5+N::poseBytes && N::poseBytes==26);
    N::Pose decoded;
    assert(N::decodePose(payload,decoded) && decoded.eyeZoom==intent.eyeZoom && decoded.yaw==.5f &&
           decoded.gaze.yaw==35 && decoded.equipped==N::EquippedVisual::Empty);
    auto bad=payload; bad[bad.size()-2]=char(101);
    assert(!N::decodePose(bad,decoded));
    auto old=payload; old[3]='\x0c'; old[old.size()-2]=char(1);
    assert(!N::decodePose(old,decoded) && N::otherProtocol(old));
    N::Room host{}; host[1]=decoded; // authenticated transport assigns the slot
    N::refreshEquipped(host,[](unsigned){return N::EquippedVisual::TestCube;});
    const auto packet=N::encodeRoom(host);
    N::Room received{};
    assert(N::decodeRoom(packet,received) && received[1].eyeZoom==intent.eyeZoom && !received[2].eyeZoom);
    auto inactive=packet; inactive[5+N::poseBytes-2]=char(1);
    assert(!N::decodeRoom(inactive,received));

    const auto head=glm::rotate(glm::translate(glm::mat4(1.f),{2.f,1.f,-3.f}),.7f,{0.f,1.f,0.f});
    const glm::vec3 left(-.072f,1.464f,.127f),right(.072f,1.464f,.127f);
    const auto leftBase=glm::translate(head,left),rightBase=glm::translate(head,right);
    ZoomEyes hostEyes,guestEyes;
    hostEyes.step(.016f,strongerAgain);
    guestEyes.step(.016f,N::unpackEyeZoom(received[1].eyeZoom));
    assert(hostEyes.amount()>0 && hostEyes.amount()<strongerAgain && near(hostEyes.amount(),guestEyes.amount(),.006f));
    for(int i=0;i<40;++i) {hostEyes.step(.016f,strongerAgain);guestEyes.step(.016f,N::unpackEyeZoom(received[1].eyeZoom));}
    auto l=guestEyes.atSocket(head,left),r=guestEyes.atSocket(head,right);
    assert(l[3]==leftBase[3] && r[3]==rightBase[3]);
    assert(near(glm::length(glm::vec3(l[0])),1.f+.14f*guestEyes.amount()));
    assert(near(glm::length(glm::vec3(l[1])),1.f+.42f*guestEyes.amount()));
    const float vertical=glm::length(glm::vec3(l[1]));
    guestEyes.step(.016f,weakest);
    assert(guestEyes.amount()>weakest && glm::length(glm::vec3(guestEyes.atSocket(head,left)[1]))<vertical);

    assert(zoom(false,true)==0.f && zoom(true,true)==0.f); // modal/focus denial awaits release
    assert(zoom(true,false)==0.f && near(zoom(true,true),medium));
    assert(zoom(true,false)==0.f); // release is exactly zero
    intent.eyeZoom=N::packEyeZoom(zoom(false,true));
    assert(N::decodePose(N::encodePose(intent),host[1]));
    assert(N::decodeRoom(N::encodeRoom(host),received) && !received[1].eyeZoom);
    const float before=guestEyes.amount();
    guestEyes.step(.016f,N::unpackEyeZoom(received[1].eyeZoom));
    assert(guestEyes.amount()>0.f && guestEyes.amount()<before);
    for(int i=0;i<40;++i) guestEyes.step(.016f,0.f);
    assert(guestEyes.atSocket(head,left)==leftBase && guestEyes.atSocket(head,right)==rightBase);
    host[1]={};
    assert(N::decodeRoom(N::encodeRoom(host),received) && !received[1].active && !received[1].eyeZoom);
    std::cout<<"PASS: wheel monotonicity/clamps, eased eye-only scale, exact release/re-arm, quantized scene-tagged metadata, invalid/old and inactive flags rejected\n";
}
