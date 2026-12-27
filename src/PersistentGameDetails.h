#pragma once
#include "RouletteRound.h"
#include "ChessRoom.h"
#include <bit>
#include <string>
#include <optional>
namespace Poker3D::PersistentGameDetails {
namespace R=RouletteRound;
using Wagers=std::array<std::uint32_t,R::rules.size()>;
inline std::string pocket(unsigned p) {
    if(p>37)return {};
    if(p==0||p==37)return p==37?"00 Green":"0 Green";
    const auto red=R::rules[46].coverage; // exact number red coverage from authored rules
    return std::to_string(p)+((red&(1ULL<<p))?" Red":" Black");
}
inline std::string zone(unsigned i) {
    if(i>=R::rules.size())return {};
    if(i<38){const auto n=std::countr_zero(R::rules[i].coverage);return n==37?"00":std::to_string(n);}
    constexpr std::array labels{"Col 3","Col 2","Col 1","1st 12","2nd 12","3rd 12","1-18","Even","Red","Black","Odd","19-36"};
    return labels[i-38];
}
inline std::string bets(const Wagers& w) {
    std::string out;unsigned count=0,remaining=0;
    for(unsigned i=0;i<w.size();++i)if(w[i]){
        if(count>=3){++remaining;continue;}
        out+=(out.empty()?"":" | ");out+=zone(i)+" "+std::to_string(w[i]);++count;
    }
    if(remaining)out+=" | +"+std::to_string(remaining)+" more";
    return out;
}
inline std::string square(int p){if(p<0||p>=64)return {};return {char('a'+p%8),char('1'+p/8)};}
inline std::string lastMove(const chess::RoomState& s) {
    if(!s.plyCount)return {};
    const auto from=square(s.lastMove.from),to=square(s.lastMove.to);
    return from.empty()||to.empty()?std::string{}:"Last "+from+"-"+to;
}
// Compact exact public board snapshot for participant tracker. FEN-style
// ranks 8->1, uppercase White/lowercase Black, digit=empty squares.
inline std::string board(const chess::RoomState& s) {
    constexpr std::string_view pieces=" PNBRQK";
    std::string out;
    for(int rank=7;rank>=0;--rank){
        if(rank<7)out+='/';int vacant=0;
        for(int f=0;f<8;++f){
            const int piece=s.board[rank*8+f];
            if(!piece){++vacant;continue;}
            if(piece<-6||piece>6)return {};
            if(vacant){out+=char('0'+vacant);vacant=0;}
            const char c=pieces[std::abs(piece)];out+=piece>0?c:char(c-'A'+'a');
        }
        if(vacant)out+=char('0'+vacant);
    }
    return out;
}
inline std::string chess(const ::chess::RoomState& s,std::string line,bool participant,bool boardSnapshot=true){
    if(!participant)return {};
    if(auto m=lastMove(s);!m.empty())line+=" | "+m;
    if(s.phase==::chess::Phase::Playing)line+=s.whiteToMove?" | White":" | Black";
    if(boardSnapshot)if(auto b=board(s);!b.empty()){
        auto split=b.find('/',b.find('/',b.find('/',b.find('/')+1)+1)+1);
        if(split!=std::string::npos)b[split]='\n';
        line+="\nPosition "+b;
    }
    return line;
}
}
