#include "LocalWallet.h"
#include "Holdem.h"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace Poker3D;
using R = ExchangeResult;
using D = ExchangeDirection;
static void check(bool ok, const char* message) {
    if (!ok) { std::cerr << message << '\n'; std::exit(1); }
}
int main() {
    LocalWallet wallet({2, 5, 5100});
    Holdem game;
    auto& stack = game.players[0].stack;
    const CashierRequest buy{1,D::BuyChips,20};
    check(wallet.exchange(0,buy,stack,true,0)==R::Applied, "buy");
    check(wallet.cash(0)==4960 && stack==1100, "configured buy");
    check(wallet.exchange(0,buy,stack,true,0)==R::AlreadyApplied, "dedupe");
    check(wallet.exchange(0,{1,D::BuyChips,1},stack,true,0)==R::StaleRequest, "altered replay");
    check(wallet.cash(0)==4960 && stack==1100, "replay balance");
    check(wallet.exchange(0,{2,D::SellChips,20},stack,true,0)==R::Applied, "sell");
    check(wallet.cash(0)==5000 && stack==1000 && wallet.cash(1)==5000, "round trip and seat isolation");
    check(wallet.exchange(0,buy,stack,true,0)==R::StaleRequest, "older replay");
    check(wallet.exchange(0,{3,D::SellChips,1},stack,true,5)==R::ChipsCommitted, "committed");
    check(wallet.exchange(0,{3,D::SellChips,1},stack,true,0)==R::ChipsCommitted, "denial does not later apply");
    check(wallet.exchange(0,{4,D::BuyChips,1},stack,false,0)==R::Unavailable, "active table lock");
    check(wallet.exchange(0,{5,D::BuyChips,2501},stack,true,0)==R::InsufficientMoney, "insufficient money");
    check(wallet.exchange(0,{6,D::SellChips,201},stack,true,0)==R::InsufficientChips, "insufficient chips");
    check(wallet.exchange(0,{7,D::SellChips,51},stack,true,0)==R::BalanceLimit, "destination balance cap");
    check(wallet.exchange(0,{8,D::SellChips,0},stack,true,0)==R::InvalidRequest, "zero lots");
    check(wallet.exchange(0,{9,D::BuyChips,std::numeric_limits<int>::max()},stack,true,0)==R::InsufficientMoney, "large integer");
    check(wallet.cash(0)==5000 && stack==1000, "all denials leave balances unchanged");
    check(game.startHand(1234), "start hand");
    auto& bb = game.players[2];
    const auto afterBlind = bb.stack;
    check(bb.committed>0 && wallet.exchange(2,{1,D::SellChips,1},bb.stack,!game.inHand(),bb.committed)
          ==R::ChipsCommitted && bb.stack==afterBlind, "live blind cannot cash out");
    std::cout << "Cashier: existing Holdem stack, configurable exchange, seat isolation, atomic denial and replay checks PASS\n";
}
