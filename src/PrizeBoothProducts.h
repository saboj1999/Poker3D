#pragma once
#include "PrizeCatalog.h"
#include <optional>

namespace Poker3D::PrizeBoothProducts {
using K=PrizeKind;
// Presentation only: the authority catalogue and SKU/wire enum are untouched.
inline constexpr std::array ballVariants{K::BallSmall,K::BallMedium,K::BallLarge};
inline constexpr auto cards=[] {
    std::array<K,PrizeCatalog::saleCount-2> list{};
    unsigned i=0;
    for(auto kind:PrizeCatalog::sales)
        if(kind!=K::BallMedium && kind!=K::BallLarge) list[i++]=kind;
    return list;
}();
inline constexpr auto ballCard=[] {
    for(std::size_t i=0;i<cards.size();++i) if(cards[i]==K::BallSmall)return i;
    return cards.size();
}();
static_assert(ballCard<cards.size());
inline constexpr bool grouped(std::size_t card) {return card==ballCard;}
inline constexpr std::optional<K> selectedKind(std::size_t card,unsigned variant=0) {
    if(card>=cards.size())return {};
    if(grouped(card))return variant<ballVariants.size()?std::optional<K>{ballVariants[variant]}:std::nullopt;
    return cards[card];
}
inline constexpr std::array<std::string_view,3> sizeLabels{"S","M","L"};
inline constexpr unsigned cost(unsigned variant) {
    return variant<ballVariants.size()?static_cast<unsigned>(PrizeCatalog::get(ballVariants[variant])->ticketCost):0;
}
}
