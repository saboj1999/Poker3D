#include "CasinoArrival.h"
#include "WalkController.h"
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <set>
#include <string_view>
using namespace Poker3D;
namespace L=MainBarLounge;
namespace S=CasinoInteriorStairs;
using V=glm::vec3;
constexpr V origin=CasinoGameplayLayout::shellOrigin;
constexpr V eyeOffset{0,S::eyeHeight,0};
Net::Pose pose(V p) {
 Net::Pose n{}; n.x=p.x;n.y=p.y;n.z=p.z;
 n.active=true;n.scene=Net::PoseScene::Interior;return n;
}
bool host(V a,V b) {
 Net::Pose decoded{};
 return Net::decodePose(Net::encodePose(pose(origin+b)),decoded)&&
   CasinoArrival::admitPose(1,pose(origin+a),decoded);
}
bool local(V a,V b) {
 WalkController w{origin+a+eyeOffset,49.f,45.f};
 w.roomSupport=S::support;w.roomNavigation=CasinoGameplayLayout::permitsFeet;
 w.grandStations=true;
 return w.supportedStep(origin+b+eyeOffset);
}
bool expected(V p) {
 for(auto item:L::props)for(const auto& box:item.visual.boxes) {
    auto b=VipSeating::shellBox(item.visual,box);
    if(p.x>=b.min.x-.20f&&p.x<=b.max.x+.20f&&p.z>=b.min.z-.20f&&p.z<=b.max.z+.20f) return true;
 }
 return false;
}
int main() {
 std::set<std::string_view> ids;
 unsigned tables=0,proxies=0,centers=0,samples=0,footprint=0,blockedEndpoints=0,routeSamples=0,crossingSamples=0,validRoutes=0;
 for(const auto& i:L::props) {
    const auto &p=i.visual;assert(ids.insert(i.id).second);
    assert(p.origin.y==0.f);
    proxies+=unsigned(p.boxes.size());
    if(std::string_view(p.model)==L::tableModel) {
      ++tables;assert(p.seats.empty()&&p.boxes.size()==1);
      const auto b=VipSeating::shellBox(p,p.boxes.front());
      assert(std::abs((b.max.x-b.min.x)-.62f)<.0001f);
      assert(std::abs((b.max.z-b.min.z)-.62f)<.0001f);
      assert(std::abs(b.min.y)<.0001f&&std::abs(b.max.y-1.0155f)<.0001f);
    }
    assert(expected(p.origin));
    assert(L::blocks(p.origin)==L::enabled);
    if(L::enabled) {
      assert(!local(p.origin,p.origin)&&!host(p.origin,p.origin)); ++centers;
    }
 }
 assert(tables==4&&ids.size()==8&&proxies==20);
 // Independent measured rectangle footprint, source-controller and host endpoint parity.
 for(int xi=-700;xi<=700;xi+=4)for(int zi=-3520;zi<=-2550;zi+=4) {
    V p{float(xi)*.01f,0.f,float(zi)*.01f};
    bool onFootprint=expected(p);++samples;
    assert(L::blocks(p)==(L::enabled&&onFootprint));
    assert(L::blocksSegment(p,p)==L::blocks(p));
    if(onFootprint) {
      ++footprint;
      if(L::enabled&&expected((origin+p)-origin)){const bool l=local(p,p),h=host(p,p);if(l||h){std::cerr<<"point "<<p.x<<" "<<p.z<<" local="<<l<<" host="<<h<<"\n";}assert(!l&&!h);++blockedEndpoints;}
    }
 }
 // Explicit swept crossings through each standing table, with unoccupied endpoints.
 for(const auto& i:L::props) if(std::string_view(i.visual.model)==L::tableModel) {
   for(V d:{V{.62f,0,0},V{0,0,.62f}}) {
      const V a=i.visual.origin-d,b=i.visual.origin+d;
      if(expected(a)||expected(b)||!local(a,a)||!host(a,a)||!local(b,b)||!host(b,b))continue;
      ++crossingSamples;
      assert(L::blocksSegment(a,b)==L::enabled);
      if(L::enabled)assert(!local(a,b)&&!host(a,b));
      else assert(local(a,b)&&host(a,b));
   }
 }
 assert(crossingSamples>=4);
 // Real clear routes over a dense grid outside the added scenery remain passable.
 for(int xi=-650;xi<=650;xi+=10)for(int zi=-3430;zi<=-2620;zi+=10) {
    V a{float(xi)*.01f,0.f,float(zi)*.01f};
    for(V d:{V{.04f,0,0},V{0,0,.04f}}) {
      const V b=a+d;
      if(expected(a)||expected(b)||!local(a,a)||!host(a,a)||!local(b,b)||!host(b,b))continue;
      ++routeSamples;
      if(!L::blocksSegment(a,b)&&local(a,b)&&host(a,b)) ++validRoutes;
    }
 }
 assert(validRoutes>=1000&&footprint>=500);
 std::cout<<"enabled="<<L::enabled<<" IDs="<<ids.size()<<" tables="<<tables
   <<" proxies="<<proxies<<" axis footprint samples="<<samples<<" footprint="<<footprint
   <<" blocked endpoint pairs="<<blockedEndpoints<<" blocked centers="<<centers
   <<" explicit crossing segments="<<crossingSamples<<" valid clear-route segments="
   <<validRoutes<<"/"<<routeSamples<<"\n";
}


