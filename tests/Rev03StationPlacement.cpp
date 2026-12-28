#include "../src/CasinoInteriorStairs.h"
#include "../src/WalkController.h"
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
               std::abs(walk.eye.y-y)<.08f){result.connected[j]=1;work.push_back(j);}
        }
    }
    return result;
}
int main(){
    WalkController w{};w.grandStations=true;w.roomSupport=IV::support;w.pinballPreview=true;w.bubblePreview=true;w.crapsPreview=true;
    w.secondTable=Layout::pokerOrigins[1];
    const auto ground=flood(w,{Layout::lobbySpawn.x,IV::eyeHeight,Layout::lobbySpawn.z});
    const auto top=flood(w,Layout::shellOrigin+glm::vec3(-8.55f,ReservePlan::floor+IV::eyeHeight,8.5f));
    bool okay=true;const auto all=JS::layout(true);
    assert(all.size()==5 && JS::layout(false).size()==1);
    unsigned upstairs=0;
    for(unsigned i=0;i<all.size();++i) {
        if(all[i].prop.floorOrigin.y>0) ++upstairs;
        const auto& s=all[i];w.eye=s.prop.floorOrigin+glm::vec3(1.6f*std::sin(s.yaw),IV::eyeHeight,1.6f*std::cos(s.yaw));
        const auto origin=w.eye;
        const auto& routes=s.prop.floorOrigin.y>0?top:ground;
        const bool reachable=routes.reaches(origin);
        const bool target=JS::aim(all,origin,glm::normalize(s.prop.center()-origin),origin)==i;
        const bool floor=w.supportedStep(origin);
        const bool sameRoom=JS::sharesRoom(s,origin);
        unsigned sharing=0;
        for(const auto& other:all) if(JS::sharesRoom(other,origin)) ++sharing;
        const auto otherFloor=origin+glm::vec3(0.f,s.prop.floorOrigin.y>0?-ReservePlan::floor:ReservePlan::floor,0.f);
        const bool every=reachable&&target&&floor&&sameRoom&&sharing==1 && !JS::sharesRoom(s,otherFloor);
        for(const auto& other:all) if(&other!=&s) assert(!JS::sharesRoom(s,other.prop.floorOrigin+glm::vec3(0.f,IV::eyeHeight,0.f)));
        okay&=every;
        const auto p=origin-Layout::shellOrigin;
        std::cout<<s.name<<": "<<(every?"PASS":"FAIL")<<" approach ("<<p.x<<","<<p.y<<","<<p.z
                 <<") floor="<<floor<<" connected="<<reachable<<" aim="<<target<<" room="<<sameRoom<<" audibleAreas="<<sharing<<'\n';
    }
    assert(upstairs==2);
    for(auto kind:{GS::Cashier,GS::Prize})for(unsigned i=0;i<2;++i){
        const auto p=GS::approach(true,kind,i,kind==GS::Prize?1.48f:1.8f);
        const auto fromBack=GS::approach(true,kind,i,-1.4f);
        const auto to=GS::bounds(true,kind,i).center;
        w.eye=p;
        const bool both=ground.reaches(p)&&w.supportedStep(p)&&
            GS::aim(true,kind,p,glm::normalize(to-p),p)==i&&
            !GS::aim(true,kind,fromBack,glm::normalize(to-fromBack),fromBack);
        okay&=both;
        std::cout<<(kind==GS::Cashier?"Cashier ":"Prize ")<<i<<": "<<(both?"PASS":"FAIL")<<" front-only clear approach\n";
    }
    for(const auto target:{glm::vec3{-8.55f,5.44f,8.5f},glm::vec3{8.55f,5.44f,8.5f},
        glm::vec3{-39.08f,5.44f,-12.08f},glm::vec3{0,5.44f,-24.5f}}) {
        const bool open=top.reaches(target+Layout::shellOrigin+glm::vec3(0,IV::eyeHeight,0));
        okay&=open;
        std::cout<<"Protected upper route "<<target.x<<","<<target.z<<": "<<(open?"PASS":"FAIL")<<'\n';
    }
    namespace RC=ReserveCashier;
    auto upperEye=[](float x,float z){return glm::vec3(x,RC::origin.y+IV::eyeHeight,z);};
    const auto doorA=upperEye(-41.85f,-15.1f), doorB=upperEye(-41.85f,-12.9f);
    const auto prior=upperEye(-41.f,-14.f), blocked=upperEye(-42.3f,-14.f);
    auto probe=w;probe.eye=prior;
    auto baseline=probe;baseline.serviceFixtures=false;
    const bool protectedCage=baseline.supportedStep(blocked) && !probe.supportedStep(blocked);
    assert(protectedCage);
    for(const auto point:{doorA,doorB,upperEye(-40.f,-15.4f),upperEye(-40.f,-12.6f)}) {
        probe.eye=point;
        assert(top.reaches(point) && probe.supportedStep(point));
        assert(!GS::reachable(true,GS::Cashier,point) &&
            !GS::aim(true,GS::Cashier,point,{-1.f,0.f,0.f},point));
    }
    assert(RC::blocksCamera({-42.3f,6.8f,-14.f},.1f));
    assert(!RC::blocksCamera({-42.3f,1.464f,-14.f},.1f));
    assert(!RC::blocksWalk({-42.3f,1.464f,-14.f},.18f));
    assert(glm::distance(GS::prop(true,GS::Cashier,0).floorOrigin,
         GS::prop(true,GS::Cashier,1).floorOrigin)<5.44f);
    std::cout<<"Reserve visual cashier: connected front pad at both windows, closed collision, no upper exchange scope, no ground/camera floor bleed.\n";
    // Both existing logical cashiers remain targetable at the relocated
    // exact diagonal windows. The public rear doorway is intentionally locked.
    namespace Cage=GroundCashier;
    namespace SQ=ServiceQueues;
    for(unsigned i=0;i<2;++i) {
        const auto approach=GS::approach(true,GS::Cashier,i,1.8f);
        const auto rear=SQ::main.at(-1.74f,IV::eyeHeight,Cage::tellerOffsets[i]);
        const auto closed=SQ::main.at(0,IV::eyeHeight,0);
        const auto b=GS::bounds(true,GS::Cashier,i);
        auto step=w;step.eye=approach;
        assert(step.supportedStep(approach) && ground.reaches(approach));
        assert(GS::aim(true,GS::Cashier,approach,glm::normalize(b.center-approach),approach)==i);
        assert(!GS::reachable(true,GS::Cashier,rear) && !GS::reachable(true,GS::Cashier,closed));
        assert(std::abs(SQ::main.local(b.center).x-Cage::tellerOffsets[i])<.0001f);
        assert(!step.supportedStep(rear));
    }
    const auto outside=SQ::main.at(-1.74f,IV::eyeHeight,-3.3f);
    auto entry=w;entry.eye=outside;
    assert(ground.reaches(outside));
    assert(!entry.supportedStep(SQ::main.at(-1.74f,IV::eyeHeight,-2.5f)));
    assert(!SQ::publicStaffDoorCanOpen);
    assert(Cage::blocksCamera(SQ::main.at(-1.74f,IV::eyeHeight,0),.05f));
    std::cout<<"Shared v006 cage: two live diagonal front scopes, secured rear and no public or rear exchange.\n";
    return okay?0:1;
}
