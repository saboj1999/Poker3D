#include "../src/ChessPgn.h"

#include <initializer_list>
#include <iostream>
#include <stdexcept>

using namespace chess;
static void require(bool ok,const char* check) {if(!ok) throw std::runtime_error(check);}
static int sq(std::string_view name) {return 8*(name[1]-'1')+(name[0]-'a');}
static Move mv(std::string_view from,std::string_view to,Piece promotion=Piece::Queen) {
    return {sq(from),sq(to),promotion};
}
static void put(Position& p,std::string_view name,int piece) {p.board[static_cast<std::size_t>(sq(name))]=static_cast<std::int8_t>(piece);}
static Position pos(std::initializer_list<std::pair<std::string_view,int>> pieces, bool white=true,
                    std::uint8_t castling=0,int ep=-1) {
    Position p;
    p.board.fill(0);
    for(const auto& [name,piece]:pieces) put(p,name,piece);
    p.whiteToMove=white;p.castling=castling;p.enPassant=ep;
    p.resetHistory();
    return p;
}
static void verify(const Position& p,Move move,std::string_view expected) {
    const auto result=san(p,move);
    if(!result || *result!=expected)
        throw std::runtime_error("Expected "+std::string(expected)+", got "+result.value_or("<illegal move>"));
}

int main() {
    try {
        const Position initial;
        verify(initial,mv("e2","e4"),"e4");
        require(!san(initial,{-1,64}) && !san(initial,mv("a7","a5")),"illegal move accepted");
        verify(pos({{"e1",6},{"a8",-6},{"b1",2},{"f1",2}}),mv("b1","d2"),"Nbd2");
        verify(pos({{"e1",6},{"a8",-6},{"b1",2},{"b3",2}}),mv("b1","d2"),"N1d2");
        verify(pos({{"e1",6},{"a8",-6},{"b1",2},{"b3",2},{"f1",2}}),mv("b1","d2"),"Nb1d2");
        verify(pos({{"e1",6},{"a8",-6},{"c2",2},{"e2",2},{"e8",-4}}),mv("c2","d4"),"Nd4");
        verify(pos({{"e1",6},{"a8",-6},{"b1",2},{"f1",2},{"d2",-4}}),mv("b1","d2"),"Nbxd2");
        const auto whiteCastle=pos({{"e1",6},{"h1",4},{"a1",4},{"e8",-6}},true,3);
        verify(whiteCastle,mv("e1","g1"),"O-O");
        verify(whiteCastle,mv("e1","c1"),"O-O-O");
        const auto blackCastle=pos({{"e1",6},{"e8",-6},{"h8",-4},{"a8",-4}},false,12);
        verify(blackCastle,mv("e8","c8"),"O-O-O");
        verify(pos({{"e1",6},{"e8",-6},{"e5",1},{"d5",-1}},true,0,sq("d6")),mv("e5","d6"),"exd6");
        verify(pos({{"e1",6},{"e8",-6},{"e4",-1},{"d4",1}},false,0,sq("d3")),mv("e4","d3"),"exd3");
        verify(pos({{"e1",6},{"h8",-6},{"a7",1}}),mv("a7","a8",Piece::Rook),"a8=R+");
        verify(pos({{"e1",6},{"h8",-6},{"a7",1},{"b8",-4}}),mv("a7","b8",Piece::Knight),"axb8=N");
        verify(pos({{"g6",6},{"h8",-6},{"f7",5}}),mv("f7","g7"),"Qg7#");

        PgnTags tags;
        tags.white="Jake \"The Ace\"\\NY\nBlue";
        tags.black="Guest";
        tags.date="2026.12.26";
        std::vector<Move> game{mv("f2","f3"),mv("e7","e5"),mv("g2","g4"),mv("d8","h4")};
        const auto pgn=makePgn(game,tags);
        require(pgn && pgn->find("[White \"Jake \\\"The Ace\\\"\\\\NY Blue\"]\n")!=std::string::npos,
                "quoted tag injection");
        require(pgn->find("[Result \"0-1\"]\n\n1. f3 e5 2. g4 Qh4# 0-1\n\n")!=std::string::npos,
                "mate result or movetext");
        require(!makePgn(game,tags,Outcome::WhiteWins),"contradictory adjudication");
        game.push_back(mv("a2","a3"));
        require(!makePgn(game,tags),"accepted after game ended");
        game={mv("e2","e4")};
        const auto ongoing=makePgn(game);
        require(ongoing && ongoing->find("[Result \"*\"]\n\n1. e4 *\n\n")!=std::string::npos,
                "ongoing result");
        const auto agreed=makePgn(game,tags,Outcome::Stalemate);
        require(agreed && agreed->find("[Result \"1/2-1/2\"]\n\n1. e4 1/2-1/2\n\n")!=std::string::npos,
                "adjudicated draw");
        const auto empty=makePgn({});
        require(empty && empty->find("[Result \"*\"]\n\n*\n\n")!=std::string::npos,
                "empty match score");

        game.clear();
        for(int i=0;i<2;++i) {
            game.push_back(mv("g1","f3"));game.push_back(mv("g8","f6"));
            game.push_back(mv("f3","g1"));game.push_back(mv("f6","g8"));
        }
        const auto draw=makePgn(game);
        require(draw && draw->find("[Result \"1/2-1/2\"]")!=std::string::npos &&
                draw->ends_with("4. Ng1 Ng8 1/2-1/2\n\n"),"natural repeated draw");
        const std::vector<Move> longer{mv("e2","e4"),mv("e7","e5"),mv("g1","f3"),mv("b8","c6"),mv("f1","b5"),
            mv("a7","a6"),mv("b5","a4"),mv("g8","f6"),mv("e1","g1"),mv("f8","e7"),mv("f1","e1"),mv("b7","b5"),
            mv("a4","b3"),mv("d7","d6"),mv("c2","c3"),mv("e8","g8"),mv("h2","h3"),mv("c6","a5")};
        const auto wrapped=makePgn(longer);
        require(wrapped && wrapped->find("5. O-O Be7")!=std::string::npos &&
                wrapped->find("O-O")!=wrapped->rfind("O-O"),"PGN both colors castled");
        auto start=wrapped->find("\n\n")+2;
        for(;;) {
            const auto end=wrapped->find('\n',start);
            if(end==std::string::npos) break;
            require(end-start<=79,"movetext wrap");
            start=end+1;
        }
        std::cout<<"PGN SAN fixtures passed (16 SAN cases, results, tag escaping, wrapping, illegal rejection).\n";
    } catch(const std::exception& error) {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
