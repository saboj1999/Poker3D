#include "PinballCalderaPort.h"
#include "PinballNativeOnline.h"
#include <cassert>
#include <iostream>
#include <memory>
namespace P=Poker3D::PinballCaldera;namespace C=Poker3D::PinballMidnight;namespace N=Poker3D::PinballNativeEvents;
namespace O=Poker3D::PinballNativeOnline;namespace R=Poker3D::PinballRoom;namespace W=Poker3D::PinballRoomWire;namespace G=Poker3D::PinballBoardV006;
int main(int argc,char**){
 assert(G::targets[1].x-C::targetRadius+.293>=.032); // 33mm opening, 27mm ball
 for(unsigned i=2;i<5;++i)assert(.229-G::targets[i].x-C::targetRadius>=.033);
 P::Engine e;std::array<std::unique_ptr<P::Port>,4> ports;std::array<O::Authority,4> hosts{O::Authority(0),O::Authority(1),O::Authority(2),O::Authority(3)};
 std::array<unsigned,4> seq{1,1,1,1},ids{};std::uint64_t ms=100;W::CabinetGuest guest;const auto yes=[](unsigned){return true;};
 for(unsigned i=0;i<4;++i){ports[i]=std::make_unique<P::Port>(e,0,Poker3D::PinballPlacement::onlineOrigins[i],true);assert(hosts[i].intent(i,{{},seq[i]++,R::Action::Join,0},true,ms));}
 ms+=O::joinWindow;for(unsigned i=0;i<4;++i)hosts[i].tick(ports[i].get(),.1,ms,yes);
 auto input=[&](unsigned i,unsigned bits){const auto& s=hosts[i].state();W::TaggedIntent raw{i,{{s.session,s.turn,static_cast<std::uint8_t>(i)},seq[i]++,R::Action::Control,static_cast<std::uint8_t>(bits)}};auto parsed=W::decodeTaggedIntent(W::encodeTaggedIntent(raw));assert(parsed&&hosts[i].intent(i,parsed->intent,true,ms));};
 auto tick=[&](unsigned bits=0){ms+=100;for(unsigned i=0;i<4;++i){input(i,bits);hosts[i].tick(ports[i].get(),.1,ms,yes);}};
 auto pose=[&](unsigned i,C::Vec p){e.bodies[ids[i]].pos=P::world(p,C::radius,Poker3D::PinballPlacement::onlineOrigins[i]);};
 auto launch=[&]{tick();for(int j=0;j<8;++j)tick(1);tick();};launch();for(unsigned i=0;i<4;++i){ids[i]=ports[i]->currentBallId();assert(ids[i]!=INVALID_ID);}
 // Score genuine contact before wedging each selected board. Sample outside then contact target1.
 for(unsigned i=0;i<4;++i)pose(i,{G::targets[0].x+.07,G::targets[0].s});tick();
 for(unsigned i=0;i<4;++i)pose(i,{G::targets[0].x+.030,G::targets[0].s});tick();
 std::array<unsigned,4> scores{};for(unsigned i=0;i<4;++i){scores[i]=hosts[i].nativeView().score;assert(scores[i]>=500);}
 // Host at screenshot pocket, guest at opposite pocket, other two remain moving.
 for(unsigned i=0;i<2;++i)pose(i,{i==0?-.2795:.2155,i==0?.695:.768});
 for(int k=0;k<22;++k){for(unsigned i=2;i<4;++i)pose(i,{.02,.48+.007*k});tick();}
 for(unsigned i=0;i<4;++i){assert(hosts[i].nativeView().phase==C::Phase::Playing);scores[i]=hosts[i].nativeView().score;}
 // Tiny jitter isn't meaningful motion; any normal roll >4mm resets timer.
 for(int k=0;k<15;++k){for(unsigned i=2;i<4;++i)pose(i,{.02,.64+.007*k});tick();}
 for(unsigned i=0;i<2;++i){auto f=hosts[i].nextFrame();assert(f);auto decoded=W::decodeTaggedFrame(W::encodeTaggedFrame({i,*f}));assert(decoded&&guest.receive(*decoded));const auto v=guest.frame(i)->visual;assert(v.phase==C::Phase::Ready&&v.ballScore==scores[i]&&hosts[i].state().finished[i]==0&&hosts[i].state().active==i);assert(ports[i]->currentBallId()==INVALID_ID&&e.bodies[ids[i]].removed&&ports[i]->recentRecovery());scores[i]=v.ballScore;}
 for(unsigned i=2;i<4;++i){assert(ports[i]->currentBallId()==ids[i]&&hosts[i].nativeView().phase==C::Phase::Playing&&hosts[i].state().finished[i]==0);}
 // Only recoveries may relaunch; other boards keep independent objects.
 launch();for(unsigned i=0;i<2;++i){assert(ports[i]->currentBallId()!=ids[i]&&ports[i]->currentBallId()!=INVALID_ID&&hosts[i].nativeView().score==scores[i]);ids[i]=ports[i]->currentBallId();pose(i,{0,.015});}tick();for(unsigned i=0;i<2;++i)pose(i,{0,-.025});tick();for(unsigned i=0;i<2;++i)assert(hosts[i].state().finished[i]==1&&hosts[i].state().scores[i]==scores[i]);
 // Independent focus and paddle hold safety; true shooter return tested separately.
 P::Engine solo;P::Port port(solo,0,true);N::Session s;assert(s.open());auto step=[&](C::Input i={}){s.advanceInput(.1,i);N::sync(&port,s,.1);};step();for(int k=0;k<8;++k)step({true,false,false});step();auto id=port.currentBallId();assert(id!=INVALID_ID);solo.bodies[id].pos=P::world({-.11,.20},C::radius);
 for(int k=0;k<45;++k)step({false,true,false});assert(port.currentBallId()==id&&s.view().phase==C::Phase::Playing);
 solo.bodies[id].pos=P::world({-.2795,.695},C::radius);for(int k=0;k<22;++k)step();s.focus(false);for(int k=0;k<60;++k)step();assert(port.currentBallId()==id);s.focus(true);for(int k=0;k<22;++k)step();assert(port.currentBallId()==id);for(int k=0;k<15;++k)step();assert(s.view().phase==C::Phase::Ready&&s.view().ballNumber==1&&port.currentBallId()==INVALID_ID);
 std::cout<<"PASS guest tagged frames, preserved score and turn, two independent stuck pockets, two moving cabinets, relaunch and drain once, pause and held cradle. Stand-in native readback only.\n";
}
