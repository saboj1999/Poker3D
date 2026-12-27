#include "CasinoArrival.h"
#include "GrandStations.h"
#include "PokerSteam.h"
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::Net;
namespace A=CasinoArrival;
namespace S=GrandStations;
#define REQUIRE(e) do {if(!(e)){std::cerr<<__LINE__<<": "<<#e<<'\n';return 1;}}while(false)
int main() {
    HSteamNetConnection endpoint{};
    auto host=SteamRoom::hiddenCardHost(endpoint),guest=SteamRoom::hiddenCardClient(endpoint);
    REQUIRE(host&&guest);
    Phase2::RoomPokerTables ledger(2);
    constexpr unsigned local=1;
    using CW=CashierWire::State;
    std::optional<CW> receipt;
    std::vector<ExchangeResult> results;
    const auto at=[](glm::vec3 p,PoseScene scene) {
        Pose q; q.x=p.x;q.y=p.y;q.z=p.z;q.scene=scene;q.active=true;return q;
    };
    host->setPoseAdmission([](unsigned slot,Pose old,Pose next){return A::admitPose(slot,old,next);});
    host->setTableHandlers([&](unsigned slot,std::string_view packet) {
        if(const auto req=CashierWire::decodeRequest(packet)) {
            const auto& p=host->poses()[slot];
            const bool reached=p.active && p.scene==PoseScene::Interior && std::abs(p.y)<.35f &&
                               S::reachable(true,S::Cashier,{p.x,1.4f,p.z},.30f);
            results.push_back(ledger.submitCashier(static_cast<int>(slot),*req,reached));
            if(auto answer=ledger.cashierState(static_cast<int>(slot)))
                host->sendTableState(slot,CashierWire::encodeState(*answer));
        }
    },{});
    guest->setTableHandlers({},[&](std::string_view packet) {
        if(auto reply=CashierWire::decodeState(packet);reply&&reply->recipient==guest->slot()) receipt=*reply;
    });
    const auto home=at(A::spawnFeet(0),PoseScene::Exterior);
    const auto plaza=at(A::spawnFeet(local),PoseScene::Exterior);
    const auto cashier=[](unsigned station) {
        // Use the same front approach distance as the native fixture. The
        // former 1.1m placed the guest inside the approved new cage facade.
        return S::approach(true,S::Cashier,station,1.8f);
    };
    const auto atCashier=[&](unsigned station) {
        return at(cashier(station)-glm::vec3(0,1.464f,0),PoseScene::Interior);
    };
    const auto hostSeesTeller=[&](unsigned station) {
        const auto& feet=host->poses()[local];
        const glm::vec3 eye{feet.x,1.464f,feet.z};
        const auto front=S::bounds(true,S::Cashier,station).center;
        return feet.scene==PoseScene::Interior && std::abs(feet.y)<.35f &&
            S::reachable(true,S::Cashier,eye,.30f) &&
            S::aim(true,S::Cashier,eye,glm::normalize(front-eye),eye)==station;
    };
    const auto door=at(A::Door::outsideReturn,PoseScene::Exterior);
    auto threshold=door;
    threshold.y=A::Entrance::exteriorGround(A::Door::outsideReturn);
    const auto lobby=at(CasinoGameplayLayout::lobbySpawn,PoseScene::Interior);
    const auto pump=[&](Pose pose) {
        for(int i=0;i<32;++i) {
            guest->tick(.05f,pose);host->tick(.05f,home);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    };
    pump(plaza);
    REQUIRE(host->peerReady(local) && guest->slot()==local);
    ledger.sync({true,true,false,false},Phase2::RoomPokerTables::SeatMap{});
    guest->checkpointGuestPose(threshold);guest->checkpointGuestPose(lobby);pump(atCashier(1));
    REQUIRE(host->poses()[local].scene==PoseScene::Interior);
    REQUIRE(hostSeesTeller(1));
    const auto trade=[&](CashierRequest request) {return guest->sendTableIntent(CashierWire::encodeRequest(request));};
    const CashierRequest buy{1,ExchangeDirection::BuyChips,137};
    REQUIRE(trade(buy));pump(atCashier(1));
    REQUIRE(receipt && receipt->recipient==local && receipt->money==4863 &&
         receipt->chips==1137 && receipt->receipt.sequence==1 && receipt->receipt.result==ExchangeResult::Applied);
    REQUIRE(trade(buy));pump(atCashier(1));
    REQUIRE(receipt && receipt->money==4863 && receipt->chips==1137 &&
         results.size()==2 && results[1]==ExchangeResult::AlreadyApplied);
    auto hostFunds=ledger.cashierState(0);
    REQUIRE(hostFunds && hostFunds->money==5000 && hostFunds->chips==1000);
    pump(atCashier(0)); REQUIRE(hostSeesTeller(0));
    REQUIRE(trade({2,ExchangeDirection::SellChips,29}));pump(atCashier(0));
    REQUIRE(receipt && receipt->money==4892 && receipt->chips==1108 && receipt->receipt.sequence==2);
    // Publish a later accepted ledger change using the same private cashier view.
    // Main shares this balance with table wagers rather than maintaining a HUD copy.
    REQUIRE(ledger.setRouletteChips(local,1098));
    REQUIRE(host->sendTableState(local,CashierWire::encodeState(*ledger.cashierState(local))));
    pump(atCashier(0));
    REQUIRE(receipt && receipt->money==4892 && receipt->chips==1098 && receipt->receipt.sequence==2);
    // Reaching the authored rear jamb is legitimate movement, not permission
    // to claim a teller exchange. This request really traverses local Steam.
    const auto staff=at({18.62f,0.f,.75f},PoseScene::Interior);
    pump(staff);
    REQUIRE(host->poses()[local].scene==PoseScene::Interior && host->poses()[local].x>18.5f);
    REQUIRE(trade({3,ExchangeDirection::BuyChips,20}));pump(staff);
    REQUIRE(results.size()==4 && results.back()==ExchangeResult::Unavailable);
    REQUIRE(receipt && receipt->recipient==local && receipt->money==4892 && receipt->chips==1098);
    std::cout<<"Steam local cashier PASS: distinct guest front pose at both tellers, 137-buy/29-sell, replay once, "
             <<"private receipt, live wager balance and rejected rear approach without debit.\n";
}
