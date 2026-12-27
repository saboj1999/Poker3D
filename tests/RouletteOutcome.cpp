#include "RouletteWire.h"
#include "RouletteOutcomeLayout.h"
#include "RouletteSelectorLayout.h"
#include <cassert>
#include <iostream>
#include <cmath>
using namespace Poker3D;
namespace R=RouletteRound;namespace W=RouletteWire;namespace H=RouletteHistory;namespace O=RouletteOutcome;
int main(){
 assert(O::pocketText(1)=="1 Red"&&O::pocketText(2)=="2 Black"&&O::pocketText(0)=="0 Green"&&O::pocketText(37)=="00 Green"&&O::pocketText(255)=="--");
 R::Table round;W::HostGate gate;H::History history,other;
 std::array<R::Wallet,R::SeatCount> wallets{{{10000,0},{10000,0},{10000,0},{10000,0}}};
 assert(round.open(1));
 assert(round.place(2,0,46,5000,wallets[0]));
 assert(round.place(2,1,47,1000,wallets[1]));
 assert(round.place(2,2,4,500,wallets[2]));
 assert(round.place(2,3,4,100,wallets[3]));
 assert(round.tick(15002));
 gate.disconnect(3,round.snapshot(15002));
 assert(round.settle("1",wallets));auto snapshot=round.snapshot(15002);
 assert(history.append(snapshot,{true,true,true,false})&&!history.append(snapshot));
 auto last=history.outcome();
 assert(last.round==1&&last.pocket==1&&last.players[0].stake==5000&&last.players[0].gross==10000&&last.players[0].net()==5000);
 assert(last.players[1].stake==1000&&last.players[1].gross==0&&last.players[1].net()==-1000);
 assert(last.players[2].stake==500&&last.players[2].gross==18000&&last.players[2].net()==17500);
 assert(last.players[3]==O::Player{}&&!other.outcome().round);
 auto state=W::makeState(1,0,snapshot,round,gate,wallets[0],{},history.pockets(),0,last);
 auto encoded=W::encode(state);auto observed=last;observed.players[1]={};assert(!encoded.empty()&&W::decodeState(encoded)->outcome==observed);
 auto ownLoss=W::makeState(1,1,snapshot,round,gate,wallets[1],{},history.pockets(),0,last);assert(W::decodeState(W::encode(ownLoss))->outcome.players[1].net()==-1000);
 auto old=encoded;old[3]=0x2E;assert(!W::decodeState(old)&&!W::decodeState(encoded.substr(0,encoded.size()-1)));
 auto invalid=state;invalid.outcome.round=2;assert(W::encode(invalid).empty());
 invalid=state;invalid.outcome.pocket=2;assert(W::encode(invalid).empty());
 invalid=state;invalid.outcome.players[3]={0,100};assert(W::encode(invalid).empty());
 invalid=state;invalid.outcome.players[0].gross=1000001;assert(W::encode(invalid).empty());
 W::Replica guest;assert(guest.accept(encoded,0));
 gate.disconnect(2,snapshot);history.forgetPeer(2);
 assert(!gate.creditAllowed(2)&&history.outcome().players[2]==O::Player{});
 assert(round.resetResult()&&round.open(15003));
 auto waiting=W::makeState(2,0,round.snapshot(15003),round,gate,wallets[0],{},history.pockets(),0,history.outcome());
 assert(guest.accept(W::encode(waiting),0)&&guest.current()->outcome.players[0].net()==5000&&guest.current()->outcome.players[2]==O::Player{});
 auto staleWaiting=waiting;staleWaiting.outcome.round=waiting.round;assert(W::encode(staleWaiting).empty());
 auto staleResult=state;staleResult.round=2;assert(W::encode(staleResult).empty());
 auto leak=state;leak.outcome.players[1]={100,100};assert(W::encode(leak).empty());leak.outcome.players[1]={100,20};assert(W::encode(leak).empty());
 W::Replica late;auto lateState=W::makeState(3,2,round.snapshot(15003),round,gate,wallets[2],{},history.pockets(),0,history.outcome());
 assert(late.accept(W::encode(lateState),2)&&late.current()->outcome.pocket==1);
 const auto rows=RouletteHud::resultRows(last,3,false);
 assert(rows.count==3&&rows.winners==2&&rows.rows[0].net=="+5,000"&&rows.rows[1].net=="+17,500"&&rows.rows[2].net=="No bet"&&rows.rows[2].returned=="--");
 const auto losing=RouletteHud::resultRows(last,1,false);assert(losing.winners==2&&losing.count==3&&losing.rows[2].net=="-1,000");
 const auto spectator=RouletteHud::resultRows(last,R::SeatCount,false);assert(spectator.count==2&&spectator.winners==2);
 // A paying mixed wager may still lose overall; public display must
 // include that credited player but never fabricate a positive net.
 O::Last mixed{2,1,{{{1000,200},{500,0},{0,0},{0,0}}}};
 assert(O::valid(mixed));auto mixRows=RouletteHud::resultRows(mixed,R::SeatCount,false);
 assert(mixRows.count==0&&mixRows.winners==0);
 auto ownMixed=RouletteHud::resultRows(mixed,0,false);assert(ownMixed.count==1&&ownMixed.winners==0&&ownMixed.rows[0].net=="-800"&&ownMixed.rows[0].returned=="200");
 auto mockSnapshot=snapshot;mockSnapshot.roundId=2;mockSnapshot.pocket=1;
 auto ownMixedWire=W::makeState(5,0,mockSnapshot,round,gate,wallets[0],{},history.pockets(),0,mixed);
 auto otherMixedWire=W::makeState(5,1,mockSnapshot,round,gate,wallets[1],{},history.pockets(),0,mixed);
 assert(W::decodeState(W::encode(ownMixedWire))->outcome.players[0].net()==-800);
 assert(W::decodeState(W::encode(otherMixedWire))->outcome.players[0]==O::Player{});
 O::Last push{2,1,{{{1000,1000},{0,0},{0,0},{0,0}}}};assert(RouletteHud::resultRows(push,R::SeatCount,false).count==0);auto ownPush=RouletteHud::resultRows(push,0,false);assert(ownPush.rows[0].player=="YOUR PUSH"&&ownPush.rows[0].net=="0");
 O::Last none{3,1,{{{100,0},{100,0},{0,0},{0,0}}}};
 assert(RouletteHud::resultRows(none,R::SeatCount,false).count==0);
 auto selfLoss=RouletteHud::resultRows(none,0,false);assert(selfLoss.count==1&&selfLoss.winners==0&&selfLoss.rows[0].net=="-100");
 // A new result replaces previous settlement; cancellation never records one.
 assert(round.place(15004,0,0,100,wallets[0])&&round.tick(30004)&&round.settle("00",wallets));
 assert(history.append(round.snapshot(30004))&&history.outcome().pocket==37&&history.outcome().players[0].net()==3500);
 // Source-projected felt top from exact 46-degree camera; check panel remains
 // wholly above felt at all supported viewport sizes and never overlaps stats.
 for(auto [w,h]:{std::pair{640,480},std::pair{1280,720},std::pair{1920,1080},std::pair{3840,2160},std::pair{720,1280},std::pair{3440,1440}}) {
   auto box=RouletteHud::OutcomeLayout::make(w,h,4);const auto scene=RouletteSelector::Layout::make(w,h).s;
   const auto tangent=std::tan(46.*3.141592653589793/360.)*std::max(1.,(4./3.)/(double(w)/h));
   const auto pitch=-89.8*3.141592653589793/180.;
   const double y=1.084-3.05,z=-.328770,depth=y*std::sin(pitch)-z*std::cos(pitch),up=y*std::cos(pitch)+z*std::sin(pitch);
   const auto feltTop=h*.5-up/depth/tangent*h*.5;
   assert(box.x>=328*scene&&box.x+box.w<=w-312*scene+.001f&&box.y+box.h<feltTop);
   assert(box.s*14>=12-.001f);
 }
 std::cout<<"PASS 1 Red/black/0/00, exact gross/net, no bet, retired slot, late receive, next round, malformed/old wire and six viewport outcome panels\n";
}
