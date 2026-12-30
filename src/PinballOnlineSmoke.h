#pragma once
#include "PinballCalderaPort.h"
#include "PinballNativeOnline.h"
#include "PinballPresentation.h"
#include "PokerSteam.h"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace Poker3D::PinballOnlineSmoke {
template<class Draw,class NativeUpdate>
void run(PinballCaldera::Port& port, Draw draw, NativeUpdate update){
    namespace R=PinballRoom;
    namespace W=PinballRoomWire;
    namespace P=PinballPlacement;
    namespace C=PinballMidnight;
    using namespace std::chrono_literals;
    const auto require=[](bool good,const char* s){if(!good)throw std::runtime_error(s);};
    HSteamNetConnection handle{};
    auto host=Net::SteamRoom::hiddenCardHost(handle);
    auto guest=Net::SteamRoom::hiddenCardClient(handle);
    require(bool(host)&&bool(guest),"Pinball smoke: Steam local pair unavailable.");
    constexpr unsigned cabinet=2;
    const auto origin=P::onlineOrigins[cabinet];
    const auto at=P::standAt(origin);
    const Net::Pose pose{at.x,at.y,at.z,glm::pi<float>(),0.f,0,true,{},{},0,Net::PoseScene::Interior};
    host->setPoseAdmission([&](unsigned slot,Net::Pose,Net::Pose next) {
        return slot==1 && next.active && next.scene==Net::PoseScene::Interior &&
            P::approach(true,{next.x,next.y,next.z},{0,0,-1},origin);
    });
    PinballNativeOnline::Authority authority{cabinet};
    W::CabinetGuest replica;
    std::uint64_t ms=1000;
    unsigned acceptedGuestJoins=0,acceptedGuestControls=0,draws=0;
    host->setTableHandlers([&](unsigned peer,std::string_view packet){
        if(auto i=W::decodeTaggedIntent(packet);i&&i->cabinet==cabinet) {
            const auto& p=host->poses()[peer];
            const bool valid=peer==1 && p.active && p.scene==Net::PoseScene::Interior &&
                P::approach(true,{p.x,p.y,p.z},{0,0,-1},origin);
            if(authority.intent(peer,i->intent,valid,ms)) {
                if(i->intent.action==R::Action::Join)++acceptedGuestJoins;
                if(i->intent.action==R::Action::Control)++acceptedGuestControls;
            }
        }
    },{});
    guest->setTableHandlers({},[&](std::string_view packet){
        if(auto f=W::decodeTaggedFrame(packet)) replica.receive(*f);
    });
    const auto pump=[&]{
        guest->tick(.035f,pose);
        host->tick(.035f,pose);
    };
    for(unsigned i=0;i<40 && (!host->peerReady(1)||guest->slot()!=1);++i){
        pump();std::this_thread::sleep_for(4ms);
    }
    require(host->peerReady(1)&&guest->slot()==1,"Pinball smoke: guest not admitted.");
    for(unsigned i=0;i<10;++i){pump();std::this_thread::sleep_for(3ms);}
    require(host->poses()[1].active,"Pinball smoke: guest position was not admitted.");
    const R::Intent join{{},1,R::Action::Join,0};
    require(authority.intent(0,join,true,ms)&&guest->sendTableIntent(W::encodeTaggedIntent({cabinet,join})),
        "Pinball smoke: local/guest join submission failed.");
    for(unsigned i=0;i<30&&!acceptedGuestJoins;++i){pump();std::this_thread::sleep_for(3ms);}
    require(acceptedGuestJoins==1&&authority.queue()==3,"Pinball smoke: host did not accept both authenticated players.");
    ms+=PinballNativeOnline::joinWindow;
    const auto step=[&](bool show=false){
        pump();
        authority.tick(&port,1./60.,ms,[&](unsigned peer){return host->peerReady(peer);});
        if(auto f=authority.nextFrame()) {
            require(host->sendTableState(1,W::encodeTaggedFrame({cabinet,*f})),"Pinball smoke: host did not send frame.");
        }
        // The already-live transport is pumped exactly on the next turn tick.
        std::this_thread::sleep_for(17ms);
        update();
        if(show && replica.frame(cabinet)){draw(W::toNative(*replica.frame(cabinet)),replica.frame(cabinet)->state);++draws;}
        ms+=17;
    };
    step();
    require(authority.state().active==0,"Pinball smoke: first slot was not active.");
    std::uint32_t seq=2;
    const auto control=[&](unsigned bits){
        const auto& v=authority.state();
        require(authority.intent(0,{{v.session,v.turn,0},++seq,R::Action::Control,static_cast<std::uint8_t>(bits)},true,ms),
            "Pinball smoke: host input refused.");
    };
    control(0);step();
    for(unsigned i=0;i<48;++i){if(i%5==0)control(1);step(i%12==0);}
    control(0);step(true);
    require(port.currentBallPosition().has_value(),"Pinball smoke: host native release did not produce a real sphere.");
    float rear=0.f;bool guestSawLiveBall=false;unsigned retries=0;
    for(unsigned i=0;i<1800 && authority.state().active==0;++i) {
        const auto& native=authority.nativeView();
        if(native.phase==C::Phase::Ready && native.ballPoseValid && native.ball.s<.075 && native.ball.s>.054 && native.ball.x>.252 && native.ball.x<.283){
            require(++retries<=3,"Pinball smoke: repeated physical shooter return");
            const auto body=port.currentBallId();control(0);step();
            for(unsigned j=0;j<48;++j){if(j%5==0)control(1);step();}
            control(0);step(true);
            require(port.currentBallId()==body&&authority.nativeView().phase==C::Phase::Playing,
                "Pinball smoke: same-body online retry failed.");
        }
        if(auto p=port.currentBallPosition())rear=std::max(rear,static_cast<float>(PinballCaldera::sample(*p,origin).xy.s));
        if(replica.frame(cabinet) && replica.frame(cabinet)->visual.ballPoseValid &&
           replica.frame(cabinet)->visual.phase==C::Phase::Playing)guestSawLiveBall=true;
        if(i%5==0)control(0);
        step(i%25==0);
    }
    require(rear>.65f && authority.state().finished[0]==1 && authority.state().scores[0]>0 &&
        authority.state().active==1 && guestSawLiveBall,
        "Pinball smoke: missing native traversal/drain/score/handoff or guest-visible ball.");
    for(unsigned i=0;i<3;++i)step(true);
    require(replica.frame(cabinet) && replica.frame(cabinet)->state.active==1 &&
        replica.frame(cabinet)->state.scores[0]==authority.state().scores[0],
        "Pinball smoke: guest did not see handoff and native score.");
    const auto& v=authority.state();
    const R::Token token{v.session,v.turn,1};
    require(guest->sendTableIntent(W::encodeTaggedIntent({cabinet,{token,2,R::Action::Control,0}})),
        "Pinball smoke: guest neutral input send failed.");
    for(unsigned i=0;i<4;++i)step();
    require(guest->sendTableIntent(W::encodeTaggedIntent({cabinet,{token,3,R::Action::Control,6}})),
        "Pinball smoke: guest paddles input send failed.");
    for(unsigned i=0;i<12;++i)step(i==11);
    const auto paddles=port.paddleAngles();
    require(acceptedGuestControls==2 && replica.frame(cabinet) && draws>2 &&
        std::abs(paddles[0]-C::upAngles[0])<.02 && std::abs(paddles[1]-C::upAngles[1])<.02 &&
        std::abs(replica.frame(cabinet)->visual.left-C::upAngles[0])<.02,
        "Pinball smoke: guest controls or sampled native paddles were not replicated.");
    std::cout<<"Online Pinball native PASS: real Steam host/guest, native sphere reach/drain, banked score "
             <<authority.state().scores[0]<<", guest handoff at cabinet 3, paddles and "<<draws<<" native draws.\n";
}
}
