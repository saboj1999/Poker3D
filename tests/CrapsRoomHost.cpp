#include "CrapsRoomHost.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace Poker3D;
 namespace C=CrapsRoom;
 using namespace CrapsRound;
 Phase2::RoomPokerTables ledger(2);
 std::array<bool,4> connected{true,true,true,false};
 ledger.sync(connected,Phase2::RoomPokerTables::SeatMap{});
 C::Host authority(ledger);
 const auto g0=authority.connect(0),g1=authority.connect(1),g2=authority.connect(2);
 assert(g0&&g1&&g2);
 bool allowed=true;unsigned shooter=0,draws=0;Dice next{2,2};
 auto permit=[&](unsigned p,unsigned stand){return C::Admission{allowed&&stand<4,p==shooter};};
 std::array<std::uint64_t,4> other{};
 auto exposure=[&](unsigned p){return other[p];};
 auto random=[&]{++draws;return next;};
 auto send=[&](unsigned p,C::Action action,unsigned stand,C::Serial seq,Side side=Side::Pass,unsigned amount=0){
  auto view=authority.own(p);assert(view);
  return authority.consume(p,{view->version,seq,view->token,action,stand,side,amount},permit,exposure,random);
 };
 assert(send(0,C::Action::Claim,0,1)==Status::Applied);
 assert(send(1,C::Action::Claim,0,1)==Status::Unavailable&&authority.own(1)->acknowledged==1);
 assert(send(1,C::Action::Claim,1,2)==Status::Applied);
 assert(send(2,C::Action::Claim,2,1)==Status::Applied);
 assert(send(0,C::Action::Place,0,2,Side::Pass,100)==Status::Applied);
 assert(send(0,C::Action::Place,0,2,Side::Pass,100)==Status::Stale);
 assert(ledger.cashierState(0)->chips==900&&authority.busy(0)&&authority.reservedGross(0)==200);
 assert(send(1,C::Action::Place,1,3,Side::DontPass,50)==Status::Applied);
 assert(ledger.cashierState(1)->chips==950);
 assert(send(2,C::Action::Roll,2,2)==Status::Unavailable&&draws==0);
 assert(send(0,C::Action::Roll,0,3)==Status::Applied&&draws==1&&authority.own(0)->point==4);
 assert(send(1,C::Action::Undo,1,4)==Status::Locked&&ledger.cashierState(1)->chips==950);
 assert(send(1,C::Action::Leave,1,5)==Status::Applied&&authority.busy(1));
 // An unseated player retains the correct old wager, not a local wallet copy.
 next={2,2};assert(send(0,C::Action::Roll,0,4)==Status::Applied&&draws==2);
 assert(ledger.cashierState(0)->chips==1100&&ledger.cashierState(1)->chips==950);
 assert(authority.own(0)->ownLast->net==100&&authority.own(1)->ownLast->net==-50);
 assert(!authority.own(2)->ownLast);
 assert(!authority.busy(1));
 assert(send(1,C::Action::Claim,1,6)==Status::Applied);
 assert(send(1,C::Action::Place,1,7,Side::DontPass,25)==Status::Applied);
 assert(send(0,C::Action::Place,0,5,Side::Pass,25)==Status::Applied);
 const auto oldToken=authority.own(1)->token;
 // Current room lifetime deletes old wallet on transport disconnect. Retire
 // only verified generation before actual ledger reset, keep other players.
 assert(authority.departResetSession(1,g1));ledger.peerDisconnected(1);
 connected[1]=false;ledger.sync(connected,Phase2::RoomPokerTables::SeatMap{});
 connected[1]=true;ledger.sync(connected,Phase2::RoomPokerTables::SeatMap{});
 const auto newG=authority.connect(1);assert(newG&&newG!=g1);
 assert(!authority.own(1)->ownLast&&!authority.own(1)->own.total());
 assert(authority.consume(1,{authority.version(),8,oldToken,C::Action::Place,1,Side::DontPass,25},permit,exposure,random)==Status::Invalid);
 assert(ledger.cashierState(1)->chips==1000);
 next={3,4};assert(send(0,C::Action::Roll,0,6)==Status::Applied);
 assert(ledger.cashierState(0)->chips==1125&&ledger.cashierState(1)->chips==1000);
 assert(!authority.own(1)->ownLast);
 assert(send(0,C::Action::Place,0,7,Side::Pass,25)==Status::Applied);
 assert(send(0,C::Action::Undo,0,8)==Status::Applied&&ledger.cashierState(0)->chips==1125);
 // Actual existing poker physical seat blocks a debit even if app gate is
 // mistakenly permissive. Candidate round must not commit before ledger.
 Phase2::RoomPokerTables::SeatMap seated{};seated[0]=Phase2::RoomPokerTables::Seat{0,0};
 ledger.sync(connected,seated);
 const auto before=authority.version();
 assert(send(0,C::Action::Place,0,9,Side::Pass,25)==Status::Unavailable);
 assert(authority.version()==before&&ledger.cashierState(0)->chips==1125);
 ledger.sync(connected,Phase2::RoomPokerTables::SeatMap{});
 other[0]=chipLimit;assert(send(0,C::Action::Place,0,10,Side::Pass,1)==Status::BalanceLimit);
 other[0]=0;assert(send(0,C::Action::Place,0,11,Side::Pass,25)==Status::Applied);
 assert(authority.cancel(exposure)==Status::Applied&&ledger.cashierState(0)->chips==1125);
 assert(authority.own(0)->ownLast->net==0);
 allowed=false;assert(send(0,C::Action::Place,0,12,Side::Pass,25)==Status::Unavailable);
 assert(authority.own(0)->acknowledged==12);
 std::cout<<"Craps shared actual RoomPokerTables adapter PASS: role/stand, authenticated token, replay/ack, host dice, point lock, away payout, disconnect retirement/reuse, actual atomic ledger rejection, shared cap, cancellation and recipient-only results\n";
}
