#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace Poker3D {
enum class ChipLook : std::uint8_t { Standard, Heritage, Deco, Reserve };
namespace ChipLooks {
inline constexpr std::array values{ChipLook::Standard,ChipLook::Heritage,ChipLook::Deco,ChipLook::Reserve};
inline constexpr std::array<std::string_view,4> labels{"Standard","Heritage","Art Deco","Reserve"};
inline constexpr std::array<std::string_view,4> folders{"","A-heritage","B-deco","C-reserve"};
inline constexpr bool valid(ChipLook value) {return static_cast<std::uint8_t>(value)<values.size();}
inline constexpr unsigned bit(ChipLook value) {return valid(value)?1u<<static_cast<unsigned>(value):0u;}
inline constexpr std::optional<int> approvedCost(ChipLook look) {
    return look==ChipLook::Deco || look==ChipLook::Reserve ? std::optional<int>{10} : std::nullopt;
}
struct Selection {
    ChipLook active=ChipLook::Standard;
    std::uint8_t unlocked=3u; // Standard and Heritage require no purchase.
    constexpr bool valid() const {
        return ChipLooks::valid(active) && (unlocked&1u) && !(unlocked&0xf0u) && has(active);
    }
    constexpr bool has(ChipLook value) const {return (unlocked&bit(value))!=0;}
    constexpr bool equip(ChipLook value) {
        if(!has(value)) return false;
        active=value;return true;
    }
    // The caller must supply an explicitly approved per-set price. Missing
    // price is a disabled unlock, not a free purchase or a guessed debit.
    constexpr bool unlock(ChipLook value,std::optional<int> cost,int& tickets) {
        if(!bit(value) || has(value) || !cost || *cost<1 || tickets<*cost) return false;
        tickets-=*cost; unlocked=static_cast<std::uint8_t>(unlocked|bit(value));return true;
    }
    bool operator==(const Selection&) const=default;
};
}
}
