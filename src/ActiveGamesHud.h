#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <optional>
#include <algorithm>
namespace Poker3D {
// Presentation only: fed exclusively by recipient views; never touches input or rules.
class ActiveGamesHud {
public:
    enum Slot : unsigned { Chess, Roulette1, Roulette2, Poker1, Poker2, Baccarat1, Baccarat2, Blackjack1, Blackjack2, Count };
    static constexpr double resultSeconds=10.0;
    struct ChessBoard {
        std::array<std::int8_t,64> cells{};
        int from=-1,to=-1;
        bool blackPerspective=false;
        constexpr int squareAt(int row,int file) const {
            return blackPerspective?row*8+7-file:(7-row)*8+file;
        }
        bool operator==(const ChessBoard&) const = default;
    };
    struct Entry { std::uint64_t resultId{},liveId{}; double resultAt{}; std::string live,result; std::optional<ChessBoard> liveBoard,resultBoard; };
    std::array<Entry,Count> entries{};
    void live(Slot slot,std::uint64_t id,std::string text) {
        auto& e=entries[slot];
        if(id && id<e.liveId)return;
        if(e.liveId!=id || text.empty())e.liveBoard.reset();
        e.liveId=id;e.live=id>e.resultId?std::move(text):std::string{};
    }
    void finish(Slot slot,std::uint64_t id,std::string text,double now) {
        auto& e=entries[slot]; if(!id || id<=e.resultId || text.empty()) return;
        e.resultId=id;e.resultAt=now;e.result=std::move(text);e.resultBoard.reset();
        if(e.liveId<=id){e.liveId=0;e.live.clear();e.liveBoard.reset();}
    }
    void clear(Slot slot){entries[slot]={};}
    bool hasResult(Slot slot,double now) const {
        const auto& e=entries[slot];return e.resultId && now-e.resultAt<resultSeconds;
    }
    const std::string& text(Slot slot,double now) const {
        const auto& e=entries[slot];
        if(hasResult(slot,now)) return e.result;
        return e.live;
    }
    // A new live hand and the preceding ten-second result both remain
    // visible, rather than one replacing or delaying the other.
    static std::string resultBody(std::string_view s) {
        const auto colon=s.find(": ");return std::string(colon==std::string_view::npos?s:s.substr(colon+2));
    }
    std::string display(Slot slot,double now) const {
        const auto& e=entries[slot];if(e.live.empty())return text(slot,now);
        if(!hasResult(slot,now))return e.live;
        return e.live+"\nLast: "+resultBody(e.result);
    }
    void chessBoard(std::uint64_t id,const ChessBoard& board,bool result) {
        auto& e=entries[Chess];
        if(std::any_of(board.cells.begin(),board.cells.end(),[](auto p){return p<-6 || p>6;}))return;
        if(result){if(e.resultId==id)e.resultBoard=board;}
        else if(e.liveId==id&&!e.live.empty())e.liveBoard=board;
    }
    std::optional<ChessBoard> chessBoard(double now) const {
        const auto& e=entries[Chess];
        if(!e.live.empty())return e.liveBoard;
        return hasResult(Chess,now)?e.resultBoard:std::nullopt;
    }
};
}
