#pragma once
#include "SlotGame.h"
#include "RoomPokerTables.h"
namespace Poker3D::Slots {
// Host thread only. Exact available session chip ledger from existing Hold'em room;
// no shadow wallet is created. A debit+gross return settles once as a net update.
// The caller supplies validated live generation and the physical/game-role gate.
class SharedWallet {
    Phase2::RoomPokerTables& ledger_;
    const Host& owner_;
public:
    SharedWallet(Phase2::RoomPokerTables& l,const Host& h):ledger_(l),owner_(h){}
    std::optional<int> read(unsigned peer,Serial g)const{
        if(peer>=peers||!g||owner_.generation(peer)!=g||ledger_.activeTable(peer))return {};
        const auto current=ledger_.cashierState(static_cast<int>(peer));
        return current&&current->chips>=0&&current->chips<=cap?std::optional<int>(current->chips):std::nullopt;
    }
    bool commit(unsigned peer,Serial g,int expected,int next){
        if(next<0||next>cap||read(peer,g)!=expected)return false;
        return ledger_.setRouletteChips(peer,next);
    }
};
}
