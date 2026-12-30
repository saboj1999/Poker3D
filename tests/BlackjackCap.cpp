#include "BlackjackSoloClock.h"
#include "CasinoTableRoom.h"
#include "CashierWire.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace CR=CasinoRoom;namespace CW=CasinoTableWire;
using R=BlackjackRound;using M=R::Move;
static constexpr int cap=sharedChipLimit;
static R::Deck rig(std::initializer_list<Card> cards){
 auto d=R::shuffled(17);auto a=d.begin();
 for(auto c:cards){auto f=std::find(a,d.end(),c);assert(f!=d.end());std::iter_swap(a++,f);}return d;
}
int main(){
 auto natural=rig({{14,0},{9,1},{13,0},{8,0}});
 auto eleven=rig({{5,0},{10,0},{6,0},{7,0},{10,1}});
 auto pair=rig({{8,0},{10,0},{8,1},{7,0},{13,0},{9,0}});
 for(int gap=0;gap<=320;++gap)for(int stake=2;stake<=R::maxBet;stake+=2){
  const int wallet=cap-gap;
  assert(R::canFundInitial(wallet,stake)==(stake*3/2<=gap));
 }
 R r;int wallet=cap-5;assert(!r.start(10,wallet,natural)&&wallet==cap-5);
 BlackjackSoloClock clock;clock.seated(0,r);assert(!clock.accept(1,10,wallet,r)&&wallet==cap-5&&!clock.pending());
 wallet=cap-15;assert(r.start(10,wallet,natural)&&wallet==cap&&r.hand(0).returned==25);
 wallet=cap-14;assert(!r.start(10,wallet,natural)&&wallet==cap-14);
 wallet=cap-15;assert(r.start(10,wallet,eleven)&&!r.legal(M::Double,wallet));const auto before=wallet;
 assert(!r.act(M::Double,wallet)&&wallet==before&&r.hand(0).size==2);
 r=R{};wallet=cap-20;assert(r.start(10,wallet,eleven)&&r.legal(M::Double,wallet)&&r.act(M::Double,wallet)&&wallet==cap);
 wallet=cap-19;assert(r.start(10,wallet,pair)&&!r.legal(M::Split,wallet));assert(!r.act(M::Split,wallet)&&wallet==cap-29&&r.handCount()==1);
 r=R{};wallet=cap-20;assert(r.start(10,wallet,pair)&&r.legal(M::Split,wallet)&&r.act(M::Split,wallet)&&wallet==cap-40);
 assert(!r.legal(M::Double,wallet)&&r.act(M::Stand,wallet)&&r.act(M::Stand,wallet)&&wallet==cap-10);
 // Busted first split hand cannot win: its possible credit no longer
 // blocks a legal double in the remaining hand. Start cap-20, two 8s,
 // after split hit the 16 hand to bust and then double the other 11.
 auto bustedSplit=rig({{8,0},{10,0},{8,1},{7,0},{8,2},{3,0},{10,1},{10,2}});
 wallet=cap-20;assert(r.start(10,wallet,bustedSplit)&&r.act(M::Split,wallet));assert(r.hand(0).score().value==16&&r.hand(1).score().value==11);
 assert(r.act(M::Hit,wallet)&&r.hand(0).score().value==26&&r.active()==1);
 assert(r.legal(M::Double,wallet)&&r.act(M::Double,wallet)&&wallet==cap-10);
 // 2nd split hand double exactly at cap: same observable max even when
 // the hidden shoe would pay less. First 8+10 stands, second 8+3 doubles.
 auto splitDouble=rig({{8,0},{10,0},{8,1},{7,0},{10,1},{3,0},{10,2}});
 wallet=cap-30;assert(r.start(10,wallet,splitDouble)&&r.act(M::Split,wallet)&&r.act(M::Stand,wallet));
 assert(r.legal(M::Double,wallet)&&r.act(M::Double,wallet)&&wallet==cap);
 // Exact actual host and wire; denied cap wager never debits, legal natural
 // settlement at cap always serializes the real cashier state.
 auto hostCase=[&](int start,R::Deck deck,bool expectedBet,unsigned expectedMask,bool tryDouble,bool trySplit){
  Phase2::RoomPokerTables ledger;ledger.sync({true,false,false,false},Phase2::RoomPokerTables::SeatMap{});
  assert(ledger.setRouletteChips(0,start));CR::Host host(ledger);assert(host.connect(0));CR::Replica client;auto key=CR::blackjackKey;CR::Time t=100;
  auto copy=[&]{auto s=host.snapshot(0,key,t);assert(s);auto d=CW::decodeState(CW::encodeState(*s));assert(d==s);client.accept(0,*d);return *d;};
  auto send=[&](CW::Action a,unsigned amount=0){copy();auto i=client.intent(key,a,0,amount);assert(i);return host.consume(0,*i,t,[](unsigned,CW::Key,unsigned){return true;});};
  auto balance=[&]{return ledger.cashierState(0)->chips;};
  assert(send(CW::Action::Claim)==CW::Result::Accepted);
  assert((send(CW::Action::Bet,10)==CW::Result::Accepted)==expectedBet);
  if(!expectedBet){assert(balance()==start&&!copy().ownStakes[0]);return;}
  assert(balance()==start-10);t+=15000;host.update(t,[]{return Baccarat::Deal{};},[&]{return deck;});
  auto s=copy();
  if(s.phase==CW::Phase::Resolved){assert(balance()==cap&&s.ownReturns[0]==25);assert(!CashierWire::encodeState(*ledger.cashierState(0)).empty());return;}
  assert(!s.turn && !s.legalMask && !s.ms);
  const auto grant=[&]{t+=CR::blackjackRevealLeadMs;host.update(t,[]{return Baccarat::Deal{};},[&]{return deck;});};
  grant();s=copy();assert(s.legalMask==expectedMask);
  auto before=balance();
  if(tryDouble){bool want=expectedMask&4;assert((send(CW::Action::Double)==CW::Result::Accepted)==want);if(!want)assert(balance()==before);}
  if(trySplit){bool want=expectedMask&8;assert((send(CW::Action::Split)==CW::Result::Accepted)==want);if(!want)assert(balance()==before);}
  while(copy().phase==CW::Phase::Playing){if(!copy().turn)grant();assert(send(CW::Action::StandHand)==CW::Result::Accepted);}
  assert(balance()<=cap&&!CashierWire::encodeState(*ledger.cashierState(0)).empty());
 };
 hostCase(cap-5,natural,false,0,false,false);
 hostCase(cap-15,natural,true,0,false,false);
 hostCase(cap-15,eleven,true,3,true,false);
 hostCase(cap-20,eleven,true,7,true,false);
 hostCase(cap-19,pair,true,3,false,true);
 hostCase(cap-20,pair,true,15,false,true);
 std::cout<<"Blackjack exact shared cap PASS: 80,250 initial boundaries, solo escrow, initial natural=cap, conditional double/split, busted hand relief, host authoritative legal mask, no rejected debit, actual cashier wire nonempty.\n";
}
