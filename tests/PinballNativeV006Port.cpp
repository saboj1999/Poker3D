#include "PinballCalderaPort.h"
#include "PinballNativeOnline.h"
#include <cassert>
#include <iostream>
namespace P=Poker3D::PinballCaldera;
namespace N=Poker3D::PinballNativeEvents;
namespace C=Poker3D::PinballMidnight;
namespace G=Poker3D::PinballBoardV006;
int main(){
 // The stand-in records the actual runtime port calls but DOES NOT solve physics.
 // Injected native readback witnesses are isolated to this test executable.
 Caldera::Engine::Engine e;
 P::Port port(e,0,true);
 unsigned boxCount=0;for(auto& [id,b]:e.bodies)if(b.half.x>0)++boxCount;
 assert(boxCount==42); // floor + 31 rails + 6 sling edges + 4 paddle boxes
 assert(e.bodies.size()==104); // includes rounded contacts, 8 paddle components and support posts
 assert(P::drainCrossed({{0,.02},.0135f},{{0,-.02},.0135f}));
 assert(!P::drainCrossed({{.20,.02},.0135f},{{.20,-.02},.0135f}));
 assert(!P::drainCrossed({{.20,.32},.0135f},{{.20,.32},-.08f}));

 N::Session sink;assert(sink.open());
 auto tick=[&](C::Input i={}){sink.advanceInput(.1,i);N::sync(&port,sink,.1);};
 auto launch=[&]{tick();for(int i=0;i<8;++i)tick({true,false,false});tick();};
 launch();const auto id=port.currentBallId();assert(id!=INVALID_ID);
 assert(sink.view().phase==C::Phase::Playing&&sink.view().ballNumber==1);
 const auto start=e.bodies[id].pos;
 // Actual native port gets an injected physical stop readback; do not grant
 // a re-launch after a transient crossing or while the ball moves.
 e.bodies[id].pos=P::world({.272,.058},C::radius);
 tick();assert(sink.view().phase==C::Phase::Playing);
 for(int i=0;i<8&&sink.view().phase==C::Phase::Playing;++i)tick();
 assert(sink.commands().sameBallReturn&&sink.view().phase==C::Phase::Ready);
 assert(port.currentBallId()==id&&sink.view().ballNumber==1&&sink.view().score==0);
 const auto rest=e.bodies[id].pos;assert(rest!=start&&e.bodies[id].fixed);
 for(int i=0;i<4;++i)tick({true,false,false}); // held keys don't arm on returned phase
 assert(sink.view().charge==0);
 tick();tick({true,false,false});assert(sink.view().charge>0);
 sink.close();N::sync(&port,sink);assert(port.currentBallId()==id&&e.bodies[id].pos==rest);
 assert(sink.open());N::sync(&port,sink);assert(sink.commands().sameBallReturn);
 const auto before=e.nextBody;launch();assert(sink.view().phase==C::Phase::Playing);
 assert(port.currentBallId()==id&&e.nextBody==before&&e.bodies[id].pos==rest&&!e.bodies[id].fixed);
 assert(!sink.commands().sameBallReturn&&sink.view().score==0);
 assert(glm::dot(e.bodies[id].velocity,P::rear)>1.4f);
 // Move the recorded solver pose through the real center drain.
 e.bodies[id].pos=P::world({0,.015},C::radius);tick();
 const auto score=sink.view().score;
 e.bodies[id].pos=P::world({0,-.025},C::radius);tick();
 assert(sink.view().phase==C::Phase::Ready&&sink.view().ballNumber==2&&sink.view().score==score);
 assert(port.currentBallId()==INVALID_ID&&e.bodies[id].removed);
 // Guest first: the actual online Authority and unchanged wire expose
 // return Ready with the true retained pose and never bank an early turn.
 namespace O=Poker3D::PinballNativeOnline;namespace R=Poker3D::PinballRoom;namespace W=Poker3D::PinballRoomWire;
 Caldera::Engine::Engine peerEngine;P::Port peerPort(peerEngine,0,true);O::Authority room;
 std::uint64_t ms=100;std::uint32_t seq=1;
 assert(room.intent(1,{{},seq++,R::Action::Join,0},true,ms));
 ms+=O::joinWindow;const auto all=[](unsigned){return true;};
 room.tick(&peerPort,.1,ms,all);assert(room.state().active==1);
 auto control=[&](unsigned bits){ms+=100;assert(room.intent(1,{{room.state().session,room.state().turn,1},seq++,R::Action::Control,static_cast<std::uint8_t>(bits)},true,ms));room.tick(&peerPort,.1,ms,all);};
 control(0);for(int i=0;i<8;++i)control(1);control(0);
 const auto guestBody=peerPort.currentBallId();assert(guestBody!=INVALID_ID);
 peerEngine.bodies[guestBody].pos=P::world({.272,.058},C::radius);
 for(int i=0;i<10&&room.nativeView().phase==C::Phase::Playing;++i)control(0);
 auto wire=W::decodeFrame(W::encodeFrame(*room.nextFrame()));
 assert(wire&&wire->state.active==1&&wire->state.finished[1]==0&&wire->visual.phase==C::Phase::Ready&&
        std::abs(wire->visual.s-.058f)<.0001f&&wire->visual.ballScore==0);
 control(0);for(int i=0;i<8;++i)control(1);control(0);
 assert(peerPort.currentBallId()==guestBody&&room.nativeView().phase==C::Phase::Playing&&room.state().finished[1]==0);
 peerEngine.bodies[guestBody].pos=P::world({0,.015},C::radius);control(0);
 peerEngine.bodies[guestBody].pos=P::world({0,-.025},C::radius);control(0);
 assert(room.state().finished[1]==1&&room.state().scores[1]==0);
 std::cout<<"Guest-first actual authority/78-byte wire PASS: same-body Ready/release retains turn, natural center drain hands off once.\n";
 std::cout<<"V006 native adapter stand-in PASS: "<<boxCount<<" boxes, "<<e.bodies.size()-1<<" fixtures+paddles, sampled stop dwell, same held/released body ID and position, focus cancellation, real center drain. No solver/Steam/native claims.\n";
}
