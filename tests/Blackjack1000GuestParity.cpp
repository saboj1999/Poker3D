#include "CasinoTableRoom.h"
#include "BlackjackStake.h"
#include <cassert>
#include <iostream>
using namespace Poker3D;namespace CR=CasinoRoom;namespace CW=CasinoTableWire;
int main(){
 for(unsigned table=0;table<2;++table){
  Phase2::RoomPokerTables ledger;
  ledger.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
  assert(ledger.setRouletteChips(0,1000)&&ledger.setRouletteChips(1,1200));
  CR::Host host(ledger,table);assert(host.connect(0)&&host.connect(1));
  CW::Key key{CW::Game::Blackjack,static_cast<std::uint16_t>(table)};
  CR::Replica clients[2]; CR::Time t=100;
  auto copy=[&](unsigned peer){auto s=host.snapshot(peer,key,t);assert(s);auto d=CW::decodeState(CW::encodeState(*s));assert(d==s);clients[peer].accept(peer,*d);return *d;};
  auto intent=[&](unsigned peer,CW::Action action,unsigned value=0,unsigned seat=0){
   copy(peer);auto i=clients[peer].intent(key,action,seat,value);assert(i);auto d=CW::decodeIntent(CW::encodeIntent(*i));assert(d==i);return *d;
  };
  auto send=[&](unsigned peer,CW::Intent i){return host.consume(peer,i,t,[](unsigned,CW::Key,unsigned){return true;});};
  auto balance=[&](unsigned slot){return ledger.cashierState(slot)->chips;};
  for(unsigned peer=0;peer<2;++peer)assert(send(peer,intent(peer,CW::Action::Claim,0,peer))==CW::Result::Accepted);
  auto hostBet=intent(0,CW::Action::Bet,1000);assert(send(0,hostBet)==CW::Result::Accepted&&balance(0)==0);
  auto guestBet=intent(1,CW::Action::Bet,1000);
  assert(send(0,guestBet)!=CW::Result::Accepted&&balance(0)==0&&balance(1)==1200);
  assert(send(1,guestBet)==CW::Result::Accepted&&balance(1)==200);
  assert(send(1,guestBet)!=CW::Result::Accepted&&balance(1)==200);
  for(unsigned peer=0;peer<2;++peer){const auto s=copy(peer);assert(s.ownStakes[0]==1000&&s.revealedDealerTail.size==0);}
  auto d=BlackjackRound::shuffled(7);auto at=d.begin();for(auto c:std::initializer_list<Card>{{14,0},{14,1},{9,2},{13,0},{12,1},{8,2}}){auto a=std::find(at,d.end(),c);assert(a!=d.end());std::iter_swap(at++,a);}
  t+=CR::cardBettingMs;host.update(t,[]{return Baccarat::Deal{};},[&]{return d;});
  assert(balance(0)==2500&&balance(1)==2700);
  for(unsigned peer=0;peer<2;++peer){auto s=copy(peer);assert(s.phase==CW::Phase::Resolved&&s.ownReturns[0]==2500&&s.revealedDealerTail.size==1);}
  host.update(t,[]{return Baccarat::Deal{};},[&]{return d;});assert(balance(0)==2500&&balance(1)==2700);
  std::cout<<"Table "<<table<<" actual host+guest concurrent 1000 wager, exact recipient settlement +1500 each, wrong identity/replay rejected\n";
 }
}
