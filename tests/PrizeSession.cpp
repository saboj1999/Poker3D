#include "../src/SoloPrizes.h"
#include <cassert>
#include <iostream>

int main() {
    using namespace Poker3D;
    using R = PrizeResult;
    constexpr PrizeSession::PlayerId one = 10, two = 20;
    constexpr auto duck = "rubber-duck";
    PrizeSession room(7); // Test-only price and seed. The host decides live economy rules.
    int first = 17, second = 6;
    assert(room.catalog()[0].sku == duck && room.catalog()[0].ticketCost == 7);
    assert(!room.equip(one, duck) && !room.equipped(one));
    assert(room.purchase(one, {1, duck}, first, true) == R::Applied);
    assert(first == 10 && room.owns(one, duck) && !room.equipped(one));
    assert(room.purchase(one, {1, duck}, first, false) == R::AlreadyApplied && first == 10);
    assert(room.equip(one, duck) && room.equipped(one) == duck);
    assert(!room.equip(one, "unknown") && room.equipped(one) == duck);
    room.unequip(one);
    assert(room.owns(one, duck) && !room.equipped(one));
    const auto firstDuck=room.hotbarId(one,0);
    assert(room.purchase(one, {2, duck}, first, true) == R::Applied && first == 3);
    assert(firstDuck && room.hotbarId(one,1) && firstDuck!=room.hotbarId(one,1));
    assert(room.purchase(one, {2, duck}, first, true) == R::AlreadyApplied && first == 3);
    assert(!room.hotbarId(one,2));
    assert(room.purchase(one, {1, duck}, first, true) == R::StaleRequest && first == 3);

    assert(room.purchase(two, {1, duck}, second, true) == R::InsufficientTickets);
    assert(second == 6 && !room.owns(two, duck) && !room.equip(two, duck));
    ++second;
    assert(room.purchase(two, {1, duck}, second, true) == R::InsufficientTickets && second == 7);
    assert(room.purchase(two, {2, "unknown"}, second, true) == R::UnknownPrize && second == 7);
    assert(room.purchase(two, {2, duck}, second, false) == R::Unavailable && second == 7);
    assert(room.purchase(two, {3, duck}, second, true) == R::Applied && second == 0);
    assert(room.equip(two, duck) && !room.equipped(one) && first == 3);

    int budget=175;
    for(unsigned i=1;i<=25;++i) assert(room.purchase(55,{i,duck},budget,true)==R::Applied);
    assert(budget==0 && room.instanceId(55,19).has_value());
    budget=7;
    assert(room.purchase(55,{26,duck},budget,true)==R::InventoryFull && budget==7);

    PrizeSession newRoom(7);
    first = 7;
    assert(!newRoom.owns(one, duck) && !newRoom.equipped(two));
    assert(newRoom.purchase(one, {1, duck}, first, true) == R::Applied && first == 0);
    SoloPrizes solo;
    assert(solo.tickets() == 0);
    assert(solo.buy({1, duck}, true) == R::InsufficientTickets);
    solo.settleCompletedHand(1, true, false);
    solo.settleCompletedHand(1, true, true); // Same hand still only credited once.
    solo.settleCompletedHand(2, false, true);
    assert(solo.tickets() == 1);
    solo.settleCompletedHand(3, true, true);
    assert(solo.tickets() == 4);
    assert(solo.buy({2, duck}, true) == R::Applied && solo.tickets() == 1);
    assert(solo.equip(duck) && solo.inventory().equipped(SoloPrizes::localPlayer) == duck);
    std::cout << "PrizeSession: buy/equip, insufficient funds, duplicate/stale requests, "
                 "ownership, player isolation and room reset passed\n";
}
