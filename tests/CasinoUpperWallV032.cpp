#include "../src/CasinoInteriorStairs.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Poker3D;
namespace S=CasinoInteriorStairs;
namespace W=CasinoUpperWallV032;
using L=CasinoGameplayLayout;
bool oldSupport(glm::vec3 p) {
    const float h=S::treadAt(p.x,p.z,5.44f);
    if(h<=0 || std::abs(h-5.44f)>S::maxRise) return false;
    if(Slots::Cabinet::blocksAtFloor(p+L::shellOrigin,h))return false;
    if(S::guardBlocks(p,h,nullptr)||(h>=5.43f&&S::wallBlocks(p,S::upperWalls,"old",nullptr)))return false;
    // Exact 4842c4 upper support baseline includes Jake's VIP and Reserve footprints.
    if(h>=5.43f && VipSeating::blocks(p,h))return false;
    if(h>=5.43f) for(const auto& prop:ReservePlan::slots){
        if(prop.use!=ReservePlan::Use::PreviewProp)continue;
        const auto d=p-prop.shellOrigin;
        if(std::abs(d.x)<prop.halfXZ.x+.20f && std::abs(d.z)<prop.halfXZ.y+.20f)return false;
    }
    for(auto off:{glm::vec2{S::keepAway,0},glm::vec2{-S::keepAway,0},glm::vec2{0,S::keepAway},glm::vec2{0,-S::keepAway}}) {
        const auto near=S::treadAt(p.x+off.x,p.z+off.y,h);
        if(near>0.f && std::abs(near-h)<.355f)continue;
        return false;
    }
    return true;
}
int main(){
    Slots::Cabinet::enabled=true; // verify v032 alongside current active slots
    unsigned interior=0, formerlyOpen=0, oldSupported=0;
    unsigned regionOld[4]{},regionSupport[4]{};
    for(const auto& t:W::footprints)for(unsigned a=1;a<10;++a)for(unsigned b=1;b<10-a;++b){
        const double u=a*.1,v=b*.1,w=1-u-v;
        glm::vec3 p{float(t.ax*u+t.bx*v+t.cx*w),0,float(t.az*u+t.bz*v+t.cz*w)};
        assert(W::blocks(p));++interior;
        if(!S::wallBlocks(p,S::upperWalls,"old",nullptr)){++formerlyOpen;++regionOld[t.region];}
        if(oldSupport(p)){++oldSupported;++regionSupport[t.region];}
        auto world=p+L::shellOrigin;world.y=5.44f+S::eyeHeight;
        assert(!S::support(world,world));
        world.y=5.44f;
        assert(!S::advertisedGround(world,0,0.f));
    }
    assert(interior==W::footprints.size()*36&&formerlyOpen>700);
    for(unsigned i=0;i<4;++i) {assert(regionOld[i]>0);std::cout<<"region "<<i<<": old wall holes "<<regionOld[i]<<", old walkable samples "<<regionSupport[i]<<"\n";}
    unsigned sampled=0, newBlocked=0, preserved=0;
    // Sample around both wings; exact previous support is retained everywhere outside the infill disk.
    for(int wing:{-1,1})for(int xi=250;xi<=470;xi+=2)for(int zi=-180;zi<=-40;zi+=2) {
        glm::vec3 p{wing*xi*.1f,0,zi*.1f};
        auto world=p+L::shellOrigin;world.y=5.44f+S::eyeHeight;
        const auto old=oldSupport(p);
        const bool newValue=bool(S::support(world,world));
        const bool blocked=W::blocks(p);
        assert(newValue==(old&&!blocked));
        if(old&&blocked)++newBlocked;
        if(old&&!blocked)++preserved;
        ++sampled;
    }
    assert(newBlocked&&preserved);
    // Original QA portal positions: both gaming wings, satellite corridors, angled connectors.
    unsigned portals=0;
    for(int side:{-1,1}) for(auto center:{glm::vec2{27.5f,-.8f},glm::vec2{27.5f,10.8f},glm::vec2{27.5f,22.4f},glm::vec2{37.8f,10.8f},glm::vec2{24.f,21.85f}}) {
        for(float offset:{-.6f,0.f,.6f}) {
            glm::vec3 p{side*center.x,0,-center.y+offset};
            assert(!W::blocks(p));++portals;
        }
    }
    assert(portals==30);

    // Synthetic triangle checks: interior, edge-distance radius, degenerate points, outside.
    constexpr W::Triangle t{0,0,1,0,0,1,0},d{0,0,1,0,1,0,0};
    assert(W::blocks(t,.25,.25,0));assert(W::blocks(t,.5,-.199,.2));assert(!W::blocks(t,.5,-.201,.2));
    assert(W::blocks(d,.5,-.199,.2)&&!W::blocks(d,.5,-.201,.2));
    std::cout<<interior<<" infill samples blocked; "<<formerlyOpen<<" old segment misses, "<<oldSupported<<" old walkable; "<<sampled<<" wing points "<<newBlocked<<" newly blocked, "<<preserved<<" old routes unchanged PASS\n";
}
