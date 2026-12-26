#include "ChessRoom.h"
#include "ChessPgn.h"
#include "ChessPgnFiles.h"
#include <cassert>
#include <iostream>
int main() {
    chess::Room r;
    assert(r.sit(1,0) && r.sit(2,1));
    const auto move=[&](chess::Player p,const char* from,const char* to) {
        const auto s=r.state();
        const auto square=[](const char* q){return (q[1]-'1')*8+q[0]-'a';};
        assert(r.move(p,s.match,s.revision,{square(from),square(to),chess::Piece::Queen}));
    };
    move(1,"f2","f3");move(2,"e7","e5");
    auto h=r.history();
    assert(h && h->size()==2);
    assert(chess::makePgn(*h)->find("1. f3 e5 *")!=std::string::npos);
    move(1,"g2","g4");move(2,"d8","h4");
    assert(r.stand(1));
    h=r.history();
    assert(h && h->size()==4 && r.state().phase==chess::Phase::Finished);
    const auto text=chess::makePgn(*h);
    assert(text && text->find("1. f3 e5 2. g4 Qh4# 0-1")!=std::string::npos);
    const auto a=chess::pgnfiles::save(std::filesystem::current_path()/"headless-exports",r.state().match,*text);
    const auto b=chess::pgnfiles::save(std::filesystem::current_path()/"headless-exports",r.state().match,*text);
    assert(a && b && *a!=*b);
    std::cout<<"Headless Chess PGN PASS: ongoing and finished results; full history after standing; unique local outputs.\n";
}
