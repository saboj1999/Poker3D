#include "../src/ChessRules.h"
#include <iostream>
#include <stdexcept>
#include <string_view>
using namespace chess;
void check(bool ok,const char* label) { if (!ok) throw std::runtime_error(label); }
int sq(std::string_view s) { return (s[1]-'1')*8+s[0]-'a'; }
Move uci(std::string_view m) {
    return {sq(m.substr(0,2)),sq(m.substr(2,2)),m.size()>4 ? Piece::Knight : Piece::Queen};
}
void play(Position& p,std::string_view m) { check(p.play(uci(m)),"rejected legal move"); }
Position fen(std::string_view f,bool white=true,std::uint8_t rights=0,int ep=-1,unsigned clock=0) {
    Position p;
    p.board.fill(0);
    int rank=7,file=0;
    for(char c:f) {
        if(c=='/') { --rank; file=0; }
        else if(c>='1' && c<='8') file+=c-'0';
        else {
            const bool w=c>='A'&&c<='Z';
            const int piece=static_cast<int>(std::string_view(" pnbrqk").find(w?static_cast<char>(c-'A'+'a'):c));
            p.board[static_cast<std::size_t>(rank*8+file++)]=static_cast<std::int8_t>(w?piece:-piece);
        }
    }
    p.whiteToMove=white;p.castling=rights;p.enPassant=ep;p.halfmoveClock=clock;
    p.resetHistory();
    return p;
}
int at(const Position& p,std::string_view s) {return p.board[static_cast<std::size_t>(sq(s))];}
std::uint64_t perft(const Position& p,int depth) {
    if(depth==0) return 1;
    const auto moves=p.legalMoves();
    if(depth==1) return moves.size();
    std::uint64_t sum=0;
    for(Move m:moves) {
        auto next=p;
        check(next.play(m),"enumerated move rejected");
        sum+=perft(next,depth-1);
    }
    return sum;
}
int main() {
    try {
        Position p;
        check(perft(p,1)==20 && perft(p,2)==400 && perft(p,3)==8902 && perft(p,4)==197281,"start perft");
        auto k=fen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R",true,15);
        check(perft(k,1)==48 && perft(k,2)==2039 && perft(k,3)==97862,"Kiwipete perft");
        auto e=fen("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8");
        check(perft(e,1)==14 && perft(e,2)==191 && perft(e,3)==2812 && perft(e,4)==43238,"endgame perft");
        check(!p.play({-1,126})&&!p.play(uci("e7e5"))&&!p.play(uci("e1g1"))&&p.lastMove.from==-1&&p.whiteToMove,"invalid move");
        check(p.legalMovesFrom(sq("e2")).size()==2&&p.legalMovesFrom(sq("e7")).empty(),"highlights");
        play(p,"f2f3");play(p,"e7e5");play(p,"g2g4");play(p,"d8h4");
        check(p.inCheck(true)&&p.kingSquare(true)==sq("e1")&&p.lastMove.to==sq("h4")&&
              p.outcome()==Outcome::BlackWins&&!p.play(uci("e2e4")),"mate and last move");
        p=fen("r3k2r/8/8/8/8/8/8/R3K2R",true,15);play(p,"e1g1");play(p,"e8c8");
        check(at(p,"g1")==6&&at(p,"f1")==4&&at(p,"c8")==-6&&at(p,"d8")==-4&&!p.castling,"castle pieces");
        p=fen("4kr2/8/8/8/8/8/8/R3K2R",true,3);
        check(!p.play(uci("e1g1")),"castle through check");play(p,"e1c1");
        p=fen("r3k2r/8/8/8/8/8/8/R3K2R",true,15);play(p,"a1a8");
        check(p.castling==(Position::WhiteShort|Position::BlackShort),"captured rook rights");
        p.reset();play(p,"e2e4");play(p,"a7a6");play(p,"e4e5");play(p,"d7d5");play(p,"e5d6");
        check(at(p,"d5")==0&&at(p,"d6")==1&&p.enPassant==-1,"en passant");
        p=fen("8/8/8/r4pPK/8/4k3/8/8",true,0,sq("f6"));check(!p.play(uci("g5f6")),"en passant exposes king");
        p=fen("7k/P7/8/8/8/8/8/7K");
        check(p.legalMovesFrom(sq("a7")).size()==4&&!p.play({sq("a7"),sq("a8"),Piece::King}),"promotion choices");
        play(p,"a7a8n");check(at(p,"a8")==2&&p.lastMove.promotion==Piece::Knight&&p.outcome()==Outcome::InsufficientMaterial,"underpromotion");
        p=fen("7k/5Q2/6K1/8/8/8/8/8",false);check(p.outcome()==Outcome::Stalemate&&!p.inCheck(false),"stalemate");
        p=fen("5b1k/8/8/8/8/8/8/K1B5");check(p.outcome()==Outcome::InsufficientMaterial,"same bishop color");
        p=fen("2b4k/8/8/8/8/8/8/K1B5");check(p.outcome()==Outcome::Ongoing,"opposite bishop color");
        p=fen("7k/8/8/8/8/8/8/R6K",true,0,-1,99);play(p,"a1a2");
        check(p.outcome()==Outcome::FiftyMove&&!p.play(uci("h8g8")),"50-move draw");
        p=fen("7k/5Q2/6K1/8/8/8/8/8",true,0,-1,99);play(p,"f7g7");
        check(p.outcome()==Outcome::WhiteWins,"mate takes priority");
        p.reset();
        for(int i=0;i<2;++i) {play(p,"g1f3");play(p,"g8f6");play(p,"f3g1");play(p,"f6g8");}
        check(p.outcome()==Outcome::ThreefoldRepetition,"threefold");
        p.reset();play(p,"a2a4");
        for(int i=0;i<2;++i) {play(p,"g8f6");play(p,"g1f3");play(p,"f6g8");play(p,"f3g1");}
        check(p.outcome()==Outcome::ThreefoldRepetition,"phantom en passant changes repetition");
        std::cout<<"Chess rules: 3 perft positions and gameplay edges passed.\n";
    } catch(const std::exception& ex) { std::cerr<<ex.what()<<'\n';return 1; }
}
