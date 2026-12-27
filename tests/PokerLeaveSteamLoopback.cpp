#include "PokerSteam.h"
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::Net;
using namespace std::chrono_literals;
#define REQUIRE(e) do { if(!(e)){std::cerr<<__LINE__<<": "<<#e<<'\n';return 1;} }while(false)
int main() {
    HSteamNetConnection endpoint{};
    auto host=SteamRoom::hiddenCardHost(endpoint),guest=SteamRoom::hiddenCardClient(endpoint);
    REQUIRE(host&&guest);
    Phase2::RoomPokerTables router(2);
    host->setTableSeatClaimCheck(2,[](unsigned,unsigned,unsigned,const Pose&){return true;});
    auto sync=[&] {
        std::array<bool,capacity> ready{};
        Phase2::RoomPokerTables::SeatMap seats{};
        for(unsigned i=0;i<capacity;++i) {
            ready[i]=host->peerReady(i);
            const auto tag=host->seatTagFor(i);
            if(tag<TableSeatWire::noSeat)
                seats[i]=Phase2::RoomPokerTables::Seat{TableSeatWire::table(tag),static_cast<int>(TableSeatWire::stool(tag))};
        }
        router.sync(ready,seats);
    };
    host->setSeatsChanged(sync);
    const auto pump=[&] {
        Pose p{}; p.active=true;
        for(int i=0;i<24;++i) {
            guest->tick(.05f,p); host->tick(.05f,p);
            std::this_thread::sleep_for(2ms);
        }
    };
    const auto tryLeave=[&] {host->completePokerLeaves([&](unsigned t){return router.active(t);});};
    const auto finish=[&] {
        while(router.active(1)) {
            auto state=router.snapshot(0,1);
            if(!router.submit(state.actor,{state.revision,Action::Fold,0},1))return false;
        }
        return true;
    };
    pump();
    REQUIRE(host->requestSeat(1,0) && guest->requestSeat(1,1));
    pump();
    REQUIRE(guest->seatTagFor(1)==TableSeatWire::tag(1,1));
    const auto now=Phase2::RoomPokerTables::Clock::time_point{};
    REQUIRE(!router.updateAutoStart(now,123) && router.snapshot(1,1).countdownSeconds==5);
    REQUIRE(router.updateAutoStart(now+5s,123));
    const auto revision=router.snapshot(1,1).revision;
    REQUIRE(guest->leavePokerAfterHand(true));
    pump(); tryLeave();
    REQUIRE(router.active(1) && router.snapshot(1,1).revision==revision && guest->seatTagFor(1)<TableSeatWire::noSeat);
    REQUIRE(guest->leavePokerAfterHand(false)); pump();
    REQUIRE(finish()); tryLeave(); pump();
    REQUIRE(guest->seatTagFor(1)==TableSeatWire::tag(1,1));
    REQUIRE(!router.updateAutoStart(now+6s,456) && router.snapshot(1,1).countdownSeconds==5);
    REQUIRE(router.updateAutoStart(now+11s,456));
    REQUIRE(guest->leavePokerAfterHand(true)); pump();
    REQUIRE(finish());
    router.armFullRoomCooldowns(now+12s);
    tryLeave(); pump();
    REQUIRE(guest->seatTagFor(1)==TableSeatWire::noSeat && guest->seatTagFor(0)==TableSeatWire::tag(1,0));
    REQUIRE(!router.updateAutoStart(now+12s,789) && router.snapshot(0,1).countdownSeconds==5);
    REQUIRE(!router.updateAutoStart(now+16999ms,789) && router.snapshot(0,1).countdownSeconds==1);
    REQUIRE(!router.updateAutoStart(now+17s,789) && router.snapshot(0,1).countdownSeconds==0);
    REQUIRE(!router.active(0)&&!router.active(1));
    std::cout<<"PASS: authenticated Steam guest keeps betting revision and seat while queued; cancel preserves seat; confirmed leave stands only that guest before redeal.\n";
}
