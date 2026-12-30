#include "BlackjackSoloClock.h"
#include "CasinoTableRoom.h"
#include "CashierWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace CR=CasinoRoom;namespace CW=CasinoTableWire;
static constexpr int cap=sharedChipLimit;
int main(){
 auto natural=BlackjackRound::shuffled(17);auto pos=natural.begin();
 for(auto c:{Card{14,0},Card{9,1},Card{13,0},Card{8,0}}){auto f=std::find(pos,natural.end(),c);assert(f!=natural.end());std::iter_swap(pos++,f);}
 auto deal=[](){Baccarat::Deal d;d.player.add({9,0});d.player.add({10,0});d.banker.add({7,0});d.banker.add({10,1});d.winner=Baccarat::Choice::Player;return d;};
 {
  BlackjackRound hand;BlackjackSoloClock clock;int balance=cap-15;LocalWallet cashier;
  clock.seated(0,hand);assert(clock.accept(1,10,balance,hand)&&clock.walletBusy(hand));clock.left(2);
  assert(cashier.exchange(0,{1,ExchangeDirection::BuyChips,15},balance,!clock.walletBusy(hand),0)==ExchangeResult::Unavailable);
  assert(balance==cap-25&&clock.tick(15000,balance,hand,[&]{return natural;}).dealt&&balance==cap&&!clock.walletBusy(hand));
  assert(cashier.exchange(0,{2,ExchangeDirection::SellChips,20},balance,!clock.walletBusy(hand),0)==ExchangeResult::Applied&&balance==cap-20);
 }
 Phase2::RoomPokerTables ledger;ledger.sync({true,false,false,false},Phase2::RoomPokerTables::SeatMap{});
 assert(ledger.setRouletteChips(0,cap-15));CR::Host first(ledger,0),second(ledger,1);
 assert(first.connect(0)&&second.connect(0));std::array<CR::Host*,2> authorities{&first,&second};CR::Replica client;
 CR::Time t=100;const auto bj0=CR::blackjackKey;const CW::Key bj1{CW::Game::Blackjack,1},bac1{CW::Game::Baccarat,1};
 auto copy=[&](CW::Key k){auto s=authorities[k.table]->snapshot(0,k,t);assert(s);auto d=CW::decodeState(CW::encodeState(*s));assert(d==s);client.accept(0,*d);return *d;};
 auto request=[&](CW::Key k,CW::Action a,unsigned amt=0){copy(k);auto i=client.intent(k,a,0,amt);assert(i);return *i;};
 auto send=[&](CW::Intent i){const auto k=i.stamp.key;return authorities[k.table]->consume(0,i,t,[](unsigned,CW::Key,unsigned){return true;},
  i.action==CW::Action::Bet&&CR::cardBetBlockedByBlackjack(authorities,0,k));};
 auto act=[&](CW::Key k,CW::Action a,unsigned amt=0){return send(request(k,a,amt));};
 auto balance=[&]{return ledger.cashierState(0)->chips;};
 assert(act(bj0,CW::Action::Claim)==CW::Result::Accepted&&act(bj0,CW::Action::Bet,10)==CW::Result::Accepted);
 assert(act(bj0,CW::Action::Leave)==CW::Result::Accepted&&first.blackjackWalletBusy(0));
 // The exact cashier eligibility guard added to both host request paths.
 assert(ledger.submitCashier(0,{1,ExchangeDirection::BuyChips,15},
  !first.blackjackWalletBusy(0)&&!second.blackjackWalletBusy(0))==ExchangeResult::Unavailable);
 assert(act(bac1,CW::Action::Claim)==CW::Result::Accepted);
 auto blocked=request(bac1,CW::Action::Bet,20);assert(send(blocked)==CW::Result::RuleRejected&&balance()==cap-25&&!copy(bac1).ownStakes[0]);
 assert(act(bac1,CW::Action::Leave)==CW::Result::Accepted&&act(bj1,CW::Action::Claim)==CW::Result::Accepted);
 auto blockedBJ=request(bj1,CW::Action::Bet,10);assert(send(blockedBJ)==CW::Result::RuleRejected&&balance()==cap-25);
 t+=15000;first.update(t,deal,[&]{return natural;});
 assert(balance()==cap&&!first.blackjackWalletBusy(0)&&!CashierWire::encodeState(*ledger.cashierState(0)).empty());
 assert(send(blockedBJ)!=CW::Result::Accepted&&send(blocked)!=CW::Result::Accepted);
 assert(ledger.submitCashier(0,{2,ExchangeDirection::SellChips,100},!first.blackjackWalletBusy(0)&&!second.blackjackWalletBusy(0))==ExchangeResult::Applied);
 assert(balance()==cap-100);
 // Clear prior rejected chair, Baccarat multiple wagers unchanged, then
 // a newly attempted Blackjack cannot run into prior Baccarat credit.
 assert(act(bj1,CW::Action::Leave)==CW::Result::Accepted&&act(bac1,CW::Action::Claim)==CW::Result::Accepted);
 assert(act(bac1,CW::Action::Bet,20)==CW::Result::Accepted);
 assert(act(bac1,CW::Action::Bet,20)==CW::Result::Accepted); // multiple permitted
 assert(act(bac1,CW::Action::Leave)==CW::Result::Accepted&&act(bj0,CW::Action::Claim)==CW::Result::Accepted);
 auto prior=request(bj0,CW::Action::Bet,10);assert(send(prior)==CW::Result::RuleRejected);
 t+=15000;second.update(t,deal,[&]{return natural;});
 assert(send(prior)!=CW::Result::Accepted); // stale rejected sequence never reactivates
 first.update(t,deal,[&]{return natural;}); // keep old result timing
 assert(!CR::cardBetBlockedByBlackjack(authorities,0,bj0));
 assert(act(bj0,CW::Action::Bet,10)==CW::Result::Accepted);
 // Disconnect/reconnect retires old wallet reservation, cannot transfer escrow.
 first.depart(0,first.generation(0),t);second.depart(0,second.generation(0),t);
 ledger.peerDisconnected(0);ledger.sync({true,false,false,false},Phase2::RoomPokerTables::SeatMap{});
 assert(first.connect(0)&&second.connect(0)&&!first.blackjackWalletBusy(0)&&balance()==Phase2::initialStack);
 std::cout<<"Blackjack escrow cap PASS: solo pending/away cashier blocked then released; actual two-table host reciprocal card bets, old rejects/replay, settled wire under cap, Baccarat multi-bets unaffected, reconnect isolation.\n";
}
