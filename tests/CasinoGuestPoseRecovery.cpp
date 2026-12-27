#include "CasinoArrival.h"
#include "GuestPoseStream.h"
#include "WalkController.h"
#include <cassert>
#include <iostream>
#include <queue>
#include <vector>

namespace P=Poker3D;
namespace A=P::CasinoArrival;
namespace S=P::CasinoInteriorStairs;
using P::Net::Pose;
using P::Net::PoseScene;
Pose pose(glm::vec3 feet,PoseScene scene) {
    Pose p; p.x=feet.x;p.y=feet.y;p.z=feet.z;
    p.motion=1;p.active=true;p.scene=scene;return p;
}
struct Host {
    Pose kept{};
    std::int64_t last{};
    bool receive(std::int64_t seq,std::string_view bytes) {
        Pose next;
        if(!P::Net::decodePose(bytes,next))return false;
        return P::Net::acceptGuestPose(seq,next,last,kept,[](Pose a,Pose b){return A::admitPose(1,a,b);});
    }
};
int main() {
    using namespace P::Net;
    GuestPoseStream stream;
    Host host;
    const auto outside=pose(A::spawnFeet(1),PoseScene::Exterior);
    auto porch=A::Door::outsideReturn;porch.y=A::Entrance::exteriorGround(porch);
    const auto source=pose(porch,PoseScene::Exterior);
    const auto lobby=pose(P::CasinoGameplayLayout::lobbySpawn,PoseScene::Interior);
    assert(stream.needsCheckpoint(outside) && stream.enqueue(outside));
    assert(stream.flush([&](const auto& bytes){return host.receive(1,bytes);}));
    glm::vec3 eye=A::coordinates(lobby)+glm::vec3(0,S::eyeHeight,0);
    Pose arrived;
    for(unsigned i=0;i<300;++i) {
        const auto step=S::support(eye,eye+glm::vec3(0,0,-.02f));
        assert(step);eye=*step;
        if(lobby.z-eye.z>1.85f && std::abs(eye.y-S::eyeHeight)<.01f) {
            arrived=pose(eye-glm::vec3(0,S::eyeHeight,0),PoseScene::Interior);break;
        }
    }
    assert(arrived.active && stream.enqueue(source) && stream.enqueue(lobby));
    assert(!stream.flush([](const auto&){return false;}) && stream.pending()==2);
    // A later cosmetic snapshot arrives before the reliable door correction.
    // It cannot teleport the guest or retire the older authorized checkpoints.
    assert(!host.receive(4,encodePose(arrived)) && host.last==1);
    assert(stream.flush([&](const auto& bytes){return host.receive(host.last+1,bytes);}));
    assert(host.kept.scene==PoseScene::Interior &&
           host.receive(4,encodePose(arrived)) && !host.receive(2,encodePose(source)));
    const auto exit=pose(P::EntrancePreview::interior.doorway.center+
        P::CasinoGameplayLayout::shellOrigin-glm::vec3(0,1.06f,.55f),PoseScene::Interior);
    assert(stream.enqueue(exit) && stream.enqueue(source));
    assert(!host.receive(7,encodePose(outside)) && host.last==4);
    assert(stream.flush([&](const auto& bytes){return host.receive(host.last+1,bytes);}));
    assert(host.kept.scene==PoseScene::Exterior && host.receive(7,encodePose(outside)));

    // Build a route through the actual authored upper West Reserve. Search
    // for lost corner waypoints that make the unsupported old chord invalid.
    P::WalkController walk{};walk.grandStations=true;walk.roomSupport=S::support;
    constexpr glm::vec3 origin=P::CasinoGameplayLayout::shellOrigin;
    constexpr float h=.10f, x0=-50.f,z0=-34.f;
    constexpr int w=271,d=241;
    const auto node=[&](int i){
        return origin+glm::vec3(x0+h*float(i%w),S::eyeHeight+5.44f,z0+h*float(i/w));
    };
    const auto cell=[&](float x,float z){return int(std::lround((z-z0)/h))*w+int(std::lround((x-x0)/h));};
    const int start=cell(-39.6f,-23.f),goal=cell(-36.f,-23.f);
    std::vector<int> parent(w*d,-1);std::queue<int> pending;
    parent[start]=start;pending.push(start);
    while(!pending.empty() && parent[goal]<0) {
        const int n=pending.front();pending.pop();
        for(int m:{n-1,n+1,n-w,n+w}) {
            if(m<0 || m>=w*d || parent[m]>=0 || (std::abs(n-m)==1 && m/w!=n/w)) continue;
            walk.eye=node(n);
            if(!walk.supportedStep(node(m)) || std::abs(walk.eye.y-node(m).y)>.002f)continue;
            parent[m]=n;pending.push(m);
        }
    }
    assert(parent[goal]>=0);
    std::vector<Pose> route;
    for(auto p=goal;;p=parent[p]) {
        route.push_back(pose(node(p)-glm::vec3(0,S::eyeHeight,0),PoseScene::Interior));
        if(p==start) break;
    }
    std::reverse(route.begin(),route.end());
    unsigned blocked=0;
    for(size_t skip=2;skip<=40 && !blocked;++skip) for(size_t i=0;i+skip<route.size();++i) {
        Host guest{route[i],1};
        if(A::admitPose(1,guest.kept,route[i+skip]) ||
            A::admitPose(1,guest.kept,route.back())) continue;
        assert(A::closeEnough(A::coordinates(guest.kept),A::coordinates(route[i+skip]),4.f));
        assert(!guest.receive(1+static_cast<std::int64_t>(route.size()),encodePose(route.back())));
        assert(guest.last==1);
        GuestPoseStream backlog;
        for(size_t j=i+1;j<route.size();++j)
            assert(backlog.needsCheckpoint(route[j]) && backlog.enqueue(route[j]));
        const auto undelivered=backlog.pending();
        assert(!backlog.flush([](const auto&){return false;}) && backlog.pending()==undelivered);
        while(backlog.pending()) {
            unsigned attempts=0;
            backlog.flush([&](const auto& bytes){
                ++attempts;
                return guest.receive(guest.last+1,bytes);
            });
            assert(attempts>0 && attempts<=GuestPoseStream::burstLimit);
            assert(backlog.pending()<undelivered);
        }
        assert(GuestPoseStream::sameRoot(guest.kept,route.back()));
        ++blocked;break;
    }
    assert(blocked==1);

    GuestPoseStream stalled;
    auto sample=outside;
    for(size_t i=0;i<GuestPoseStream::backlogLimit;++i) {
        sample.yaw=.01f*float(i);
        assert(stalled.enqueue(sample));
    }
    sample.yaw=2.f;
    assert(!stalled.enqueue(sample) && stalled.pending()==GuestPoseStream::backlogLimit);
    std::cout<<"Guest motion PASS: inbound and outbound doorway checkpoints, ordered Reserve corner recovery, "
                "portal and wall rejection, stale and unadmitted sequence handling, retry ordering and bounded backlog.\n";
}
