#include "ChessPgnFiles.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
int main() {
    const auto home=chess::pgnfiles::defaultFolder();
    assert(!home.empty() && home.is_absolute());
    const auto root=std::filesystem::current_path()/"pgn-file-fixture";
    const std::string pgn="[Event \"File test\"]\n\n1. e4 e5 *\n";
    const auto first=chess::pgnfiles::save(root,1,pgn);
    const auto second=chess::pgnfiles::save(root,1,pgn);
    assert(first && second && *first!=*second);
    for(const auto& f:{first,second}) {
        std::ifstream in(*f,std::ios::binary);
        const std::string read(std::istreambuf_iterator<char>{in},std::istreambuf_iterator<char>{});
        assert(read==pgn && f->extension()==".pgn");
    }
    assert(!chess::pgnfiles::save(*first,1,pgn));
    std::cout<<"PASS: default chess export folder, byte-identical PGN and no overwrite.\n";
}
