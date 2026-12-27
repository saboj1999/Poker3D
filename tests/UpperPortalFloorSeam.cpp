#include "../src/CasinoArrival.h"
#include "../src/WalkController.h"
#include <cassert>
#include <iostream>
using L=Poker3D::CasinoGameplayLayout;
namespace S=Poker3D::CasinoInteriorStairs;
namespace A=Poker3D::CasinoArrival;
using V=glm::vec2;
glm::vec3 eye(V p){return L::shellOrigin+glm::vec3(p.x,S::eyeHeight+5.44f,p.y);}
Poker3D::Net::Pose pose(glm::vec3 p){
    Poker3D::Net::Pose q; q.x=p.x;q.y=p.y-S::eyeHeight;q.z=p.z;q.active=true;
    q.scene=Poker3D::Net::PoseScene::Interior;q.motion=1;return q;
}
int main(){
    unsigned count=0,local=0;
    for(float sign:{-1.f,1.f})for(unsigned q=0;q<3;++q){
        const V center{sign*(15.48f+.4f*q),-18.08f+.72f*q};
        const V normal=glm::normalize(V{.72f,-sign*.4f});
        assert(std::abs(S::surfaceAt(center.x,center.y,S::deckRows,S::deckRuns)-5.44f)<.001f);
        for(int direction:{-1,1}){
            auto prev=eye(center-normal*(.34f*direction));
            for(unsigned i=1;i<=68;++i){
                auto next=eye(center+normal*(direction*(float(i)*.01f-.34f)));
                auto safe=S::support(prev,next);assert(safe&&std::abs(safe->y-next.y)<.001f);
                assert(A::admitPose(1,pose(prev),pose(*safe)));prev=*safe;++count;
            }
            Poker3D::WalkController walk{};walk.roomSupport=S::support;walk.roomNavigation=L::permitsFeet;walk.grandStations=true;
            walk.eye=eye(center-normal*(.34f*direction));const auto target=eye(center+normal*(.34f*direction));
            for(unsigned i=0;i<300;++i){
                V d{target.x-walk.eye.x,target.z-walk.eye.z};const float len=glm::length(d);
                if(len<.012f)break;
                const auto prev=walk.eye;
                walk.step(1.f/60.f,glm::degrees(std::atan2(d.y,d.x)),1.f,0.f,std::min(2.1f,60.f*len));
                assert(glm::distance(walk.eye,prev)>.0001f&&std::abs(walk.eye.y-prev.y)<.001f);
                assert(A::admitPose(1,pose(prev),pose(walk.eye)));++local;
                assert(i<299);
            }
        }
    }
    // Nearby inaccessible under-wall raster gaps and the open atrium remain blocked.
    for(V p: {V{32.52f,-14.80f},V{33.16f,-14.88f},V{33.88f,-14.96f},V{0,0}}){
        assert(S::surfaceAt(p.x,p.y,S::deckRows,S::deckRuns)==0.f);
        assert(!S::support(eye(p),eye(p)));assert(!S::advertisedGround(eye(p)-glm::vec3(0,S::eyeHeight,0),0,0));
    }
    std::cout<<count<<" shared local+host portal traversal samples, "<<local<<" actual 60Hz local controller steps accepted by host; wall-adjacent gaps and atrium rejected PASS\n";
}
