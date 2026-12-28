#include "../src/BaccaratHostRound.h"
#include "../src/BlackjackHostTable.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace Poker3D;namespace B=Baccarat;B::HostRound b;int balance=100;bool fail=false;
 auto adjust=[&](B::WalletOwner,std::int64_t d){if(fail)return B::WalletResult::Retry;balance+=static_cast<int>(d);return B::WalletResult::Applied;};
 assert(!b.walletBusy({0,1}));assert(b.bet(0,{1,3},B::Choice::Player,20,0,adjust));assert(b.walletBusy({0,1}));assert(!b.walletBusy({0,2}));assert(b.clear(0,{1,3},10,adjust));assert(!b.walletBusy({0,1})&&balance==100);
 BlackjackHostTable bj(0);BlackjackHostTable::Key key{0,1,3};auto w=[&](auto,int d){if(fail)return false;balance+=d;return true;};
 assert(bj.sit(0,key,0)==BlackjackHostTable::Reject::None);assert(!bj.walletBusy(key));assert(bj.wager(0,bj.round(),key,10,balance,w)==BlackjackHostTable::Reject::None);assert(bj.walletBusy(key));assert(!bj.walletBusy({0,2,3}));fail=true;assert(bj.leave(0,key,w)==BlackjackHostTable::Reject::Funds);assert(bj.walletBusy(key));fail=false;assert(bj.leave(0,key,w)==BlackjackHostTable::Reject::None);assert(!bj.walletBusy(key)&&balance==100);
 std::cout<<"Card escrow role gate exact current generation, clear/refund retry and release PASS\n";
}
