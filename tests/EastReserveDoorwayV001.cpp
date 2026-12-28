#include "../src/CasinoInteriorStairs.h"
#include "../src/WalkController.h"
#include "../src/CasinoArrival.h"
#include <cassert>
#include <deque>
#include <iostream>
#include <vector>

using namespace Poker3D;
namespace JS=JukeboxStations;
namespace GS=GrandStations;
namespace IV=CasinoInteriorStairs;
using Layout=CasinoGameplayLayout;
constexpr float cell=.25f, minx=-45.f, minz=-34.f;
constexpr int cols=397, rows=237;
struct Grid {
    std::vector<unsigned char> connected=std::vector<unsigned char>(cols*rows);
    std::vector<int> parent=std::vector<int>(cols*rows,-1);
    int index(glm::vec3 a) const {
        const int x=int(std::lround((a.x-minx)/cell)),z=int(std::lround((a.z-minz)/cell));
        return x>=0&&x<cols&&z>=0&&z<rows?z*cols+x:-1;
    }
    glm::vec3 eye(int i,float y) const {return {minx+cell*float(i%cols),y,minz+cell*float(i/cols)};}
    bool reaches(glm::vec3 p) const {
        for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x) {
            const auto idx=index(p+glm::vec3(cell*x,0,cell*z));
            if(idx>=0 && connected[idx]==1) return true;
        }
        return false;
    }
};
Grid flood(WalkController base,glm::vec3 start) {
    Grid result;std::deque<int> work;
    const auto idx=result.index(start);
    if(idx>=0){result.connected[idx]=1;work.push_back(idx);}
    const float y=start.y;
    while(!work.empty()){
        const auto i=work.front();work.pop_front();
        const auto p=result.eye(i,y);
        for(const auto d:{glm::vec3{cell,0,0},glm::vec3{-cell,0,0},
                          glm::vec3{0,0,cell},glm::vec3{0,0,-cell}}) {
            const auto j=result.index(p+d);
            if(j<0||result.connected[j]==1)continue;
            auto walk=base;walk.eye=p;
            if(walk.supportedStep(p+.5f*d) && walk.supportedStep(p+d) &&
               std::abs(walk.eye.y-y)<.08f){result.connected[j]=1;result.parent[j]=i;work.push_back(j);}
        }
    }
    return result;
}
Net::Pose root(glm::vec3 p){Net::Pose q{};q.x=p.x;q.y=p.y-IV::eyeHeight;q.z=p.z;q.scene=Net::PoseScene::Interior;q.motion=1;q.active=true;return q;}
int main(){
    WalkController w{};w.grandStations=true;w.roomSupport=IV::support;
    w.secondTable=Layout::pokerOrigins[1];Slots::Cabinet::enabled=true;w.pinballPreview=true;w.bubblePreview=true;w.crapsPreview=true;
    const auto from=[](float x,float z){return Layout::shellOrigin+glm::vec3(x,5.44f+IV::eyeHeight,z);};
    const auto left=flood(w,from(-8.55f,8.5f)),right=flood(w,from(8.55f,8.5f));
    unsigned points=0,walks=0;
    for(auto x:{38.35f,38.55f,38.7f,38.9f,39.1f})for(int sign:{-1,1}) {
       auto prev=from(x,-6.1f+.8f*sign);w.eye=prev;assert(w.supportedStep(prev));
       for(int k=1;k<=160;++k){auto eye=from(x,-6.1f+(.8f-.01f*k)*sign);assert(w.supportedStep(eye));assert(CasinoArrival::admitPose(1,root(prev),root(w.eye)));prev=w.eye;++points;}
       w.eye=from(x,-6.1f+.8f*sign);w.velocity={};auto target=from(x,-6.1f-.8f*sign);
       for(unsigned i=0;i<300&&glm::distance(w.eye,target)>.012f;++i){auto old=w.eye;auto d=target-old;const float len=glm::length(d);w.step(1.f/60.f,glm::degrees(std::atan2(d.z,d.x)),1.f,0.f,std::min(1.8f,60.f*len));assert(glm::distance(w.eye,old)>1.e-5f);assert(CasinoArrival::admitPose(1,root(old),root(w.eye)));++walks;}
       assert(glm::distance(w.eye,target)<.025f);
    }
    unsigned hostRoute=0;for(auto& f:{left,right})for(auto p:{from(38.7f,-5.4f),from(38.7f,-6.4f),from(46.4f,-9.9f),from(44.7f,-9.9f)}){
        assert(f.reaches(p));int best=-1;float gap=.5f;for(int x=-1;x<=1;++x)for(int z=-1;z<=1;++z){int i=f.index(p+glm::vec3(cell*x,0,cell*z));if(i<0||!f.connected[i])continue;float g=glm::distance(f.eye(i,p.y),p);if(g<gap){best=i;gap=g;}}assert(best>=0);auto previous=p;while(best>=0){auto next=f.eye(best,p.y);assert(CasinoArrival::admitPose(1,root(next),root(previous)));previous=next;best=f.parent[best];++hostRoute;}}
    for(auto p:{from(37.70f,-6.10f),from(39.65f,-6.10f),from(40.5f,-6.10f),from(0.f,0.f)}) {w.eye=p;assert(!w.supportedStep(p));assert(!IV::advertisedGround(p-glm::vec3(0,IV::eyeHeight,0),1,0));}
    std::cout<<"East doorway across restored 1.4 m actual aperture "<<points<<" local+host crossing .01m samples, "<<walks<<" actual 60Hz movement steps; "<<hostRoute<<" host-approved source route points from BOTH stairs to front of future Reserve prize site. Adjacent walls and atrium remain blocked. PASS\n";
}
