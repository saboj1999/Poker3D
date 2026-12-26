#include "ChessRoom.h"
#include "ChessWire.h"
#include <cstdlib>
#include <iostream>
#define REQUIRE(expr) do{if(!(expr)){std::cerr<<"line "<<__LINE__<<": "<<#expr<<'\n';std::exit(1);}}while(false)
using namespace chess;
constexpr int square(char file,int rank){return (rank-1)*8+file-'a';}
static bool play(Room& room,Player player,Move m) {
    return room.move(player,room.state().match,room.state().revision,m);
}
int main(){
    Room r;
    REQUIRE(r.state().phase==Phase::Waiting);
    REQUIRE(r.sit(1,0)); REQUIRE(!r.sit(1,1)); REQUIRE(!r.sit(2,0));
    REQUIRE(r.stand(1)); REQUIRE(!r.state().participants[0]); REQUIRE(r.sit(1,0));
    REQUIRE(r.sit(2,1)); REQUIRE(r.state().phase==Phase::Playing);
    auto s=r.state();
    REQUIRE(s.legal[square('e',2)] & (1ULL<<square('e',4)));
    REQUIRE(!play(r,2,{square('e',7),square('e',5)}));
    REQUIRE(!play(r,1,{square('e',2),square('e',5)}));
    REQUIRE(r.stand(1)); REQUIRE(r.state().participants[0]==1 && r.state().seats[0]==0);
    REQUIRE(!r.sit(3,0)); REQUIRE(!play(r,1,{square('e',2),square('e',4)}));
    REQUIRE(r.sit(1,0)); REQUIRE(!r.move(1,s.match,s.revision,{square('e',2),square('e',4)}));
    REQUIRE(play(r,1,{square('f',2),square('f',3)}));
    REQUIRE(r.stand(1)); REQUIRE(play(r,2,{square('e',7),square('e',5)}));
    REQUIRE(r.state().whiteToMove && r.state().participants[0]==1 && !r.seat(1));
    REQUIRE(r.sit(1,0)); REQUIRE(play(r,1,{square('g',2),square('g',4)}));
    REQUIRE(r.stand(1)); REQUIRE(play(r,2,{square('d',8),square('h',4)}));
    s=r.state(); REQUIRE(s.phase==Phase::Finished && s.finish==Finish::Rules && s.outcome==Outcome::BlackWins);
    REQUIRE(s.checkSquare==square('e',1)); REQUIRE(s.legal[square('e',1)]==0);
    const auto packed=wire::encodeState(s);
    const auto restored=wire::decodeState(packed);
    REQUIRE(restored && restored->board==s.board && restored->revision==s.revision && restored->participants==s.participants);
    REQUIRE(!wire::decodeState(std::string_view(packed).substr(1)));
    REQUIRE(!wire::decodeState(packed+'X')); REQUIRE(!wire::decodeIntent(packed));
    REQUIRE(r.rematch(2,s.match)); REQUIRE(!r.rematch(2,s.match)); REQUIRE(!r.rematch(1,s.match));
    REQUIRE(r.sit(1,0)); REQUIRE(r.rematch(1,s.match)); REQUIRE(r.state().phase==Phase::Playing);
    REQUIRE(r.state().match!=s.match && r.state().participants==s.participants);
    REQUIRE(!r.move(1,s.match,r.state().revision,{square('f',2),square('f',3)}));
    REQUIRE(r.disconnect(2)); REQUIRE(r.state().finish==Finish::BlackDisconnected);
    REQUIRE(r.state().participants[1]==0 && !r.seat(2));
    REQUIRE(wire::decodeState(wire::encodeState(r.state())));
    REQUIRE(!r.sit(2,1)); REQUIRE(r.rematch(1,r.state().match)); REQUIRE(r.sit(2,1));
    s=r.state(); REQUIRE(r.disconnect(1)); REQUIRE(r.disconnect(2)); REQUIRE(r.state().phase==Phase::Waiting);
    REQUIRE(r.state().match>s.match && !r.state().participants[0] && !r.state().participants[1]);
    const wire::Intent intent{wire::Action::MovePiece,s.match,s.revision,3,0,{8,16}};
    const auto encoded=wire::encodeIntent(intent);
    auto decoded=wire::decodeIntent(encoded);
    REQUIRE(decoded && decoded->move.to==16 && decoded->sequence==3);
    REQUIRE(!wire::decodeIntent(std::string_view(encoded).substr(0,encoded.size()-1)));
    REQUIRE(!wire::decodeState(encoded));
    REQUIRE(Poker3D::Net::otherProtocol(std::string("P3D\x1B",4)+char(8)));
    std::cout<<"Chess room legality, reseating, away mate, disconnect/rematch and wire checks passed\n";
}
