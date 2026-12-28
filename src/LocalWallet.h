#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace Poker3D {
enum class ExchangeDirection { BuyChips, SellChips };
enum class ExchangeResult {
    Applied, AlreadyApplied, StaleRequest, InvalidRequest, Unavailable,
    ChipsCommitted, InsufficientMoney, InsufficientChips, BalanceLimit
};

inline constexpr int cashierLotCount=100;
// Existing shared chip domain, also used by Phase2 and cashier wire codecs.
inline constexpr int sharedChipLimit=1000000;

struct CashierRules {
    // One configurable and reversible rate, expressed as whole units per lot.
    int moneyPerLot = 1, chipsPerLot = 1;
    int maxBalance = sharedChipLimit;
};

struct CashierRequest {
    std::uint64_t sequence;
    ExchangeDirection direction;
    int lots;
    bool operator==(const CashierRequest&) const = default;
};

// Session-only Money. Chips belong to the existing game/session stack owner;
// pass its authoritative AVAILABLE stack by reference; never pass total chips or a HUD copy.
class LocalWallet {
    struct Receipt {
        CashierRequest request;
        ExchangeResult result;
    };
    static constexpr int startingMoney=5000;
    std::array<int,4> cash_{{startingMoney,startingMoney,startingMoney,startingMoney}};
    std::array<std::optional<Receipt>,4> last_{};
    CashierRules rules_{};

public:
    explicit LocalWallet(CashierRules rules = {}) : rules_(rules) {}
    int cash(unsigned seat) const { return cash_.at(seat); }
    void resetSeat(unsigned seat) { cash_.at(seat)=startingMoney; last_.at(seat).reset(); }
    const CashierRules& cashierRules() const { return rules_; }
    // Authority-only recovery cash credit, never a client amount or cashier exchange.
    bool creditRecovery(unsigned seat,int amount) {
        if(seat>=cash_.size()||amount<=0||amount>1000||cash_[seat]<0||
           std::int64_t(cash_[seat])+amount>rules_.maxBalance)return false;
        cash_[seat]+=amount;return true;
    }

    // Sequences increase per seat for a room session and don't reset when closing the menu.
    // Call from the owner thread only. exchangeAllowed and committedChips are engine/game
    // state, not client-supplied claims. Active or reserved table stacks stay locked.
    ExchangeResult exchange(unsigned seat, CashierRequest request, int& availableChips,
                            bool exchangeAllowed, int committedChips) {
        using R = ExchangeResult;
        if (seat >= cash_.size() || request.sequence == 0) return R::InvalidRequest;
        auto& last = last_[seat];
        if (last && request.sequence <= last->request.sequence) {
            if (!(request == last->request)) return R::StaleRequest;
            return last->result == R::Applied ? R::AlreadyApplied : last->result;
        }
        auto apply = [&]() {
            if (request.lots <= 0 || rules_.moneyPerLot <= 0 || rules_.chipsPerLot <= 0 ||
                rules_.maxBalance <= 0 || availableChips < 0 || committedChips < 0) return R::InvalidRequest;
            const bool buying = request.direction == ExchangeDirection::BuyChips;
            if (!buying && request.direction != ExchangeDirection::SellChips) return R::InvalidRequest;
            if (committedChips != 0) return R::ChipsCommitted;
            if (!exchangeAllowed) return R::Unavailable;
            const auto money = std::int64_t(request.lots) * rules_.moneyPerLot;
            const auto chips = std::int64_t(request.lots) * rules_.chipsPerLot;
            if (buying && cash_[seat] < money) return R::InsufficientMoney;
            if (!buying && availableChips < chips) return R::InsufficientChips;
            const auto nextMoney = cash_[seat] + (buying ? -money : money);
            const auto nextChips = availableChips + (buying ? chips : -chips);
            if (nextMoney > rules_.maxBalance || nextChips > rules_.maxBalance) return R::BalanceLimit;
            cash_[seat] = static_cast<int>(nextMoney);
            availableChips = static_cast<int>(nextChips);
            return R::Applied;
        };
        const auto result = apply();
        last = Receipt{request, result};
        return result;
    }

    std::string cashText(unsigned seat) const {
        return "P"+std::to_string(seat+1)+" Fake cash: "+std::to_string(cash(seat));
    }
    static std::string chipsText(std::optional<int> stack) {
        return "Table chips: "+(stack ? std::to_string(*stack) : std::string("--"));
    }
};
}
