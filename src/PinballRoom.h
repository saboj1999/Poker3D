#pragma once
#include "PinballContract.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace Poker3D::PinballRoom {
inline constexpr unsigned cabinetCount=4;
inline constexpr bool validCabinet(unsigned cabinet){return cabinet<cabinetCount;}
inline constexpr unsigned sessionCabinet(std::uint64_t session){
    return session?static_cast<unsigned>((session-1)%cabinetCount):cabinetCount;
}
inline constexpr std::uint64_t nextCabinetSession(unsigned cabinet,std::uint64_t previous){
    if(!validCabinet(cabinet))return 0;
    if(!previous)return cabinet+1u;
    if(sessionCabinet(previous)!=cabinet||previous>UINT64_MAX-cabinetCount)return 0;
    return previous+cabinetCount;
}
namespace C=Poker3D::PinballMidnight;
inline constexpr unsigned seats=4, noSeat=seats, balls=3, maxTurn=seats*balls;
inline constexpr unsigned seatMask=(1u<<seats)-1;
static_assert(C::ballsPerGame==balls);
inline constexpr std::uint32_t maxScore=C::scoreCap*balls;
enum class Phase : std::uint8_t { Idle,Playing,Complete };
struct Token {
    std::uint64_t session{};
    std::uint8_t turn{},slot=noSeat;
    bool operator==(const Token&) const = default;
};
struct Snapshot {
    std::uint64_t session{};
    std::uint32_t revision{};
    Phase phase{};
    std::uint8_t participants{},present{},turn{},active=noSeat;
    std::array<std::uint8_t,seats> finished{};
    std::array<std::uint32_t,seats> scores{};
    bool operator==(const Snapshot&) const = default;
    unsigned ballNumber() const {return turn ? (turn-1u)/seats+1u : 0u;}
};
enum class Action : std::uint8_t { Control=1,Leave=2,Join=3,Neutralize=4 };
struct Intent {Token token{};std::uint32_t sequence{};Action action=Action::Control;std::uint8_t controls{};};
inline constexpr bool maskContains(unsigned mask,unsigned seat) {
    return seat<seats && (mask&(1u<<seat))!=0;
}

class Host {
public:
    const Snapshot& snapshot() const {return state_;}
    std::optional<Token> token() const {
        if(state_.phase!=Phase::Playing) return {};
        return Token{state_.session,state_.turn,state_.active};
    }
    // ID supplied by the host and never reused within this room connection.
    // Freeze ordered membership at start, even if seats disconnect/reconnect.
    bool start(unsigned participantMask,std::uint64_t sessionID) {
        if(state_.phase==Phase::Playing || participantMask==0 || (participantMask&~seatMask)!=0 ||
           sessionID<=state_.session) return false;
        state_={};state_.session=sessionID;state_.revision=1;
        state_.participants=state_.present=static_cast<std::uint8_t>(participantMask);
        chooseAfter(0);
        return true;
    }
    // The native machine reports a score for this one ball, never a peer.
    // Consume a token before switching physics; duplicates cannot credit twice.
    bool finishBall(Token supplied,std::uint32_t nativeScore) {
        if(token()!=supplied || nativeScore>C::scoreCap) return false;
        state_.scores[supplied.slot]+=nativeScore;
        ++state_.finished[supplied.slot];++state_.revision;
        chooseAfter(supplied.turn);
        return true;
    }
    bool leave(unsigned slot) {
        if(state_.phase!=Phase::Playing || !maskContains(state_.present,slot)) return false;
        state_.present&=static_cast<std::uint8_t>(~(1u<<slot));++state_.revision;
        // Already banked scores remain visible. No score for a disconnected
        // in-flight ball; no wait, reclaim, or backfill for this session.
        if(state_.active==slot) chooseAfter(state_.turn);
        return true;
    }
    bool accept(unsigned authenticatedSlot,const Intent& i) {
        if(authenticatedSlot>=seats || i.token.slot!=authenticatedSlot || !i.sequence ||
           i.token.session!=state_.session || i.token.turn!=state_.turn ||
           state_.phase!=Phase::Playing) return false;
        if(i.action==Action::Leave) return i.controls==0 && leave(authenticatedSlot);
        if((i.action!=Action::Control && i.action!=Action::Neutralize) || i.controls>7 ||
           (i.action==Action::Neutralize && i.controls!=0) || token()!=i.token ||
           i.sequence<=lastSequence_) return false;
        lastSequence_=i.sequence;controls_=i.controls;
        return true;
    }
    // Pair with native suspendInputs() on a stalled/blurred control stream,
    // before advancing the native body, so a timeout is not a plunger release.
    void neutralize() {controls_=0;}
    C::Input input() const {return {(controls_&1)!=0,(controls_&2)!=0,(controls_&4)!=0};}
private:
    void chooseAfter(unsigned ordinal) {
        controls_=0;lastSequence_=0;
        for(unsigned i=ordinal+1;i<=maxTurn;++i) {
            const auto slot=(i-1u)%seats;
            if(!maskContains(state_.present,slot)) continue;
            state_.turn=static_cast<std::uint8_t>(i);
            state_.active=static_cast<std::uint8_t>(slot);state_.phase=Phase::Playing;
            return;
        }
        state_.active=noSeat;state_.phase=Phase::Complete;
    }
    Snapshot state_{};
    std::uint32_t lastSequence_{};
    std::uint8_t controls_{};
};
}
