#include "../src/PinballRoomWire.h"
#include <cstdlib>
#include <iostream>
#include <limits>

namespace R=Poker3D::PinballRoom;
namespace W=Poker3D::PinballRoomWire;
namespace C=Poker3D::PinballMidnight;
void need(bool ok,const char* reason) {
    if(!ok) { std::cerr<<"FAIL "<<reason<<"\n"; std::exit(1); }
}

int main() {
    for(unsigned mask=1;mask<=R::seatMask;++mask) {
        R::Host h;
        need(h.start(mask,5)&&!h.start(mask,6),"start only when ready");
        unsigned played=0;
        for(unsigned ball=1;ball<=R::balls;++ball) for(unsigned p=0;p<R::seats;++p) {
            if(!R::maskContains(mask,p)) continue;
            const auto t=h.token().value_or(R::Token{});
            need(t.slot==p && h.snapshot().ballNumber()==ball,"round robin");
            need(!h.finishBall(t,C::scoreCap+1u),"no nonnative points");
            need(h.finishBall(t,100u*(p+1u))&&!h.finishBall(t,100),"native drain exactly once");
            ++played;
        }
        for(unsigned p=0;p<R::seats;++p)
            need(h.snapshot().finished[p]==(R::maskContains(mask,p)?3u:0u),"exactly three each");
        need(h.snapshot().phase==R::Phase::Complete&&!h.token()&&played>0,"finish");
        need(!h.start(mask,5)&&h.start(mask,6),"never reuse session");
    }
    R::Host host;
    need(host.start(15,10),"start four players");
    auto tok=host.token().value();
    R::Intent i{tok,15,R::Action::Control,7};
    const auto encoded=W::encodeIntent(i);
    need(encoded.size()==W::intentBytes && W::decodeIntent(encoded).has_value(),"intent bytes");
    need(!host.accept(1,i)&&host.accept(0,i)&&!host.accept(0,i),"spoof and replay rejected");
    need(host.input().launch&&host.input().left&&host.input().right,"native held controls");
    i.sequence=16;i.controls=0;
    need(host.accept(0,i)&&!host.input().launch&&!host.input().left&&!host.input().right,"neutral release");
    need(host.finishBall(tok,101),"player one score");
    need(!host.accept(0,i)&&host.token()->slot==1&&!host.input().launch,"new turn clears input");
    need(host.leave(1)&&!host.leave(1)&&host.token()->slot==2,"disconnect forfeits and advances");
    need(host.leave(3)&&host.token()->slot==2,"awaiting disconnect doesn't alter turn");
    need(host.finishBall(host.token().value(),20)&&host.token()->slot==0,"skip back to player one");
    need(host.leave(0)&&host.token()->slot==2,"one player remaining retains passes");
    need(host.finishBall(host.token().value(),30)&&host.snapshot().ballNumber()==3,"reconnect not auto admitted");
    need(host.finishBall(host.token().value(),40)&&host.snapshot().phase==R::Phase::Complete,"last participant completes");
    need(host.snapshot().scores==std::array<std::uint32_t,4>{101,0,90,0},"banked scores stay");
    need(host.start(5,11)&&host.leave(2)&&host.leave(0)&&!host.token(),"zero players complete");
    R::Intent join{R::Token{},1,R::Action::Join,0};
    need(W::decodeIntent(W::encodeIntent(join)).has_value()&&!host.accept(0,join),"enrollment request distinct");
    join.action=R::Action::Leave;
    need(W::decodeIntent(W::encodeIntent(join)).has_value()&&!host.accept(0,join),"lobby cancel distinct");
    join.action=R::Action::Join;
    join.controls=1;need(W::encodeIntent(join).empty(),"join cannot inject controls");

    R::Host h;need(h.start(15,99),"wire session");
    C::View v;v.phase=C::Phase::Playing;v.ball={.13,.63};v.charge=.21;v.score=900;
    W::Frame frame{h.snapshot(),1,W::fromNative(v)};
    auto packet=W::encodeFrame(frame);
    need(packet.size()==W::frameBytes&&W::decodeFrame(packet)==frame,"state frame roundtrip");
    auto wrong=packet;wrong[4]=42;
    need(!W::decodeFrame(wrong)&&!W::decodeFrame(packet.substr(0,packet.size()-1))&&
         !W::decodeFrame(packet+"X")&&!W::decodeIntent(packet),"wrong type, truncated, trailing");
    auto visual=W::toNative(frame);
    need(visual.score==v.score&&std::abs(visual.ball.x-v.ball.x)<.001,"render-only native state");
    W::Guest guest;
    need(guest.receive(frame)&&!guest.receive(frame),"no duplicate frames");
    auto bad=frame;bad.frameSequence=2;bad.visual.x=std::numeric_limits<float>::quiet_NaN();
    need(!guest.receive(bad)&&W::encodeFrame(bad).empty(),"NaN rejected");
    bad=frame;bad.frameSequence=2;bad.state.scores[2]=1;
    need(!guest.receive(bad),"unearned banked score");
    need(h.finishBall(h.token().value(),900),"native score advances");
    auto second=W::Frame{h.snapshot(),2,W::NativeVisual{}};
    need(guest.receive(second)&&!guest.receive(frame),"delayed old turn rejected");
    frame.frameSequence=3;need(!guest.receive(frame),"sequence cannot revive old turn");
    need(h.leave(0)&&h.leave(1)&&h.leave(2)&&h.leave(3),"finish by disconnect");
    auto done=W::Frame{h.snapshot(),3,{}};
    need(W::decodeFrame(W::encodeFrame(done))==done&&guest.receive(done),"terminal snapshot");
    need(h.start(1,100)&&guest.receive({h.snapshot(),1,{}})&&!guest.receive(done),"rematch epoch admission");
    std::cout<<"PINBALL ROOM PASS: all fifteen seat masks, exactly three balls, leave/reconnect/score once, bounded controls and host visual frame, replay/stale/invalid rejection\n";
}
