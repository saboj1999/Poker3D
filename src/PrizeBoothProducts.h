#pragma once
#include "PrizeCatalog.h"
#include <optional>

namespace Poker3D::PrizeBoothProducts {
using K=PrizeKind;
// Presentation only: the authority catalogue and SKU/wire enum are untouched.
inline constexpr std::array ballVariants{K::BallSmall,K::BallMedium,K::BallLarge};
inline constexpr std::array cushionVariants{K::Cushion,K::CushionBurgundy,K::CushionCharcoal,K::CushionCream,K::CushionGreen};
inline constexpr std::array<std::string_view,5> colorLabels{"Pink","Burg","Char","Cream","Green"};
inline constexpr std::array<std::string_view,5> colorNames{"Pink","Burgundy","Charcoal","Cream","Green"};
inline constexpr auto cards=[] {
    std::array<K,PrizeCatalog::saleCount-6> list{};
    unsigned i=0;
    for(auto kind:PrizeCatalog::sales)
        if(kind!=K::BallMedium && kind!=K::BallLarge && (!PrizeCatalog::isCushion(kind)||kind==K::Cushion)) list[i++]=kind;
    return list;
}();
inline constexpr auto ballCard=[] {
    for(std::size_t i=0;i<cards.size();++i) if(cards[i]==K::BallSmall)return i;
    return cards.size();
}();
inline constexpr auto cushionCard=[] {
    for(std::size_t i=0;i<cards.size();++i) if(cards[i]==K::Cushion)return i;
    return cards.size();
}();
static_assert(ballCard<cards.size()&&cushionCard<cards.size());
inline constexpr bool ballGrouped(std::size_t card){return card==ballCard;}
inline constexpr bool cushionGrouped(std::size_t card){return card==cushionCard;}
inline constexpr bool grouped(std::size_t card) {return ballGrouped(card)||cushionGrouped(card);}
inline constexpr unsigned variantCount(std::size_t card){return ballGrouped(card)?ballVariants.size():cushionGrouped(card)?cushionVariants.size():0;}
inline constexpr std::optional<K> selectedKind(std::size_t card,unsigned variant=0) {
    if(card>=cards.size())return {};
    if(ballGrouped(card))return variant<ballVariants.size()?std::optional<K>{ballVariants[variant]}:std::nullopt;
    if(cushionGrouped(card))return variant<cushionVariants.size()?std::optional<K>{cushionVariants[variant]}:std::nullopt;
    return cards[card];
}
inline constexpr std::array<std::string_view,3> sizeLabels{"S","M","L"};
inline constexpr unsigned cost(unsigned variant) {
    return variant<ballVariants.size()?static_cast<unsigned>(PrizeCatalog::get(ballVariants[variant])->ticketCost):0;
}
}
