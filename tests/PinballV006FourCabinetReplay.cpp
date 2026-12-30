#include "PinballCalderaPort.h"
#include "PinballNativeOnline.h"
#include "PinballPresentation.h"
#include <array>
#include <cassert>
#include <iostream>
#include <memory>
namespace P=Poker3D::PinballCaldera;
namespace C=Poker3D::PinballMidnight;
namespace N=Poker3D::PinballNativeEvents;
namespace O=Poker3D::PinballNativeOnline;
namespace R=Poker3D::PinballRoom;
namespace W=Poker3D::PinballRoomWire;
namespace L=Poker3D::PinballPlacement;
int main(int argc,char** argv){
 P::Engine engine;
 std::array<std::unique_ptr<P::Port>,4> port;
 std::array<O::Authority,4> host{O::Authority(0),O::Authority(1),O::Authority(2),O::Authority(3)};
 std::array<unsigned,4> bodies{},seq{1,1,1,1};
 std::uint64_t ms=100;
 W::CabinetGuest replica;
 const auto everyone=[](unsigned){return true;};
 const auto near=[](glm::vec3 a,glm::vec3 b){return glm::distance(a,b)<.00002f;};
 for(unsigned i=0;i<4;++i){
  const auto countBefore=engine.bodies.size();
  const auto first=engine.nextBody;
  port[i]=std::make_unique<P::Port>(engine,0,L::onlineOrigins[i],true);
  assert(engine.bodies.size()-countBefore==104);
  unsigned boxes=0;
  for(unsigned j=0;j<104;++j){
   auto& a=engine.bodies.at(first+j);auto& b=engine.bodies.at(1+j);
   assert(near(a.pos-L::onlineOrigins[i],b.pos-L::onlineOrigins[0]));
   assert(near(a.half,b.half)&&near(a.rotation,b.rotation)&&a.sphere==b.sphere);
   if(a.half.x>0)++boxes;
  }
  assert(boxes==42);
  assert(host[i].intent(i,{{},seq[i]++,R::Action::Join,0},true,ms));
 }
 const auto tick=[&]{ms+=100;for(unsigned i=0;i<4;++i)host[i].tick(port[i].get(),.1,ms,everyone);};
 const auto command=[&](unsigned i,unsigned bits){
  const auto& s=host[i].state();
  W::TaggedIntent raw{i,{{s.session,s.turn,static_cast<std::uint8_t>(i)},seq[i]++,R::Action::Control,static_cast<std::uint8_t>(bits)}};
  auto parsed=W::decodeTaggedIntent(W::encodeTaggedIntent(raw));
  assert(parsed&&parsed->cabinet==i&&host[i].intent(i,parsed->intent,true,ms));
 };
 const auto all=[&](unsigned bits){for(unsigned i=0;i<4;++i)command(i,bits);tick();};
 ms+=O::joinWindow;tick();all(0);for(unsigned j=0;j<8;++j)all(1);all(0);
 for(unsigned i=0;i<4;++i){
  bodies[i]=port[i]->currentBallId();assert(bodies[i]!=INVALID_ID);
  assert(near(engine.bodies[bodies[i]].pos,P::world(C::launchPosition,float(C::radius)+.001f,L::onlineOrigins[i])));
  for(unsigned j=0;j<i;++j)assert(bodies[i]!=bodies[j]);
  engine.bodies[bodies[i]].pos=P::world({.272,.058},float(C::radius),L::onlineOrigins[i]);
 }
 all(0);
 for(unsigned i=0;i<4;++i)assert(host[i].nativeView().phase==C::Phase::Playing);
 for(unsigned j=0;j<9;++j)all(0);
 std::array<glm::vec3,4> rests{};
 for(unsigned i=0;i<4;++i){
  auto f=host[i].nextFrame();assert(f);
  W::TaggedFrame tagged{i,*f};auto parsed=W::decodeTaggedFrame(W::encodeTaggedFrame(tagged));
  assert(parsed&&parsed->cabinet==i&&replica.receive(*parsed));
  const auto& v=replica.frame(i)->visual;
  assert(v.phase==C::Phase::Ready&&v.ballPoseValid&&std::abs(v.s-.058f)<.0001&&host[i].state().finished[i]==0);
  rests[i]=engine.bodies[bodies[i]].pos;
  assert(engine.bodies[bodies[i]].fixed&&port[i]->currentBallId()==bodies[i]);
 }
 const auto count=engine.bodies.size();
 all(0);for(unsigned j=0;j<8;++j)all(1);all(0);
 assert(engine.bodies.size()==count);
 for(unsigned i=0;i<4;++i){
  assert(host[i].nativeView().phase==C::Phase::Playing&&port[i]->currentBallId()==bodies[i]);
  assert(!engine.bodies[bodies[i]].fixed&&near(rests[i],engine.bodies[bodies[i]].pos));
  assert(host[i].state().finished[i]==0);
 }
 // Supply each stand-in with a traveled native pose after relaunch.
 // A stationary shooter-only readback for the other three would legitimately return those balls again.
 for(unsigned i=0;i<4;++i)engine.bodies[bodies[i]].pos=P::world({0,.38},float(C::radius),L::onlineOrigins[i]);
 all(0);
 for(unsigned i:{2u,0u,3u,1u}){
  engine.bodies[bodies[i]].pos=P::world({0,.015},float(C::radius),L::onlineOrigins[i]);all(0);
  engine.bodies[bodies[i]].pos=P::world({0,-.025},float(C::radius),L::onlineOrigins[i]);all(0);
  assert(host[i].state().finished[i]==1&&engine.bodies.at(bodies[i]).removed);
  for(unsigned j=0;j<4;++j)if(j!=i&&host[j].state().finished[j]==0)
   assert(port[j]->currentBallId()==bodies[j]&&!engine.bodies.at(bodies[j]).removed);
 }
 for(auto& p:port)p.reset();
 for(const auto& [id,b]:engine.bodies)assert(b.removed);
 if(argc==2&&std::string_view(argv[1])=="--physics-only"){
  std::cout<<"PASS four cabinet physics/authority stand-in; visual overlay not tested.\n";
  return 0;
 }

 namespace V=Poker3D::PinballPresentation;
 assert(V::assetsPresent());
 V::Engine visualEngine;V::Visual::SharedMeshes meshStore;
 std::array<V::Visual,4> visuals;
 unsigned colliders=0;
 for(unsigned i=0;i<4;++i){
  visuals[i].load(visualEngine,[&](glm::vec3 center,glm::vec3 half){
   ++colliders;assert(near(center,L::onlineOrigins[i]+(L::low+L::high)*.5f));
   assert(half==(L::high-L::low)*.5f);
  },L::onlineOrigins[i],&meshStore);
 }
 assert(colliders==4&&visualEngine.meshes.size()==11&&visualEngine.objects.size()==4*(V::parts.size()+10));
 for(unsigned i=0;i<4;++i){
  const std::size_t first=i*(V::parts.size()+10);
  for(unsigned j=0;j<V::parts.size();++j){
   auto actual=glm::vec3(visualEngine.objects[first+j]->matrix[3]);
   if(actual.y>-500&&j!=V::partIndex("ball"))
    assert(near(actual,L::onlineOrigins[i]+V::parts[j].pivot));
  }
 }
 std::cout<<"PASS four actual release origins: 416 independent translated fixture/paddle bodies (168 boxes), actual tagged intent/frame isolation, same-body physical return/relaunch and independent real center drains, no leaked bodies, every visible component translated and assets shared. Stand-in, not native solver.\n";
}
