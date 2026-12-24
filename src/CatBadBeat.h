#pragma once
#include "Holdem.h"
#include <algorithm>
namespace Poker3D {
inline bool catBadBeat(const Holdem& game) {
    if(game.street!=Street::Complete || !game.showdown || game.boardCount!=5) return false;
    std::array<bool,52> known{};
    const auto mark=[&](Card c) {
        if(c.rank<2 || c.rank>14 || c.suit>3) return false;
        auto& seen=known[(c.rank-2)*4+c.suit];
        if(seen) return false;
        seen=true;return true;
    };
    for(unsigned i=0;i<4;++i) if(!mark(game.board[i]))return false;
    std::array<unsigned,4> seats{};
    unsigned n=0;
    for(unsigned i=0;i<4;++i) if(!game.players[i].folded && game.players[i].hole[0].rank!=0) {
        if(!mark(game.players[i].hole[0])||!mark(game.players[i].hole[1]))return false;
        seats[n++]=i;
    }
    if(n<2) return false;
    const auto winner=[&](Card river) {
        std::uint32_t best=0;
        int sole=-1;
        for(unsigned i=0;i<n;++i) {
            const auto& p=game.players[seats[i]];
            const auto r=Holdem::rankSeven({p.hole[0],p.hole[1],game.board[0],game.board[1],game.board[2],game.board[3],river});
            if(r>best){best=r;sole=static_cast<int>(seats[i]);}
            else if(r==best) sole=-1;
        }
        return sole;
    };
    const auto river=game.board[4];
    if(river.rank<2 || river.rank>14 || river.suit>3 || known[(river.rank-2)*4+river.suit]) return false;
    const int actual=winner(river);
    if(actual<0)return false;
    std::array<unsigned,4> wins{}; unsigned outcomes=0;
    for(unsigned r=2;r<=14;++r) for(unsigned s=0;s<4;++s) {
        if(known[(r-2)*4+s])continue;
        ++outcomes;
        const int i=winner({r,s});
        if(i>=0)++wins[static_cast<unsigned>(i)];
    }
    for(unsigned i=0;i<4;++i) if(i!=static_cast<unsigned>(actual) && game.payouts[i]==0 && wins[i]*100>=outcomes*85) return true;
    return false;
}
}
