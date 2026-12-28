#include "PokerSteam.h"
#include <iostream>
#include <vector>

using namespace Poker3D;
using namespace Poker3D::Net;
namespace B=BubbleRoom;
#define CHECK(e) do { if(!(e)) { std::cerr<<__LINE__<<": "<<#e<<'\n'; return 1; } } while(false)

int main() {
    HSteamNetConnection endpoint{};
    auto host=SteamRoom::hiddenCardHost(endpoint), guest=SteamRoom::hiddenCardClient(endpoint);
    CHECK(host&&guest);
    constexpr unsigned peer=1;
    Phase2::RoomPokerTables ledger(2);
    B::Host authority(ledger);
    std::optional<B::OwnState> remote;
    std::vector<B::Status> observed;
    bool allowed=true;
    B::Tick now=1;
    const auto eligible=[&](unsigned p,unsigned stand){return allowed&&p==peer&&stand==0;};
    const auto other=[](unsigned){return std::uint64_t{};};
    const auto pump=[&] {
        Pose stationary{};
        for(int i=0;i<32;++i) {
            guest->tick(.05f,stationary);host->tick(.05f,stationary);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    };
    const auto send=[&] {
        const auto state=authority.own(peer);
        return state&&host->sendBubbleState(peer,*state);
    };
    unsigned rawGuest{},rawHost{};
    host->setTableHandlers([&](unsigned,std::string_view){++rawGuest;},{});
    guest->setTableHandlers({},[&](std::string_view){++rawHost;});
    host->setBubbleHandlers([&](unsigned p,const B::Intent& intent) {
        if(p==peer) observed.push_back(authority.consume(p,intent,now,eligible,other));
    },{});
    guest->setBubbleHandlers({},[&](const B::OwnState& state){remote=state;});
    pump();
    CHECK(host->peerReady(peer)&&guest->slot()==peer);
    const auto sync=[&](bool present) {
        ledger.sync({true,present,false,false},Phase2::RoomPokerTables::SeatMap{});
    };
    sync(true);
    const auto old=authority.connect(peer);
    CHECK(old&&send());pump();
    CHECK(remote&&remote->token.peerGeneration==old&&remote->balance==1000);
    auto wrongRecipient=*remote;wrongRecipient.recipient=2;
    CHECK(!host->sendBubbleState(peer,wrongRecipient));
    // A payload using a known opcode still belongs to Bubble when its body is
    // absent; also check valid codec messages in the wrong direction.
    CHECK(guest->sendTableIntent(Net::begin(BubbleRoomWire::intentMsg)));
    CHECK(host->sendTableState(peer,Net::begin(BubbleRoomWire::stateMsg)));
    CHECK(guest->sendTableIntent(BubbleRoomWire::encodeState(*remote)));
    CHECK(host->sendTableState(peer,BubbleRoomWire::encodeState(wrongRecipient)));
    pump();
    CHECK(observed.empty()&&!rawGuest&&!rawHost&&remote->recipient==peer&&remote->balance==1000);
    const auto make=[&](B::Serial n,B::Action action,unsigned chips=0) {
        return B::Intent{remote->version,n,remote->token,action,0,B::Bet::Pass,chips};
    };
    const auto transact=[&](const B::Intent& intent) {
        if(!guest->sendBubbleIntent(intent))return false;
        pump();
        if(!send())return false;
        pump();return true;
    };
    auto claim=make(1,B::Action::Claim);
    CHECK(host->sendTableState(peer,BubbleRoomWire::encodeIntent(claim)));pump();
    CHECK(!rawHost&&remote->acknowledged==0);
    CHECK(transact(claim)&&!observed.empty()&&observed.back()==B::Status::Applied);
    CHECK(remote->stand==0&&remote->acknowledged==1&&remote->token.seatGeneration!=0);
    const auto wager=make(2,B::Action::Place,25);
    CHECK(transact(wager)&&observed.back()==B::Status::Applied&&remote->balance==975);
    CHECK(transact(wager)&&observed.back()==B::Status::Stale&&remote->balance==975);
    CHECK(transact(make(3,B::Action::Leave))&&remote->stand==B::noStand&&remote->balance==975);
    const auto tick=[&](B::Tick at){now=at;return authority.tick(now,eligible,other,[]{return B::Dice{3,4};});};
    CHECK(tick(1+BubbleSolo::bettingMs)&&tick(1+BubbleSolo::bettingMs+BubbleSolo::rollingMs));
    CHECK(send());pump();
    CHECK(remote->balance==1025&&remote->ownLast&&remote->stand==B::noStand);
    // The real socket above carries valid Steam payloads. Use the same
    // host authority and ledger departure callbacks to reopen its room slot
    // without a real invite/other account, then send old and fresh packets.
    CHECK(authority.departResetSession(peer,old));
    ledger.peerDisconnected(peer);sync(false);sync(true);
    const auto fresh=authority.connect(peer);
    CHECK(fresh&&fresh!=old&&send());pump();
    CHECK(remote->token.peerGeneration==fresh&&remote->balance==1000&&!remote->ownLast);
    CHECK(transact(claim)&&observed.back()==B::Status::Invalid&&remote->acknowledged==0);
    CHECK(transact(make(1,B::Action::Claim))&&observed.back()==B::Status::Applied);
    CHECK(remote->stand==0&&remote->balance==1000&&!rawGuest&&!rawHost);
    std::cout<<"Bubble local Steam PASS: typed two-way dispatch, private recipient, no malformed fallthrough, "
               "wager debit once, away payout, recycled authority slot rejects old generation.\n";
}
