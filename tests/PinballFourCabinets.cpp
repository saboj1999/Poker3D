#include "PinballNativeOnline.h"
#include <cassert>
#include <iostream>
namespace R=Poker3D::PinballRoom;
namespace W=Poker3D::PinballRoomWire;
namespace O=Poker3D::PinballNativeOnline;
namespace N=Poker3D::PinballNativeEvents;
struct Port final:N::PhysicsPort{
    unsigned number;bool drain{};unsigned launches{};
    explicit Port(unsigned n):number(n){}
    void update(N::Commands c,double elapsed,N::Session& s)override{
        if(!c.active||elapsed<=0)return;
        if(c.launch){++launches;assert(s.acknowledgeLaunch(c.stamp,c.launch->sequence)==N::Receipt::Applied);}
        if(drain&&s.view().phase==N::Phase::Playing){
            drain=false;
            for(unsigned i=0;i<=number;++i)
                assert(s.contact({c.stamp,i+1,i<3?N::Part::TopLane:N::Part::PopBumper,i%3,N::Edge::Begin})==N::Receipt::Applied);
            assert(s.contact({c.stamp,5,N::Part::Drain,0,N::Edge::Begin})==N::Receipt::Applied);
        }
    }
};
int main(){
    static_assert(W::cabinetCount==4&&R::nextCabinetSession(3,4)==8);
    static_assert(!R::nextCabinetSession(1,1)&&!R::nextCabinetSession(4,0)&&!R::nextCabinetSession(2,UINT64_MAX));
    std::array<O::Authority,4> host{O::Authority(0),O::Authority(1),O::Authority(2),O::Authority(3)};
    std::array<Port,4> ports{Port(0),Port(1),Port(2),Port(3)};
    W::IntentGate gate;W::CabinetGuest observer;
    std::array<std::optional<unsigned>,4> current{};
    constexpr auto allowed=[](unsigned){return true;};
    const auto raw=[&](unsigned actor,W::TaggedIntent x,unsigned time){
        const auto wire=W::encodeTaggedIntent(x);
        assert(wire.size()==W::taggedIntentBytes&&W::intentFamily(wire)&&!W::frameFamily(wire));
        assert(!W::decodeIntent(wire)&&!W::decodeTaggedIntent(wire.substr(0,wire.size()-1)));
        auto rx=W::decodeTaggedIntent(wire);assert(rx);
        if(!gate.admit(actor,*rx,current[actor]))return false;
        if(!host[rx->cabinet].intent(actor,rx->intent,true,time))return false;
        if(x.intent.action==R::Action::Join)current[actor]=x.cabinet;
        if(x.intent.action==R::Action::Leave)current[actor].reset();
        return true;
    };
    const auto control=[&](unsigned p,unsigned seq,unsigned controls,unsigned t){
        const auto& s=host[p].state();
        return raw(p,{p,{{s.session,s.turn,static_cast<std::uint8_t>(p)},seq,R::Action::Control,static_cast<std::uint8_t>(controls)}},t);
    };
    assert(!O::Authority(4).intent(0,{{},1,R::Action::Join,0},true,0));
    for(unsigned p=0;p<4;++p){assert(raw(p,{p,{{},1,R::Action::Join,0}},500));}
    assert(!raw(0,{1,{{},2,R::Action::Join,0}},501));
    const auto tickAll=[&](unsigned t){for(unsigned i=0;i<4;++i)host[i].tick(&ports[i],.05,t,allowed);};
    tickAll(5500);
    for(unsigned p=0;p<4;++p){
        auto& a=host[p];assert(a.state().session==p+1&&a.state().participants==(1u<<p));
        assert(control(p,3,0,5510));
    }
    tickAll(5510);
    for(unsigned p=0;p<4;++p)assert(control(p,4,1,5520));
    tickAll(5520);
    assert(!raw(0,{0,{{1,1,0},4,R::Action::Control,0}},5521)); // duplicate
    auto foreign=W::encodeTaggedIntent({0,{{1,1,0},8,R::Action::Control,1}});
    foreign[5]=1;assert(!W::decodeTaggedIntent(foreign)); // valid session, altered tag
    auto crossPeer=W::encodeTaggedIntent({2,{{3,3,2},9,R::Action::Control,1}});
    assert(!gate.admit(1,*W::decodeTaggedIntent(crossPeer),current[1]));
    std::array<W::TaggedFrame,4> first{};
    for(unsigned p=0;p<4;++p){
        assert(control(p,5,0,5530));ports[p].drain=true;
        first[p]={p,*host[p].nextFrame()};
    }
    tickAll(5530);
    for(unsigned p:{2u,0u,3u,1u}){
        const auto after=W::TaggedFrame{p,*host[p].nextFrame()};
        const auto wire=W::encodeTaggedFrame(after);
        assert(wire.size()==W::taggedFrameBytes&&W::frameFamily(wire)&&!W::intentFamily(wire));
        assert(!W::decodeFrame(wire)&&!W::decodeTaggedFrame(wire+char(0)));
        auto rx=W::decodeTaggedFrame(wire);assert(rx&&observer.receive(*rx));
        assert(!observer.receive(first[p])&&!observer.receive(*rx));
        auto modified=wire;modified[5]=static_cast<char>((p+1)%4);assert(!W::decodeTaggedFrame(modified));
        modified[5]=4;assert(!W::decodeTaggedFrame(modified));
        assert(ports[p].launches==1&&host[p].state().finished[p]==1&&host[p].state().scores[p]>0);
        for(unsigned other=0;other<4;++other)if(other!=p)assert(!host[p].state().scores[other]);
    }
    for(unsigned p=0;p<4;++p)assert(observer.frame(p)&&observer.frame(p)->state.session==p+1);
    const auto old1=observer.frame(1);
    assert(raw(0,{0,{{},6,R::Action::Leave,0}},5540));
    assert(!raw(0,{3,{{},5,R::Action::Join,0}},5541));
    assert(raw(0,{0,{{},7,R::Action::Join,0}},5542));tickAll(10542);
    assert(host[0].state().session==5&&host[1].state().session==2);
    assert(observer.receive({0,*host[0].nextFrame()}));
    assert(!observer.receive(first[0])&&observer.frame(1)==old1&&!observer.frame(9));
    gate.reset(0);observer.reset();for(unsigned p=0;p<4;++p)assert(!observer.frame(p));
    std::cout<<"Pinball four cabinets PASS: interleaved native-event fixtures, four simultaneous scores, cabinet/session binding, actor and exclusive membership, rematch/replay and packet bounds.\n";
}
