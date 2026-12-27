#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <utility>
namespace Poker3D {
// Presentation only: fed exclusively by recipient views; never touches input or rules.
class ActiveGamesHud {
public:
    enum Slot : unsigned { Chess, Roulette1, Roulette2, Poker1, Poker2, Baccarat1, Baccarat2, Blackjack1, Blackjack2, Count };
    static constexpr double resultSeconds=10.0;
    struct Entry { std::uint64_t resultId{}; double resultAt{}; std::string live,result; };
    std::array<Entry,Count> entries{};
    void live(Slot slot,std::uint64_t id,std::string text) {
        auto& e=entries[slot]; e.live=id>e.resultId?std::move(text):std::string{};
    }
    void finish(Slot slot,std::uint64_t id,std::string text,double now) {
        auto& e=entries[slot]; if(!id || id<=e.resultId || text.empty()) return;
        e={id,now,{},std::move(text)};
    }
    const std::string& text(Slot slot,double now) const {
        const auto& e=entries[slot];
        if(e.resultId && now-e.resultAt<resultSeconds) return e.result;
        return e.live;
    }
};
}
