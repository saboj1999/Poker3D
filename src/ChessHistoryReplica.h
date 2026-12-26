#pragma once
#include "ChessWire.h"

namespace chess {
// History packets and board snapshots share one reliable, ordered Steam
// stream. Archive replay also validates move semantics and board identity.
class HistoryReplica {
    std::uint32_t match_{};
    Position replay_;
    std::vector<Move> moves_;
    static bool matches(const Position& p,const RoomState& state) {
        return p.board==state.board && p.whiteToMove==state.whiteToMove &&
            p.lastMove.from==state.lastMove.from && p.lastMove.to==state.lastMove.to &&
            p.lastMove.promotion==state.lastMove.promotion && p.outcome()==state.outcome;
    }
public:
    void observe(const RoomState& s) {
        if(s.match<=match_)return;
        match_=s.match;
        moves_.clear();
        replay_.reset();
    }
    bool accept(const wire::HistoryChunk& chunk,const RoomState& s) {
        if(!match_ || chunk.match!=match_ || s.match!=match_ || chunk.first!=moves_.size() ||
           chunk.moves.empty() || chunk.moves.size()>wire::historyMovesPerPacket ||
           moves_.size()>s.plyCount || chunk.moves.size()>s.plyCount-moves_.size())return false;
        auto staged=replay_;
        std::array<Move,wire::historyMovesPerPacket> verified{};
        std::size_t i=0;
        for(const auto m:chunk.moves) {
            if(!wire::validMove(m) || !staged.play(m))return false;
            if(staged.lastMove.promotion!=m.promotion)return false;
            verified[i++]=staged.lastMove;
        }
        if(moves_.size()+i==s.plyCount && !matches(staged,s))return false;
        moves_.insert(moves_.end(),verified.data(),verified.data()+i);
        replay_=std::move(staged);
        return true;
    }
    std::optional<std::span<const Move>> history(const RoomState& s)const {
        if(!match_ || s.match!=match_ || s.plyCount!=moves_.size() || !matches(replay_,s))return {};
        return std::span<const Move>{moves_};
    }
};

}
