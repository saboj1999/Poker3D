#pragma once
#include "PrizeSession.h"
#include "ChipLooks.h"
#include <limits>

namespace Poker3D {
struct SoloPrizeRules {
    int participationTickets = 1;
    int winnerBonusTickets = 2;
    int rubberDuckPrice = 3;
};

// Solo play is its own local room; this is the only authoritative Ticket balance.
class SoloPrizes {
    SoloPrizeRules rules_;
    int tickets_ = 0;
    std::uint64_t awardedHand_ = 0;
    PrizeSession inventory_;
    ChipLooks::Selection chipLooks_;
public:
    static constexpr PrizeSession::PlayerId localPlayer = 1;
    explicit SoloPrizes(SoloPrizeRules rules = {})
        : rules_(rules), inventory_(rules.rubberDuckPrice) { inventory_.grantStarter(localPlayer); }

    void settleCompletedHand(std::uint64_t hand, bool participated, bool won) {
        if (hand == 0 || hand <= awardedHand_) return;
        awardedHand_ = hand;
        if (!participated || rules_.participationTickets <= 0 || rules_.winnerBonusTickets < 0) return;
        const auto next = std::int64_t(tickets_) + rules_.participationTickets +
                          (won ? rules_.winnerBonusTickets : 0);
        tickets_ = next > std::numeric_limits<int>::max() ? std::numeric_limits<int>::max()
                                                         : static_cast<int>(next);
    }
    int tickets() const { return tickets_; }
    const ChipLooks::Selection& chipLooks() const { return chipLooks_; }
    bool buyChipLook(ChipLook look) {
        return ChipLooks::availableAtMainBooth(look) &&
            chipLooks_.unlock(look,ChipLooks::approvedCost(look),tickets_);
    }
    bool equipChipLook(ChipLook look) {
        return ChipLooks::availableAtMainBooth(look) && chipLooks_.equip(look);
    }
    void applyRouletteTickets(int value) { tickets_=value; }
    const PrizeSession& inventory() const { return inventory_; }
    PrizeSession& itemAuthority() { return inventory_; }
    PrizeResult buy(PrizeRequest request, bool allowed) {
        return inventory_.purchase(localPlayer, request, tickets_, allowed);
    }
    template<class Overflow> PrizeResult buy(PrizeRequest request,bool allowed,Overflow drop) {
        return inventory_.purchase(localPlayer,request,tickets_,allowed,drop);
    }
    bool equip(std::string_view sku) { return inventory_.equip(localPlayer, sku); }
    void unequip() { inventory_.unequip(localPlayer); }
    bool selectSlot(std::size_t slot) { return inventory_.selectSlot(localPlayer,slot); }
    bool assign(std::size_t quick,std::size_t cell) { return inventory_.assign(localPlayer,quick,cell); }
};
}
