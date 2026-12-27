#include "../src/SoloPrizes.h"
#include "../src/PrizeModelRegistry.h"
#include <cassert>
#include <iostream>

int main() {
    using namespace Poker3D;
    using R = PrizeResult;
    constexpr PrizeSession::PlayerId one = 10, two = 20;
    constexpr auto duck = "rubber-duck";
    PrizeSession room(7); // Test-only price and seed. The host decides live economy rules.
    int first = 17, second = 6;
    const auto duckIndex=static_cast<unsigned>(PrizeCatalog::kind(duck));
    assert(room.catalog()[duckIndex].sku == duck && room.catalog()[duckIndex].ticketCost == 7);
    assert(PrizeCatalog::kind("test-cube")==PrizeKind::TestCube &&
           !PrizeCatalog::forSale(PrizeKind::TestCube) && !PrizeModels::find("test-cube"));
    unsigned v006=0,renderOnly=0;
    for(const auto& model:PrizeModels::entries) {
        if(!std::string_view(model.path).starts_with("assets/models/prize-items/")) continue;
        const auto kind=PrizeCatalog::kind(model.sku);
        if(kind==PrizeKind::Count) {
            // The authored band is the cigar's render trim, not an inventory item.
            assert(PrizeCatalog::trim(PrizeKind::Cigar)==model.sku);
            ++renderOnly;
        } else {
            assert(PrizeCatalog::sku(kind)==model.sku);
        }
        ++v006;
    }
    assert(v006==22 && renderOnly==1);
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
