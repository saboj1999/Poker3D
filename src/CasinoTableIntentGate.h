#pragma once
#include <array>
#include <cstdint>
#include <limits>

namespace Poker3D::CasinoTable {
enum class Game : std::uint8_t { Baccarat=1, Blackjack=2 };
struct Key {
    Game game{};
    std::uint16_t table{};
    constexpr bool valid() const { return table<2 && (game==Game::Baccarat || game==Game::Blackjack); }
    friend constexpr bool operator==(Key,Key)=default;
};
using Serial=std::uint64_t;
inline constexpr unsigned roomCapacity=4;

class PeerSessions {
    std::array<Serial,roomCapacity> active_{};
    Serial last_{};
    Serial ceiling_=std::numeric_limits<Serial>::max();
public:
    // Default preserves every existing table session; a private multi-machine
    // host may assign disjoint authenticated generation namespaces.
    explicit PeerSessions(Serial seed=0,Serial ceiling=std::numeric_limits<Serial>::max())
        :last_(seed),ceiling_(ceiling){}
    // Called after transport authentication, once per new connection, including host slot 0.
    Serial begin(unsigned slot) {
        if(slot>=active_.size() || active_[slot] || last_>=ceiling_) return 0;
        return active_[slot]=++last_;
    }
    Serial generation(unsigned slot) const { return slot<active_.size()?active_[slot]:0; }
    bool active(unsigned slot,Serial generation) const { return generation && this->generation(slot)==generation; }
    bool depart(unsigned slot,Serial generation) {
        if(!active(slot,generation)) return false;
        active_[slot]=0;
        return true;
    }
};

struct SeatToken {
    Serial peerGeneration{}, seatGeneration{};
    explicit constexpr operator bool() const { return peerGeneration && seatGeneration; }
    friend constexpr bool operator==(SeatToken,SeatToken)=default;
};
struct Stamp { Key key; Serial round; SeatToken seat; Serial sequence; };
enum class Result { Accepted, WrongTable, WrongRound, NoSeat, Replay, RuleRejected };

class IntentGate {
    struct Seat { SeatToken token{}; Serial sequence{}; };
    Key key_;
    std::array<Seat,roomCapacity> seats_{};
    Serial lastSeat_{};
public:
    explicit IntentGate(Key key):key_(key) {}
    // Seat proximity, occupancy across tables, and identity admission happen before claim.
    SeatToken claim(unsigned slot,const PeerSessions& peers) {
        const auto session=peers.generation(slot);
        if(!key_.valid() || !session) return {};
        auto& seat=seats_[slot];
        if(seat.token.peerGeneration==session) return seat.token;
        if(lastSeat_==std::numeric_limits<Serial>::max()) return {};
        seat={{session,++lastSeat_},0};
        return seat.token;
    }
    bool release(unsigned slot,SeatToken token) {
        if(slot>=seats_.size() || !token || seats_[slot].token!=token) return false;
        seats_[slot]={};
        return true;
    }
    // The authenticated actor is never obtained from the stamp. A sanctioned
    // action attempt consumes its sequence even if rules reject it: a delayed
    // replay must not become valid later in the same round (e.g. after a credit).
    // Host thread only; the callback may validate and apply one atomic rule action.
    template<class Action>
    Result apply(unsigned slot,const PeerSessions& peers,const Stamp& stamp,Serial currentRound,Action&& action) {
        if(!key_.valid() || stamp.key!=key_) return Result::WrongTable;
        if(!currentRound || stamp.round!=currentRound) return Result::WrongRound;
        if(!stamp.seat || !peers.active(slot,stamp.seat.peerGeneration)) return Result::NoSeat;
        auto& seat=seats_[slot];
        if(seat.token!=stamp.seat) return Result::NoSeat;
        if(!stamp.sequence || stamp.sequence<=seat.sequence) return Result::Replay;
        seat.sequence=stamp.sequence;
        return action()?Result::Accepted:Result::RuleRejected;
    }
};
}
