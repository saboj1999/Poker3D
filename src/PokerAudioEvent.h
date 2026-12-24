#pragma once
#include "Holdem.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace Poker3D {
enum class TableSound : std::uint8_t { None, Check, Bet, Raise, Call, Fold };
constexpr TableSound tableSound(Action action, bool facingBet) noexcept {
    switch (action) {
    case Action::Check: return TableSound::Check;
    case Action::Call: return TableSound::Call;
    case Action::Fold: return TableSound::Fold;
    case Action::Raise: return facingBet ? TableSound::Raise : TableSound::Bet;
    }
    return TableSound::None;
}
constexpr std::string_view clipName(TableSound sound) noexcept {
    switch (sound) {
    case TableSound::Check: return "check";
    case TableSound::Bet: return "bet";
    case TableSound::Raise: return "raise";
    case TableSound::Call: return "call";
    case TableSound::Fold: return "fold";
    default: return {};
    }
}

// A newly connected client takes the first snapshot as its baseline.
class TableSoundEdge {
    std::uint32_t revision_{};
    bool seen_{};
public:
    TableSound observe(std::uint32_t revision, TableSound sound) noexcept {
        if (seen_ && revision <= revision_) return TableSound::None;
        const bool repeat = seen_;
        seen_=true;
        revision_=revision;
        return repeat ? sound : TableSound::None;
    }
    void reset() noexcept { revision_=0; seen_=false; }
};

class StepSound {
    float traveled_{};
    bool alternate_{};
public:
    void reset() noexcept { traveled_=0.f; }
    std::string_view observe(float distance, bool grounded, bool blocked, bool fast) noexcept {
        if (!grounded || blocked || !std::isfinite(distance) || distance<=0.f) {
            reset();
            return {};
        }
        traveled_+=distance;
        const float stride=fast ? .82f : .61f;
        if (traveled_<stride) return {};
        traveled_=std::fmod(traveled_,stride);
        alternate_=!alternate_;
        return alternate_ ? "step-1" : "step-2";
    }
};
}
