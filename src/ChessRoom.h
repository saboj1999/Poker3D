#pragma once
#include "ChessRules.h"
#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace chess {
using Player=std::uint32_t; // 0 = no player, 1..4 correspond to admitted room slots
constexpr unsigned roomCapacity=4;
// At most 96 pawn moves and 30 captures reset the automatic 100-ply
// rule. Counting even overlapping resets separately, 127*100 is below 16384.
constexpr unsigned maxHistoryPly=16384;
enum class Phase : std::uint8_t { Waiting,Playing,Finished };
enum class Finish : std::uint8_t { None,Rules,WhiteDisconnected,BlackDisconnected };
struct RoomState {
    std::array<Player,2> participants{}, seats{};
    std::uint32_t match{}, revision{};
    std::uint16_t plyCount{};
    bool whiteToMove=true;
    std::array<std::int8_t,64> board{};
    Move lastMove{};
    Phase phase=Phase::Waiting;
    Finish finish=Finish::None;
    Outcome outcome=Outcome::Ongoing;
    int checkSquare=-1;
    std::uint8_t rematchMask{};
    std::array<std::uint64_t,64> legal{};
};
inline constexpr bool validPlayer(Player p) {return p>=1 && p<=roomCapacity;}
inline std::optional<int> colorOf(const std::array<Player,2>& mapping,Player p) {
    if(!validPlayer(p))return {};
    if(mapping[0]==p)return 0;
    if(mapping[1]==p)return 1;
    return {};
}
class Room {
    Position position_{};
    std::vector<Move> moves_;
    RoomState state_{};
    void publish(bool positionChanged) {
        ++state_.revision;
        if(!positionChanged)return;
        state_.whiteToMove=position_.whiteToMove;
        state_.board=position_.board;
        state_.lastMove=position_.lastMove;
        state_.plyCount=static_cast<std::uint16_t>(moves_.size());
        state_.outcome=position_.outcome();
        state_.checkSquare=position_.inCheck(state_.whiteToMove)?position_.kingSquare(state_.whiteToMove):-1;
        state_.legal.fill(0);
        if(state_.phase==Phase::Playing) {
            for(Move m:position_.legalMoves())
                state_.legal[static_cast<unsigned>(m.from)]|=1ULL<<m.to;
        }
    }
    void reset(bool retain) {
        auto occupants=state_.seats;
        // If one peer departed, the table is open again when the remaining
        // peer asks to clear the result. Keep their chair/color only.
        const auto match=state_.match+1;
        const auto revision=state_.revision;
        state_=RoomState{};
        position_=Position{};
        moves_.clear();
        state_.match=match;
        state_.revision=revision;
        if(retain)state_.participants=state_.seats=occupants;
        if(state_.participants[0] && state_.participants[1])state_.phase=Phase::Playing;
        publish(true);
    }
public:
    Room(){reset(false);}
    const RoomState& state()const{return state_;}
    const Position& position()const{return position_;}
    std::optional<std::span<const Move>> history()const{return std::span<const Move>{moves_};}
    std::optional<int> seat(Player p)const{return colorOf(state_.seats,p);}
    bool sit(Player player,int color) {
        if(!validPlayer(player) || color<0 || color>1 || seat(player)) return false;
        auto& owner=state_.participants[static_cast<unsigned>(color)];
        const auto reserved=colorOf(state_.participants,player);
        if((reserved && *reserved!=color) || (owner && owner!=player) ||
           (state_.phase!=Phase::Waiting && !owner))return false;
        owner=player;
        state_.seats[static_cast<unsigned>(color)]=player;
        const bool start=state_.phase==Phase::Waiting && state_.seats[0] && state_.seats[1];
        if(start)state_.phase=Phase::Playing;
        publish(start);
        return true;
    }
    bool stand(Player p) {
        const auto chair=seat(p);
        if(!chair)return false;
        state_.seats[static_cast<unsigned>(*chair)]=0;
        if(state_.phase==Phase::Waiting)state_.participants[static_cast<unsigned>(*chair)]=0;
        state_.rematchMask=static_cast<std::uint8_t>(state_.rematchMask & ~(1u<<*chair));
        publish(false);
        return true;
    }
    bool disconnect(Player p) {
        const auto side=colorOf(state_.participants,p);
        if(!side)return false;
        const auto i=static_cast<unsigned>(*side);
        state_.seats[i]=state_.participants[i]=0;
        state_.rematchMask=static_cast<std::uint8_t>(state_.rematchMask & ~(1u<<i));
        if(!state_.participants[1u-i]) {reset(false);return true;}
        if(state_.phase==Phase::Playing) {
            state_.phase=Phase::Finished;
            state_.finish=i==0?Finish::WhiteDisconnected:Finish::BlackDisconnected;
            state_.legal.fill(0);
        }
        publish(false);
        return true;
    }
    bool move(Player p,std::uint32_t match,std::uint32_t revision,Move m) {
        const auto chair=seat(p);
        if(state_.phase!=Phase::Playing || match!=state_.match || revision!=state_.revision ||
           !chair || *chair!=(state_.whiteToMove?0:1) || !position_.play(m)) return false;
        moves_.push_back(position_.lastMove);
        if(position_.outcome()!=Outcome::Ongoing) {state_.phase=Phase::Finished;state_.finish=Finish::Rules;}
        publish(true);
        return true;
    }
    bool rematch(Player p,std::uint32_t match) {
        const auto chair=seat(p);
        if(state_.phase!=Phase::Finished || match!=state_.match || !chair || (state_.rematchMask & (1u<<*chair)))return false;
        state_.rematchMask=static_cast<std::uint8_t>(state_.rematchMask | (1u<<*chair));
        if(state_.rematchMask==3 || !state_.participants[0] || !state_.participants[1])reset(true);
        else publish(false);
        return true;
    }
};
}
