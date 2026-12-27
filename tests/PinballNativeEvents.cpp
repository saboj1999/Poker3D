#include "PinballNativeEvents.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Poker3D::PinballNativeEvents;
namespace C=Poker3D::PinballMidnight;
struct FakePhysics:PhysicsPort {
    unsigned samples{},launches{};double elapsed{};
    std::optional<Launch> lastLaunch;
    bool acknowledge=false;
    void update(Commands c,double seconds,Session& sink)override{
        ++samples;elapsed+=seconds;assert(seconds>=0&&seconds<=.10);
        if(!c.active)return;
        if(c.launch && (!lastLaunch||lastLaunch->sequence!=c.launch->sequence)){
            ++launches;lastLaunch=c.launch;
        }
        if(acknowledge && c.launch)
            assert(sink.acknowledgeLaunch(c.stamp,c.launch->sequence)==Receipt::Applied);
    }
};
static void neutral(Session& s){s.advanceInput(.01,{});}
static void ticks(Session& s,int frames,C::Input in={}){for(int i=0;i<frames;++i)s.advanceInput(.10,in);}
static void launch(Session& s,FakePhysics& p){
    neutral(s);ticks(s,8,{true,false,false});assert(s.view().charge>.999);
    neutral(s);assert(s.view().phase==C::Phase::AwaitingLaunch);
    assert(s.commands().launch && s.commands().launch->charge>.999);
    p.acknowledge=false;sync(&p,s);sync(&p,s);
    assert(s.view().phase==C::Phase::AwaitingLaunch);
    const auto l=*s.commands().launch;
    assert(s.acknowledgeLaunch({l.stamp.generation+1,l.stamp.ball},l.sequence)==Receipt::Stale);
    assert(s.acknowledgeLaunch(l.stamp,l.sequence+1)==Receipt::Invalid);
    p.acknowledge=true;sync(&p,s);
    assert(s.view().phase==C::Phase::Playing && !s.view().ballPoseValid);
    assert(s.acknowledgeLaunch(l.stamp,l.sequence)==Receipt::Unavailable);
}
int main(){
    static_assert(awarded(C::scoreCap-5,C::EventKind::Pop)==5);
    static_assert(awarded(C::scoreCap,C::EventKind::Pop)==0);
    static_assert(awarded(0,C::EventKind::FlipperContact)==0);
    Session s;FakePhysics fake;
    assert(!s.commands().active&&s.open()); // open exactly once
    assert(!s.open()&&s.commands().active);
    sync(&fake,s);assert(fake.elapsed==0);sync(&fake,s,.50);assert(fake.elapsed==.10);
    // Holding on entry is ignored until a neutral sample.
    ticks(s,4,{true,true,true});assert(s.view().charge==0&&s.view().flippers==C::restAngles);
    launch(s,fake);assert(fake.launches==1);
    auto stamp=s.commands().stamp;
    assert(s.pose({stamp,1,{.15,.4}})==Receipt::Applied&&s.view().ball.x==.15);
    ticks(s,3);assert(s.view().ball.x==.15&&s.view().ball.s==.4); // NEVER automatic motion
    assert(s.pose({stamp,1,{0,.2}})==Receipt::Stale);
    assert(s.pose({stamp,2,{std::numeric_limits<double>::infinity(),.1}})==Receipt::Invalid);
    assert(s.pose({stamp,3,{.41,.4}})==Receipt::Invalid);
    // Pressing either flipper moves real visual angle, gives no score or hit.
    ticks(s,1,{false,true,true});assert(std::abs(s.view().flippers[0]-C::upAngles[0])<1e-7&&
        std::abs(s.view().flippers[1]-C::upAngles[1])<1e-7&&s.view().score==0);
    assert(s.commands().paddleHeld[0]&&s.commands().paddleHeld[1]&&s.view().flipperFlash[0]==0);
    ticks(s,1);assert(s.view().flippers==C::restAngles);
    std::uint64_t seq=0;
    auto hit=[&](Part p,unsigned i=0,Edge edge=Edge::Begin){return s.contact({s.commands().stamp,++seq,p,i,edge});};
    assert(hit(Part::PopBumper,0)==Receipt::Applied&&s.view().score==1000&&s.view().popFlash[0]>0);
    assert(feedback(s.view())=="LEFT POP BUMPER +1000");
    assert(hit(Part::PopBumper,0)==Receipt::Ignored); // same contact, new seq
    assert(s.contact({stamp,seq,Part::PopBumper,1,Edge::Begin})==Receipt::Stale);
    assert(hit(Part::PopBumper,0,Edge::End)==Receipt::Applied);
    assert(hit(Part::PopBumper,0)==Receipt::Debounced&&s.view().score==1000);
    ticks(s,2);assert(hit(Part::PopBumper,0)==Receipt::Ignored); // still latched
    assert(hit(Part::PopBumper,0,Edge::End)==Receipt::Applied);
    assert(hit(Part::PopBumper,0)==Receipt::Applied&&s.view().score==2000);
    assert(hit(Part::PopBumper,1)==Receipt::Applied&&hit(Part::PopBumper,2)==Receipt::Applied);
    assert(hit(Part::Slingshot,0)==Receipt::Applied&&hit(Part::Slingshot,1)==Receipt::Applied);
    assert(s.view().score==4200&&s.view().slingFlash[1]>0);
    for(unsigned i=0;i<5;++i){
        assert(hit(Part::StationTarget,i)==Receipt::Applied);
        if(i<4)assert(s.view().targetMask&(1u<<i));
    }
    assert(s.view().score==9200&&s.view().targetMask==0&&s.view().targetFlash[0]>0);
    assert(feedback(s.view())=="STATION TARGET 5 +500 | STATIONS COMPLETE +2500");
    for(unsigned i=0;i<3;++i)assert(hit(Part::TopLane,i)==Receipt::Applied);
    assert(s.view().score==11450&&s.view().laneMask==0&&s.view().laneFlash[1]>0);
    assert(hit(Part::Spinner)==Receipt::Applied&&s.view().spinnerFlash>0&&s.view().spinnerSerial>0);
    assert(hit(Part::Flipper,0)==Receipt::Applied&&hit(Part::Flipper,1)==Receipt::Applied);
    assert(s.view().flipperFlash[0]>0&&s.view().flipperFlash[1]>0&&s.view().score==11550);
    assert(feedback(s.view())=="RIGHT FLIPPER CONTACT");
    assert(hit(static_cast<Part>(255),0)==Receipt::Invalid&&hit(Part::StationTarget,5)==Receipt::Invalid);
    // 20 accepted/ignored contacts packed in one frame cannot lose live lamps.
    for(unsigned i=0;i<20;++i)assert(hit(Part::Spinner)==Receipt::Ignored);
    assert(s.view().popFlash[1]>0&&s.view().targetFlash[0]>0);
    ticks(s,3);assert(s.view().spinnerFlash==0&&s.view().flipperFlash[0]==0);
    // Pausing retains score and the *same physical contact latch*; old events
    // are rejected and a repeated Begin after reopen still cannot score.
    s.close();const auto beforePause=fake.elapsed;sync(&fake,s,.1);assert(fake.elapsed==beforePause);assert(!s.commands().active&&!s.view().ballPoseValid&&s.view().popFlash[0]==0&&s.view().flipperFlash[0]==0);
    assert(s.contact({stamp,seq+1,Part::PopBumper,0,Edge::Begin})==Receipt::Stale);
    assert(s.open());stamp=s.commands().stamp;seq=0;neutral(s);
    assert(hit(Part::PopBumper,0)==Receipt::Ignored&&s.view().score==11550);
    assert(hit(Part::PopBumper,0,Edge::End)==Receipt::Applied);
    assert(hit(Part::PopBumper,0)==Receipt::Applied&&s.view().score==12550);
    // First drain is confirmed by native event, no geometric auto-drain.
    const auto old=s.commands().stamp;assert(hit(Part::Drain)==Receipt::Applied&&s.view().ballNumber==2&&s.view().phase==C::Phase::Ready);
    assert(s.contact({old,seq+1,Part::Drain,0,Edge::Begin})==Receipt::Stale);
    // A focus loss while charged cancels plunger, not an accidental shot.
    neutral(s);ticks(s,4,{true,false,false});assert(s.view().charge>.4);
    s.focus(false);assert(!s.commands().active&&s.view().charge==0);
    s.focus(true);ticks(s,2,{true,false,false});assert(s.view().charge==0);
    neutral(s);assert(!s.commands().launch);
    launch(s,fake);seq=0;assert(hit(Part::Drain)==Receipt::Applied&&s.view().ballNumber==3);
    launch(s,fake);seq=0;assert(hit(Part::Drain)==Receipt::Applied&&s.view().phase==C::Phase::GameOver);
    const auto best=s.view().best;assert(s.restart()&&s.view().phase==C::Phase::Ready&&s.view().best==best&&s.view().score==0);
    assert(s.view().ballNumber==1&&s.view().targetMask==0&&s.view().laneMask==0&&s.view().visualReset==1);
    assert(!s.restart());
    std::cout<<"Pinball external contact event PASS: developer-only launch ack/pose, both actuators, all 16 contact types + drain, no duplicate or held-key/reentry score, exact bank/lane/flash state, focus and three-ball lifecycle; NO ball physics in runtime controller\n";
}
