#include "PokerPhase2.h"
#include <cstdlib>
#include <iostream>

using namespace Poker3D;
using R=ExchangeResult;
using D=ExchangeDirection;
using namespace Poker3D::Phase2;
static void check(bool ok,const char* what){if(!ok){std::cerr<<what<<'\n';std::exit(1);}}
int main(){
    HostTable host;
    const std::array<bool,capacity> peers{true,true,true,false};
    const std::array<int,capacity> standing{-1,-1,-1,-1};
    host.sync(peers,standing);
    const auto locally=[&](CashierRequest r,bool reachable=true){return host.submitCashier(0,r,reachable);};
    // Matching the live handler: player is the authenticated connection slot,
    // not present in request payload; the receipt is encoded only for its owner.
    const auto guest=[&](unsigned authenticatedPeer,CashierRequest r,bool reachable=true){
        const auto input=CashierWire::decodeRequest(CashierWire::encodeRequest(r));
        check(input && *input==r,"guest request did not round-trip");
        return host.submitCashier(static_cast<int>(authenticatedPeer),*input,reachable);
    };
    const auto ownerState=[&](int recipient){
        const auto state=host.cashierState(recipient);
        check(state.has_value(),"missing owner state");
        const auto wire=CashierWire::encodeState(*state);
        const auto decoded=CashierWire::decodeState(wire);
        check(decoded==state && decoded->recipient==static_cast<unsigned>(recipient),"private owner state did not round-trip");
        return *decoded;
    };
    auto forged=CashierWire::encodeRequest({1,D::BuyChips,cashierLotCount});
    forged.push_back(0);
    check(!CashierWire::decodeRequest(forged)&&
          CashierWire::encodeRequest({1,D::SellChips,cashierMaxLots+1}).empty(),"client appended user or exceeded lot bound");
    auto bad=CashierWire::encodeRequest({1,D::BuyChips,cashierLotCount});
    bad[3]='\x09';
    check(!CashierWire::decodeRequest(bad)&&Net::otherProtocol(bad),"old binary not rejected");

    const auto beforeObserved=encodeSnapshot(host.snapshot(2));
    check(locally({1,D::BuyChips,100})==R::Applied,"host buy denied");
    check(ownerState(0).money==4900&&ownerState(0).chips==1100,"host buy balances");
    check(guest(1,{1,D::SellChips,100})==R::Applied,"guest sell denied");
    const auto sold=ownerState(1);
    check(sold.money==5100 && sold.chips==900 && sold.receipt.sequence==1,"guest sell balances and receipt");
    const auto afterSellRevision=host.snapshot(0).revision;
    check(guest(1,{1,D::SellChips,100})==R::AlreadyApplied &&
          guest(1,{1,D::BuyChips,100})==R::StaleRequest &&
          ownerState(1)==sold && host.snapshot(0).revision==afterSellRevision,"duplicate/conflicting request modified balances");
    check(locally({2,D::SellChips,100})==R::Applied&&guest(1,{2,D::BuyChips,100})==R::Applied,
          "host sell or guest buy denied");
    check(ownerState(0).money==5000 && ownerState(1).money==5000,"buy/sell round trip");
    check(guest(2,{1,D::BuyChips,137})==R::Applied,"variable guest buy");
    check(ownerState(2).money==4863&&ownerState(2).chips==1137,"variable replica balances");
    check(guest(2,{1,D::BuyChips,137})==R::AlreadyApplied&&
          guest(2,{1,D::BuyChips,138})==R::StaleRequest,"variable replay changed amount");
    check(guest(2,{2,D::SellChips,137})==R::Applied,"variable guest round trip");
    check(host.submitCashier(2,{3,D::BuyChips,0},true)==R::InvalidRequest&&
          host.submitCashier(2,{3,static_cast<D>(99),1},true)==R::InvalidRequest&&
          host.submitCashier(2,{3,D::BuyChips,cashierMaxLots+1},true)==R::InvalidRequest,"host invalid request validation");
    check(guest(2,{3,D::BuyChips,5001})==R::InsufficientMoney&&
          guest(2,{3,D::BuyChips,5001})==R::InsufficientMoney,"variable denial replay");
    check(guest(1,{3,D::SellChips,100},false)==R::Unavailable &&
          ownerState(1).receipt.result==R::Unavailable,"distant guest exchanged");
    check(guest(1,{3,D::SellChips,100},true)==R::Unavailable,"denied retry applied after position changed");
    check(!host.cashierState(3)&&guest(3,{1,D::BuyChips,100})==R::InvalidRequest,
          "disconnected slot received funds");
    check(ownerState(2).money==5000&&ownerState(2).chips==1000&&ownerState(2).receipt.sequence==3,
          "other guest saw owner money/receipt");
    check(encodeSnapshot(host.snapshot(2))==beforeObserved && host.snapshot(2).players[1].stack==0,
          "standing cashier changes leaked into another recipient's table packet");
    host.sync(peers,{0,1,-1,-1});
    check(host.snapshot(2).players[1].stack==1000,"seated poker stack not visible to table observers");
    check(guest(1,{4,D::BuyChips,100})==R::Unavailable,"seated idle guest exchanged");
    check(host.start(0,4821),"hand did not start");
    const auto inHand=host.snapshot(0);
    check(inHand.handId==1&&validPeer(inHand.actor),"active host state malformed");
    const auto denied=locally({3,D::SellChips,100});
    check((denied==R::ChipsCommitted||denied==R::Unavailable)&&host.snapshot(0).revision==inHand.revision,
          "cashier denial mutated live poker revision");
    check(host.submit(inHand.actor,{inHand.revision,Action::Fold,0})&&!host.active(),"finish hand via real action");
    host.sync(peers,standing);
    const auto before=ownerState(1);
    check(guest(1,{5,D::BuyChips,100})==R::Applied &&
          ownerState(1).money==before.money-100&&ownerState(1).chips==before.chips+100,
          "exchange after hand did not use settled authoritative stack");
    check(host.peerDisconnected(1)&&!host.cashierState(1),"left wallet not removed");
    host.sync(peers,standing);
    check(ownerState(1).money==5000&&ownerState(1).chips==1000&&ownerState(1).receipt.sequence==0&&
          guest(1,{1,D::BuyChips,100})==R::Applied,"reused transport slot inherited stale ledger or sequence");
    std::cout<<"Online cashier: authenticated guest and host buy/sell, duplicate/denied, no cross-peer wallet state, live poker revision and after-hand authoritative balances PASS\n";
}
