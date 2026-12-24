#include "PokerPhase2.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace Poker3D;
using namespace Poker3D::Phase2;
using namespace std::chrono_literals;
static void check(bool ok,const char* what){if(!ok){std::cerr<<what<<'\n';std::exit(1);}}
int main(){
    HostTable table, other;
    const auto zero=HostTable::Clock::time_point{};
    const std::array<bool,capacity> twoGuests{true,true,true,false};
    const std::array<bool,capacity> lateGuest{true,true,true,true};
    const std::array<int,capacity> stools{-1,0,1,-1};
    const std::array<int,capacity> oneStool{-1,0,-1,-1};
    HostTable emptyStack;
    emptyStack.sync(twoGuests,{-1,-1,-1,-1});
    for(std::uint64_t n=1;n<=10;++n)
        check(emptyStack.submitCashier(2,{n,ExchangeDirection::SellChips,100},true)==ExchangeResult::Applied,
              "could not set up an unfunded guest");
    emptyStack.sync(twoGuests,stools);
    check(!emptyStack.updateAutoStart(zero,4821)&&!emptyStack.snapshot(0).countdownSeconds,
          "occupied but unfunded stool counted toward start");
    table.sync(twoGuests,oneStool);
    check(!table.updateAutoStart(zero,4821) && !table.snapshot(0).countdownSeconds,"countdown with fewer than two");
    table.sync(twoGuests,stools);
    check(!table.updateAutoStart(zero,4821),"started immediately");
    const auto initial=table.snapshot(0);
    check(initial.countdownSeconds==15 && !table.active() &&
          countdownNotice(initial)=="Poker starts in 15 seconds","initial countdown or standing host missing");
    check(!table.updateAutoStart(zero+999ms,4821) &&
          table.snapshot(0).revision==initial.revision,"extra revision before seconds changed");
    check(!table.updateAutoStart(zero+1000ms,4821) && table.snapshot(0).countdownSeconds==14,
          "missing first tick");
    table.sync(lateGuest,stools);
    auto late=table.snapshot(3),decoded=Snapshot{};
    check(decodeSnapshot(encodeSnapshot(late),decoded)&&decoded.countdownSeconds==14 &&
          countdownNotice(decoded)=="Poker starts in 14 seconds","late spectator missed current countdown");
    auto malformed=encodeSnapshot(late);malformed.back()=static_cast<char>(16);
    check(!decodeSnapshot(malformed,decoded),"invalid countdown payload accepted");
    other.sync(lateGuest,{0,1,-1,-1});
    check(other.start(0,512),"independent game start");
    const auto otherBefore=encodeSnapshot(other.snapshot(2));

    constexpr auto formerDeadline=15000ms;
    check(!table.updateAutoStart(zero+formerDeadline-1ms,4821) &&
          table.snapshot(3).countdownSeconds==1,"early deal or incorrect final second");
    // Both transitions in one poll/frame, just as the seat-change callback
    // reports them. No opportunity to carry an old deadline through reseating.
    table.sync(lateGuest,oneStool);
    check(countdownNotice(table.snapshot(3)).empty(),"seat drop did not cancel immediately");
    table.sync(lateGuest,stools);
    const auto restarted=zero+formerDeadline-1ms;
    check(!table.updateAutoStart(restarted,4821) && table.snapshot(3).countdownSeconds==15,
          "reseating did not restart a full 15 seconds");
    check(!table.updateAutoStart(zero+formerDeadline,4821),"old deadline still dealt after reseat");
    check(!table.updateAutoStart(restarted+14999ms,4821)&&table.snapshot(3).countdownSeconds==1,
          "new timer dealt before full countdown");
    check(table.updateAutoStart(restarted+15s,4821)&&table.active(),"deadline did not deal");
    const auto started=table.snapshot(3);
    check(started.handId==1 && !started.countdownSeconds && countdownNotice(started).empty() &&
          started.players[1].inHand&&started.players[2].inHand&&!started.players[0].inHand&&
          !started.players[3].inHand&&!started.ownHole[0].rank,"wrong players dealt or countdown remained visible");
    check(!table.updateAutoStart(restarted+15s,4821)&&table.snapshot(3).handId==1,"deadline dealt twice");
    malformed=encodeSnapshot(started);malformed.back()=static_cast<char>(1);
    check(!decodeSnapshot(malformed,decoded),"active hand accepted incompatible countdown");
    check(encodeSnapshot(other.snapshot(2))==otherBefore,"countdown affected an independent table");

    const auto acting=table.snapshot(1);
    check(table.submit(acting.actor,{acting.revision,Action::Fold,0})&&!table.active(),"heads-up fold didn't settle");
    check(!table.updateAutoStart(restarted+16s,4822)&&table.snapshot(3).countdownSeconds==15,"next hand didn't schedule");
    check(table.peerDisconnected(2)&&!table.snapshot(3).countdownSeconds,"disconnect didn't cancel next timer");
    check(!table.updateAutoStart(restarted+40s,4822)&&table.snapshot(3).handId==1,"deal with one guest after disconnect");
    const std::array<bool,capacity> replacement{true,true,false,true};
    table.sync(replacement,{-1,0,-1,1});
    check(!table.updateAutoStart(restarted+41s,4822)&&table.snapshot(3).countdownSeconds==15,
          "replacement did not restart clock");
    check(table.updateAutoStart(restarted+56s,4822)&&table.snapshot(3).handId==2,"replacement hand failed");
    check(table.peerDisconnected(1)&&!table.active(),"active disconnect didn't retain existing force-fold");
    std::cout<<"Poker auto-start: two funded guests with host standing, exactly 15s, same-frame cancel/reseat, late spectator, one deal, next hand/disconnect and independent table PASS\n";
}
