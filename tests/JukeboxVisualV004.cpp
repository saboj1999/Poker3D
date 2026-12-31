#include "../src/JukeboxVisuals.h"
#include "../src/JukeboxStations.h"
#include "../src/CasinoInteriorStairs.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <vector>
#include <chrono>
using namespace Poker3D;
namespace V=JukeboxVisuals;namespace S=JukeboxStations;namespace W=JukeboxRoom;
namespace fs=std::filesystem;
int main(int argc,char**argv) {
 std::cout<<std::setprecision(9);
 assert(argc==2);const fs::path root=argv[1];assert(V::filesPresent(root));
 constexpr std::array<unsigned,5> ids{1,4,5,10,12};
 constexpr std::array<V::Variant,5> variants{V::Variant::NightShift,V::Variant::NightShift,V::Variant::NightShift,V::Variant::RecordRoom,V::Variant::Concerto};
 const auto stations=S::layout(true);assert(stations.size()==5&&S::layout(false).size()==1);
 unsigned calls=0;auto load=[&](const char* p){assert(fs::is_regular_file(root/p));return 100u+ ++calls;};
 const auto hostSet=V::resolve(true,root,17u,0u,load);assert(calls==3&&hostSet.state==V::Readiness::Collection);
 auto guestSet=V::resolve(true,root,37u,0u,[&](const char* p){for(unsigned n=0;n<3;++n)if(std::string_view(p)==V::models[n])return 201u+n;return 0u;});
 assert(guestSet.state==V::Readiness::Collection);
 W::Host host;W::Guest guest,late;
 unsigned accepted=0,rejected=0;
 for(unsigned id=0;id<W::sources;++id){
   const auto index=S::slotForSource(stations,id);
   assert(host.select("fixture-"+std::to_string(id),1000,id));
   auto packet=W::encode(host.snapshot(1500,id));auto slot=S::acceptState(guest,stations,packet);
   assert(slot==index);
   if(slot){++accepted;assert(id==ids[*slot]&&V::variantForSource(id)==variants[*slot]);
      const auto n=static_cast<unsigned>(variants[*slot]);assert(hostSet.forSource(id)==100u+n&&guestSet.forSource(id)==200u+n);
      assert(guest.state(id).id=="fixture-"+std::to_string(id));
      assert(!S::acceptState(guest,stations,packet));assert(S::acceptState(late,stations,W::encode(host.snapshot(2000,id)))==slot);
      const auto& s=stations[*slot];const auto h=S::bounds(s).half;const auto sh=s.prop.halfSize;
      assert(sh==roomProps[1].halfSize);
      const auto p=s.prop.floorOrigin+glm::vec3(1.6f*std::sin(s.yaw),CasinoInteriorStairs::eyeHeight,1.6f*std::cos(s.yaw));
      assert(S::aim(stations,p,glm::normalize(s.prop.center()-p),p)==slot&&S::sharesRoom(s,p));
      assert(!S::sharesRoom(s,p+glm::vec3(0,s.prop.floorOrigin.y>0?-5.44f:5.44f,0)));
      std::cout<<"station "<<id<<","<<s.name<<","<<s.prop.floorOrigin.x<<","<<s.prop.floorOrigin.y<<","<<s.prop.floorOrigin.z<<","<<s.yaw<<","<<static_cast<unsigned>(variants[*slot])<<","<<h.x<<","<<h.y<<","<<h.z<<"\n";
   }else{++rejected;assert(V::variantForSource(id)==V::Variant::Legacy&&hostSet.forSource(id)==17u&&guestSet.forSource(id)==37u);}
 }
 assert(accepted==5&&rejected==W::sources-5);
 assert(host.select({},2100,10));assert(S::acceptState(guest,stations,W::encode(host.snapshot(2200,10)))==3);
 assert(guest.state(10).id.empty()&&guest.state(12).id=="fixture-12");
 const auto old=V::resolve(false,root,17u,0u,load);assert(old.state==V::Readiness::Starter&&calls==3&&old.forSource(0)==17u);
 // Test all 11 individual missing & wrong length assets on a synthetic isolated runtime,
 // never modifying the exact known overlay. No model load may even begin.
 auto unique=std::chrono::steady_clock::now().time_since_epoch().count();
 const fs::path scratch=fs::temp_directory_path()/("wh-jukebox-v004-"+std::to_string(unique));
 struct Clean {fs::path p;~Clean(){std::error_code ec;fs::remove_all(p,ec);}} clean{scratch};
 assert(fs::create_directory(scratch));
 for(const auto& f:V::files){const auto p=scratch/f.path;fs::create_directories(p.parent_path());fs::copy_file(root/f.path,p);}
 for(const auto& f:V::files) {
   const auto p=scratch/f.path;fs::remove(p);
   auto r=V::resolve(true,scratch,17u,0u,load);assert(r.state==V::Readiness::Incomplete&&calls==3);
   for(auto id:ids)assert(r.forSource(id)==17u);
   std::ofstream(p).put('x');
   r=V::resolve(true,scratch,17u,0u,load);assert(r.state==V::Readiness::Incomplete&&calls==3);
   fs::remove(p);fs::copy_file(root/f.path,p);
 }
 assert(V::filesPresent(scratch));
 for(unsigned bad=1;bad<=3;++bad){
   unsigned attempt=0;auto r=V::resolve(true,root,17u,0u,[&](const char*){return ++attempt==bad?0u:100u+attempt;});
   assert(r.state==V::Readiness::LoadFailed&&attempt==bad);for(auto id:ids)assert(r.forSource(id)==17u);
   attempt=0;r=V::resolve(true,root,17u,0u,[&](const char*){if(++attempt==bad)throw std::runtime_error("fixture import failure");return 100u+attempt;});
   assert(r.state==V::Readiness::LoadFailed&&attempt==bad);for(auto id:ids)assert(r.forSource(id)==17u);
 }
 // No authored planned station ever added; every inactive source remains rejected.
 assert(W::sources>=13);
 std::cout<<"PASS: exact 5 live sources/3 expected visual variants; "<<rejected<<" nonlive source packets rejected; host/guest/late snapshots, repeat/stop isolation, 5 exact E aims; starter unchanged; 22 partial/wrong-size assets + 6 load failure fallback scenarios. No native claims.\n";
}
