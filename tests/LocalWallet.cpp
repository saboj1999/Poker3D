#include "LocalWallet.h"
#include "Holdem.h"
#include <cstdlib>
#include <iostream>
using namespace Poker3D;
static void check(bool pass) { if(!pass) std::exit(1); }
int main() {
    LocalWallet wallet;
    Holdem game;
    check(game.startHand(4821));
    check(game.players[1].stack==995 && game.players[2].stack==990);
    bool committed=false,won=false;
    for(int n=0;game.inHand() && n<100;++n) {
        const int seat=game.actor, before=game.players[seat].stack;
        check(game.act(seat,game.toCall()>0 ? Action::Call : Action::Check));
        committed|=game.players[seat].stack<before;
        for(unsigned i=0;i<4;++i) {
            check(wallet.cash(i)==5000);
            check(LocalWallet::chipsText(game.players[i].stack)==
                  "Table chips: "+std::to_string(game.players[i].stack));
            won|=game.payouts[i]>0 && game.players[i].stack>990;
        }
    }
    check(committed && won && game.street==Street::Complete);
    check(LocalWallet::chipsText(std::nullopt)=="Table chips: --");
    check(wallet.cashText(3)=="P4 Fake cash: 5000");
    game=Holdem{};
    check(wallet.cash(0)==5000 && game.players[0].stack==1000);
    std::cout<<"Wallet: four separate session cash balances; live blinds/commit/payout; unavailable stack; table reset PASS\n";
}
