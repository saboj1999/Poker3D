#include "CasinoArrival.h"
#include "PokerSteam.h"
#include "RoomItemWire.h"
#include "WalkController.h"
#include <queue>
#include <vector>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::Net;
namespace A=CasinoArrival;
#define REQUIRE(expr) do{if(!(expr)){std::cerr<<"line "<<__LINE__<<": "<<#expr<<'\n';return 1;}}while(false)
int main(){
    HSteamNetConnection endpoint{};
    auto host=SteamRoom::hiddenCardHost(endpoint),guest=SteamRoom::hiddenCardClient(endpoint);
    REQUIRE(host && guest);
    host->setPoseAdmission([](unsigned slot,Pose old,Pose next){return A::admitPose(slot,old,next);});
    const auto at=[](glm::vec3 p,PoseScene scene) {
        Pose q; q.x=p.x;q.y=p.y;q.z=p.z;q.active=true;q.scene=scene;return q;
    };
    auto porch=A::Door::outsideReturn;porch.y=A::Entrance::exteriorGround(porch);
    const auto plaza=at(A::spawnFeet(1),PoseScene::Exterior);
    const auto source=at(porch,PoseScene::Exterior);
    const auto lobby=at(CasinoGameplayLayout::lobbySpawn,PoseScene::Interior);
    const auto hostPose=at(A::coordinates(lobby),PoseScene::Interior);
    const auto pump=[&](Pose own) {
        for(unsigned i=0;i<40;++i) {
            guest->tick(.05f,own);host->tick(.05f,hostPose);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    };
    pump(plaza);
    REQUIRE(host->peerReady(1) && guest->slot()==1 && host->poses()[1].scene==PoseScene::Exterior);
    REQUIRE(GuestPoseStream::sameRoot(host->poses()[1],plaza));
    const auto moved=at(A::coordinates(lobby)-glm::vec3(0,0,1.9f),PoseScene::Interior);
    // Dropped: no regular guest ticks at the porch or lobby. Only critical
    // checkpoints may bridge the real host admission gate on socket peers.
    REQUIRE(!A::admitPose(1,host->poses()[1],moved));
    guest->checkpointGuestPose(source);
    guest->checkpointGuestPose(lobby);
    pump(moved);
    REQUIRE(host->poses()[1].scene==PoseScene::Interior && GuestPoseStream::sameRoot(host->poses()[1],moved));
    REQUIRE(guest->poses()[1].scene==PoseScene::Interior && GuestPoseStream::sameRoot(guest->poses()[1],moved));
    const auto exit=at(EntrancePreview::interior.doorway.center+
        CasinoGameplayLayout::shellOrigin-glm::vec3(0,1.06f,.55f),PoseScene::Interior);
    guest->checkpointGuestPose(exit);
    guest->checkpointGuestPose(source);
    pump(plaza);
    REQUIRE(host->poses()[1].scene==PoseScene::Exterior && GuestPoseStream::sameRoot(host->poses()[1],plaza));
    REQUIRE(guest->poses()[1].scene==PoseScene::Exterior && GuestPoseStream::sameRoot(guest->poses()[1],plaza));
    // The actual host rebases a guest from another scene on respawn.
    // Old exterior checkpoints cannot displace the assigned bar spawn.
    const auto bar=at(glm::vec3(2.f,0.f,-23.8f),PoseScene::Interior);
    REQUIRE(host->hostRespawn(1,bar));
    guest->checkpointGuestPose(plaza);
    pump(plaza);
    REQUIRE(GuestPoseStream::sameRoot(host->poses()[1],bar));
    guest->checkpointGuestPose(bar);
    pump(bar);
    const auto stepped=at(A::coordinates(bar)+glm::vec3(.20f,0.f,0.f),PoseScene::Interior);
    REQUIRE(A::admitPose(1,bar,stepped));
    pump(stepped);
    REQUIRE(GuestPoseStream::sameRoot(host->poses()[1],stepped));
    REQUIRE(GuestPoseStream::sameRoot(guest->poses()[1],stepped));
    // Real local Steam sockets, with the movement controller advancing at 60 Hz
    // and its regular checkpoint path at 20 Hz. Begin on valid floor adjoining
    // the tested secondary stair; the lobby-to-west walk is out of this trace.
    namespace S=CasinoInteriorStairs;
    using L=CasinoGameplayLayout;
    WalkController walk{};
    walk.roomNavigation=L::permitsFeet;walk.roomSupport=S::support;walk.grandStations=true;
    const auto eyeAt=[](float x,float z,float y=0) {return L::shellOrigin+glm::vec3(x,y+S::eyeHeight,z);};
    const auto walking=[&](glm::vec3 eye) {
        auto target=at(eye-glm::vec3(0,S::eyeHeight,0),PoseScene::Interior);
        target.y=std::max(0.f,target.y);target.motion=1;return target;
    };
    walk.eye=eyeAt(-39.3f,-9.62f);pump(walking(walk.eye));
    REQUIRE(GuestPoseStream::sameRoot(host->poses()[1],walking(walk.eye)));
    unsigned steps=0;
    const std::array<glm::vec2,5> stairUp{{{-41.f,-9.62f},{-45.f,-9.62f},{-45.f,-12.08f},
                                            {-41.f,-12.08f},{-39.08f,-12.08f}}};
    for(auto wp:stairUp) {
        const auto target=eyeAt(wp.x,wp.y);
        const unsigned start=steps;
        while(steps-start<350u) {
            const glm::vec2 delta(target.x-walk.eye.x,target.z-walk.eye.z);
            const float d=glm::length(delta);
            if(d<.012f)break;
            const auto old=walk.eye;
            walk.step(1.f/60.f,glm::degrees(std::atan2(delta.y,delta.x)),1.f,0.f,std::min(2.1f,60.f*d));
            REQUIRE(glm::distance(old,walk.eye)>.0001f);
            guest->tick(1.f/60.f,walking(walk.eye));host->tick(1.f/60.f,hostPose);++steps;
            if(steps%3==0) std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        REQUIRE(steps-start<350u);
        pump(walking(walk.eye));
        REQUIRE(GuestPoseStream::sameRoot(host->poses()[1],walking(walk.eye)));
        REQUIRE(GuestPoseStream::sameRoot(guest->poses()[1],walking(walk.eye)));
    }
    REQUIRE(std::abs(walk.eye.y-S::eyeHeight-5.44f)<.012f);
    std::cout<<"Steam socket secondary stair PASS: "<<steps<<" 60Hz controller steps, 20Hz guest transport, host/replica at 5.44m.\n";

    // Reuse authoritative support to build a real West Reserve tight-corner
    // route. Reach its origin from the upper stair rather than resetting the
    // host baseline. One skipped ordinary endpoint is proved inadmissible;
    // only the ordered route samples allow the guest to finish.
    constexpr float grid=.1f,x0=-50.f,z0=-34.f;
    constexpr int width=271,depth=241;
    const auto node=[&](int i){return eyeAt(x0+grid*float(i%width),z0+grid*float(i/width),5.44f);};
    const auto cell=[&](float x,float z){return int(std::lround((z-z0)/grid))*width+int(std::lround((x-x0)/grid));};
    const auto route=[&](int from,int to) {
        std::vector<int> parent(width*depth,-1);std::queue<int> q;parent[from]=from;q.push(from);
        while(!q.empty()&&parent[to]<0) {
            const auto n=q.front();q.pop();
            for(int m:{n-1,n+1,n-width,n+width}) {
                if(m<0||m>=int(parent.size())||parent[m]>=0||(std::abs(n-m)==1&&m/width!=n/width))continue;
                auto p=S::support(node(n),node(m));
                if(!p||std::abs(p->y-node(m).y)>.002f) continue;
                parent[m]=n;q.push(m);
            }
        }
        std::vector<Pose> path;
        if(parent[to]<0) return path;
        for(int p=to;;p=parent[p]) {path.push_back(walking(node(p)));if(p==from)break;}
        std::reverse(path.begin(),path.end());return path;
    };
    const int start=cell(-39.6f,-23.f),goal=cell(-36.f,-23.f);
    const auto access=route(cell(walk.eye.x-L::shellOrigin.x,walk.eye.z-L::shellOrigin.z),start);
    const auto corners=route(start,goal);
    REQUIRE(!access.empty() && !corners.empty());
    const auto deliver=[&](const auto& path,size_t begin,size_t end) {
        for(size_t i=begin;i<end;++i) {
            guest->checkpointGuestPose(path[i]);host->tick(.05f,hostPose);guest->tick(0.f,path[i]);
            if(i%8==0) std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        pump(path[end-1]);
        return GuestPoseStream::sameRoot(host->poses()[1],path[end-1]) &&
               GuestPoseStream::sameRoot(guest->poses()[1],path[end-1]);
    };
    REQUIRE(deliver(access,0,access.size()));
    size_t corner=0;
    while(corner+1<corners.size() && A::admitPose(1,corners[corner],corners.back()))++corner;
    REQUIRE(corner+1<corners.size());
    REQUIRE(deliver(corners,0,corner+1));
    REQUIRE(!A::admitPose(1,host->poses()[1],corners.back()));
    REQUIRE(deliver(corners,corner+1,corners.size()));
    std::cout<<"Steam socket West Reserve corner PASS: unsupported endpoint skipped; "
             <<corners.size()-corner-1<<" ordered checkpoints, host and replica converge.\n";
    namespace Items=RoomItemWire;
    Items::Event revive{}, clap{}, decoded{};
    revive.stamp={1,1}; revive.item={42,1,Items::Kind::TestCube};
    revive.actor=1; revive.effect=Items::Effect::Respawn;
    revive.scene=PoseScene::Interior; revive.point={bar.x,bar.y,bar.z};
    clap.stamp={1,2}; clap.item={84,1,Items::Kind::BallLarge};
    clap.actor=1; clap.effect=Items::Effect::BallLand;
    clap.scene=PoseScene::Exterior; clap.point={plaza.x,plaza.y,plaza.z}; clap.hp=40;
    const auto reviveWire=Items::encodeEvent(revive), clapWire=Items::encodeEvent(clap);
    REQUIRE(reviveWire.size()+1==clapWire.size());
    REQUIRE(Items::decodeEvent(reviveWire,decoded) && decoded==revive);
    REQUIRE(Items::decodeEvent(clapWire,decoded) && decoded==clap);
    REQUIRE(!Items::decodeEvent(clapWire.substr(0,clapWire.size()-1),decoded));
    std::cout<<"Steam local socket PASS: authenticated first arrival, lost regular doorway samples, "
             <<"ordered entry/exit, a respawn fence, and matching authoritative guest snapshots.\n";
}
