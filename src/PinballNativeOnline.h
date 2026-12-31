#pragma once
#include "PinballNativeEvents.h"
#include "PinballRoomWire.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>

namespace Poker3D::PinballNativeOnline {
namespace N=PinballNativeEvents;
namespace R=PinballRoom;
namespace W=PinballRoomWire;
namespace C=PinballMidnight;
inline constexpr std::uint64_t joinWindow=5000, inputLease=325, turnIdleTimeout=30000;
inline constexpr bool lobbyIntent(const R::Intent& i) {
    return (i.action==R::Action::Join || i.action==R::Action::Leave) &&
           !i.token.session && !i.token.turn && i.token.slot==R::noSeat && !i.controls && i.sequence;
}
class Authority {
public:
    explicit Authority(unsigned cabinet=0):cabinet_(cabinet){}
    const R::Snapshot& state()const{return host_.snapshot();}
    const C::View& nativeView()const{return native_.view();}
    unsigned queue()const{return waiting_;}
    bool holdsRole(unsigned slot)const {
        return R::maskContains(waiting_,slot) || (state().phase==R::Phase::Playing && R::maskContains(state().present,slot));
    }
    bool joinAllowed(unsigned seat)const {
        return R::validCabinet(cabinet_) && seat<R::seats && !R::maskContains(waiting_,seat) && state().phase!=R::Phase::Playing;
    }
    bool intent(unsigned slot,const R::Intent& i,bool permitted,std::uint64_t ms) {
        if(!R::validCabinet(cabinet_)||slot>=R::seats || !W::valid(i)) return false;
        if(lobbyIntent(i)){
            if(i.sequence<=lobbySequence_[slot]) return false;
            lobbySequence_[slot]=i.sequence;
            if(i.action==R::Action::Leave){removeWaiter(slot);host_.leave(slot);return true;}
            if(!permitted || !joinAllowed(slot)) return false;
            if(!waiting_)startAt_=ms+joinWindow;
            waiting_|=static_cast<std::uint8_t>(1u<<slot);
            return true;
        }
        // A previously admitted token is not a license after current host role/reach
        // is lost. Leave and neutralization remain safe even while being revoked.
        if(i.action==R::Action::Control && !permitted)return false;
        if(!host_.accept(slot,i))return false;
        if(i.action==R::Action::Neutralize) {
            native_.suspendInputs();lastControl_=0;
        } else if(i.action==R::Action::Control) {
            lastControl_=ms;
            if(i.controls!=0) lastEngaged_=ms;
        }
        return true;
    }
    void departure(unsigned slot) {
        if(slot>=R::seats)return;
        removeWaiter(slot);host_.leave(slot);lobbySequence_[slot]=0;
    }
    template<class Permitted> void tick(N::PhysicsPort* port,double dt,std::uint64_t ms,Permitted allowed) {
        for(unsigned i=0;i<R::seats;++i) {
            if((R::maskContains(waiting_,i)||R::maskContains(state().present,i))&&!allowed(i)) {
                removeWaiter(i);host_.leave(i);
            }
        }
        if(waiting_ && ms>=startAt_ && port && host_.start(waiting_,R::nextCabinetSession(cabinet_,state().session))) {
            waiting_=0;
        }
        auto token=host_.token();
        if(!token) {
            if(nativeTurn_) {native_.close();N::sync(port,native_);nativeTurn_.reset();}
            return;
        }
        if(!port)return;
        if(nativeTurn_!=token){
            if(!native_.resetForRoomBall())return;
            N::sync(port,native_);
            nativeTurn_=token;lastControl_=0;lastEngaged_=ms;
        }
        if(ms-lastEngaged_>=turnIdleTimeout) {
            host_.leave(token->slot);
            native_.close();N::sync(port,native_);nativeTurn_.reset();
            return;
        }
        if(!lastControl_ || ms-lastControl_>inputLease) {
            // Disarm an unlaunched charge, not a synthetic key-up launch.
            host_.neutralize();native_.suspendInputs();
        }
        native_.advanceInput(dt,host_.input());
        const auto count=native_.view().ballNumber;
        N::sync(port,native_,dt);
        if(count!=native_.view().ballNumber || native_.view().phase==C::Phase::GameOver) {
            host_.finishBall(*token,native_.view().score);
            native_.close();N::sync(port,native_);nativeTurn_.reset();
        }
    }
    std::optional<W::Frame> nextFrame() {
        const auto& r=state();
        if(r.phase==R::Phase::Idle || frameSequence_==(std::numeric_limits<std::uint32_t>::max)())return {};
        W::Frame out{};
        out.state=r;out.frameSequence=++frameSequence_;
        if(r.phase==R::Phase::Playing)
            out.visual=W::fromNative(nativeTurn_==host_.token()?native_.view():C::View{});
        return W::valid(out)?std::optional<W::Frame>{out}:std::nullopt;
    }
private:
    void removeWaiter(unsigned i){waiting_&=static_cast<std::uint8_t>(~(1u<<i));}
    unsigned cabinet_{};
    R::Host host_;
    N::Session native_;
    std::optional<R::Token> nativeTurn_;
    std::uint8_t waiting_{};
    std::array<std::uint32_t,R::seats> lobbySequence_{};
    std::uint32_t frameSequence_{};
    std::uint64_t startAt_{},lastControl_{},lastEngaged_{};
};
}
