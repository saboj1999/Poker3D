#include "CasinoTableSteamRoom.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace CR=CasinoRoom;namespace CW=CasinoTableWire;
int main(){
    unsigned checks=0;auto ck=[&](bool x){assert(x);++checks;};
    Phase2::RoomPokerTables ledger(2),unused;ledger.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
    Net::SteamRoom ht(true,0),gt(false,1);ht.other=&gt;gt.other=&ht;CR::Time now=10;
    auto permit=[](unsigned,CW::Key,unsigned){return true;};auto scene=[](unsigned){return true;};auto sync=[]{};
    CR::SteamBinding host(ht,ledger,permit,scene,sync,[&]{return now;});
    CR::SteamBinding guest(gt,unused,permit,scene,sync,[&]{return now;});
    auto a=CR::baccaratKey,b=CW::Key{CW::Game::Baccarat,1};
    ck(ledger.setRouletteChips(0,999999));ck(ledger.setRouletteChips(1,999650));host.update();
    ck(host.request(a,CW::Action::Claim,0));host.update();ck(!host.request(a,CW::Action::Bet,2,20));ck(ledger.cashierState(0)->chips==999999);
    ck(host.request(a,CW::Action::Leave));host.update();
    ck(guest.request(a,CW::Action::Claim,1));host.update();ck(host.seat(1).has_value());
    ck(guest.request(a,CW::Action::Bet,2,20));host.update();ck(ledger.cashierState(1)->chips==999630);
    ck(guest.request(a,CW::Action::Leave));host.update();
    ck(guest.request(b,CW::Action::Claim,1));host.update();
    ck(guest.request(b,CW::Action::Bet,2,20));host.update();ck(ledger.cashierState(1)->chips==999610);
    ck(guest.request(b,CW::Action::Bet,2,20));host.update();ck(ledger.cashierState(1)->chips==999610);
    ck(guest.request(b,CW::Action::Leave));host.update();ck(!host.seat(1));
    ck(!host.baccaratCashierAllows(1,{1,ExchangeDirection::BuyChips,31}));
    ck(host.baccaratCashierAllows(1,{2,ExchangeDirection::BuyChips,30}));
    ck(host.baccaratCashierAllows(1,{3,ExchangeDirection::SellChips,20}));
    ck(host.baccaratCashierAllows(0,{1,ExchangeDirection::BuyChips,1}));
    ck(ledger.submitCashier(1,{2,ExchangeDirection::BuyChips,30},host.baccaratCashierAllows(1,{2,ExchangeDirection::BuyChips,30}))==ExchangeResult::Applied);
    now+=Baccarat::Rules{}.bettingMs;host.update();
    ck(ledger.cashierState(1)->chips<=sharedChipLimit&&CashierWire::valid(*ledger.cashierState(1)));
    ck(ledger.cashierState(0)->chips==999999);
    const auto receipt=ledger.cashierState(1)->chips;now+=Baccarat::Rules{}.resultMs+1;host.update();
    ck(ledger.cashierState(1)->chips==receipt&&!host.walletBusy(1));
    std::cout<<"PASS "<<checks<<" host/guest real CasinoTableSteamRoom binding codec, cross-table liability and safe cashier cap, single settlement (transport stand-in).\n";
}
