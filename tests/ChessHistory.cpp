#include "ChessHistoryReplica.h"
#include <cstdlib>
#include <iostream>
#include <random>
using namespace chess;
#define REQUIRE(expr) do{if(!(expr)){std::cerr<<"line "<<__LINE__<<": "<<#expr<<'\n';return 1;}}while(false)
static bool play(Room& r,Move m) {
    return r.move(r.state().whiteToMove?1u:2u,r.state().match,r.state().revision,m);
}
int main() {
    Room room;
    REQUIRE(room.history() && room.history()->empty());
    REQUIRE(room.sit(1,0) && room.sit(2,1));
    REQUIRE(!play(room,{12,36}) && room.history()->empty());
    REQUIRE(play(room,{13,21,Piece::Knight})); // non-promotion canonicalized
    REQUIRE(room.history()->front().promotion==Piece::Queen);
    REQUIRE(play(room,{52,36}));
    REQUIRE(play(room,{14,30}));
    REQUIRE(room.stand(1));
    REQUIRE(play(room,{59,31}));
    REQUIRE(room.state().outcome==Outcome::BlackWins && room.state().plyCount==4);
    const auto mate=*room.history();
    const auto boardPacket=wire::encodeState(room.state());
    const auto board=wire::decodeState(boardPacket);
    REQUIRE(board && board->plyCount==mate.size() && board->outcome==Outcome::BlackWins);
    HistoryReplica late;
    REQUIRE(!late.history(*board));
    late.observe(*board);
    REQUIRE(!late.history(*board));
    const auto first=wire::decodeHistory(wire::encodeHistory(board->match,0,mate.first(2)));
    const auto second=wire::decodeHistory(wire::encodeHistory(board->match,2,mate.subspan(2)));
    REQUIRE(first && second && !late.accept(*second,*board));
    auto forged=*first; forged.moves.back()={52,28};
    REQUIRE(!late.accept(forged,*board) && late.accept(*first,*board));
    REQUIRE(!late.accept(*first,*board) && !late.history(*board));
    auto wrongBoard=*board; wrongBoard.board[12]=6;
    REQUIRE(!late.accept(*second,wrongBoard));
    REQUIRE(late.accept(*second,*board) && late.history(*board));
    REQUIRE(late.history(*board)->back().to==31);
    REQUIRE(room.sit(1,0) && room.rematch(1,board->match) && room.rematch(2,board->match));
    late.observe(room.state());
    REQUIRE(!late.accept(*first,room.state()) && late.history(room.state())->empty());
    REQUIRE(!late.history(*board));
    // Watch a randomly varied game long enough to cross the real packet boundary.
    std::mt19937 rng(1739u);
    Room longGame;
    for(unsigned i=0;i<64 && longGame.state().plyCount<120;++i) {
        longGame=Room{};
        REQUIRE(longGame.sit(1,0) && longGame.sit(2,1));
        for(unsigned n=0;n<120 && longGame.state().phase==Phase::Playing;++n) {
            const auto choices=longGame.position().legalMoves();
            REQUIRE(!choices.empty() && play(longGame,choices[rng()%choices.size()]));
        }
    }
    REQUIRE(longGame.state().plyCount==120);
    const auto longHistory=*longGame.history();
    const auto complete=longGame.state();
    HistoryReplica newcomer;
    newcomer.observe(complete);
    REQUIRE(wire::encodeHistory(complete.match,0,longHistory.first(81)).empty());
    REQUIRE(wire::encodeHistory(complete.match,maxHistoryPly-1,longHistory.first(2)).empty());
    auto a=wire::encodeHistory(complete.match,0,longHistory.first(80));
    auto b=wire::encodeHistory(complete.match,80,longHistory.subspan(80));
    REQUIRE(a.size()<=wire::packetBound && b.size()<=wire::packetBound);
    REQUIRE(!wire::decodeHistory(a.substr(0,a.size()-1)));
    REQUIRE(!wire::decodeState(a) && !wire::decodeIntent(a) && wire::family(a));
    REQUIRE(newcomer.accept(*wire::decodeHistory(a),complete) && !newcomer.history(complete));
    REQUIRE(newcomer.accept(*wire::decodeHistory(b),complete) && newcomer.history(complete)->size()==120);
    REQUIRE(newcomer.history(complete)->back().to==complete.lastMove.to);
    std::cout<<"PGN history PASS: accepted canonical moves, away result, late two-chunk replay, match reset, malformed/stale/gapped and conflicting state rejection\n";
}
