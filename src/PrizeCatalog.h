#pragma once
#include <array>
#include <cstdint>
#include <string_view>

namespace Poker3D {
enum class ItemAction { None, Squeak, Pistol, Grenade, Novelty, Confetti, Spray, Unpack };
enum class PrizeKind : std::uint8_t {
    TestCube, RubberDuck, Pistol, Grenade,
    BallSmall, BallMedium, BallLarge, SprayCan, Hammer, Cigar, FartPack, TigerPack,
    Confetti, OrangeToy, Airplane, Chicken, Cushion, FartStick, TigerStick,
    CrackBlowPack, CrackBlowStick, CushionBurgundy, CushionCharcoal, CushionCream, CushionGreen, Count
};
struct PrizeDefinition {
    std::string_view sku;
    std::string_view name;
    int ticketCost;
    ItemAction primaryAction=ItemAction::None;
};
namespace PrizeCatalog {
using K=PrizeKind;using A=ItemAction;
inline constexpr std::array defs{
    PrizeDefinition{"test-cube","Test Cube",0},
    PrizeDefinition{"rubber-duck","Rubber Duck",3,A::Squeak},
    PrizeDefinition{"pistol","Pistol",4,A::Pistol},
    PrizeDefinition{"grenade","Grenade",2,A::Grenade},
    PrizeDefinition{"bouncy-ball-small","Small Bouncy Ball",2},
    PrizeDefinition{"bouncy-ball-medium","Medium Bouncy Ball",3},
    PrizeDefinition{"bouncy-ball-large","Large Bouncy Ball",4},
    PrizeDefinition{"spray-paint-can","Spray Paint",3,A::Spray},
    PrizeDefinition{"squeaky-hammer","Squeaky Hammer",3,A::Novelty},
    PrizeDefinition{"novelty-cigar","Novelty Cigar",2},
    PrizeDefinition{"novelty-cigarette-pack-fartbreathe","Fartbreathe Novelty Pack",2,A::Unpack},
    PrizeDefinition{"novelty-cigarette-pack-tiger","Tiger Novelty Pack",2,A::Unpack},
    PrizeDefinition{"novelty-confetti-popper","Confetti Popper",3,A::Confetti},
    PrizeDefinition{"novelty-inert-orange-tip-toy","Orange-Tip Prop (Inert)",2,A::Novelty},
    PrizeDefinition{"novelty-paper-airplane","Paper Airplane",2},
    PrizeDefinition{"novelty-rubber-chicken","Rubber Chicken",3,A::Novelty},
    PrizeDefinition{"novelty-whoopee-cushion","Whoopee Cushion",3,A::Novelty},
    PrizeDefinition{"novelty-cigarette-fartbreathe","Fartbreathe Novelty Prop",0},
    PrizeDefinition{"novelty-cigarette-tiger","Tiger Novelty Prop",0},
    PrizeDefinition{"novelty-cigarillo-pack-crack-blow","Crack Blow Novelty Pack",2,A::Unpack},
    PrizeDefinition{"novelty-cigarillo-crack-blow","Crack Blow Novelty Cigarillo",0},
    PrizeDefinition{"novelty-whoopee-cushion-burgundy","Burgundy Whoopee Cushion",3,A::Novelty},
    PrizeDefinition{"novelty-whoopee-cushion-charcoal","Charcoal Whoopee Cushion",3,A::Novelty},
    PrizeDefinition{"novelty-whoopee-cushion-cream","Cream Whoopee Cushion",3,A::Novelty},
    PrizeDefinition{"novelty-whoopee-cushion-green","Green Whoopee Cushion",3,A::Novelty}
};
static_assert(defs.size()==static_cast<unsigned>(K::Count));
inline constexpr auto saleCount=[] {
    std::size_t count=0;
    for(const auto& def:defs) if(def.ticketCost>0) ++count;
    return count;
}();
inline constexpr auto sales=[] {
    std::array<K,saleCount> list{};
    unsigned i=0;
    for(unsigned k=0;k<defs.size();++k) if(defs[k].ticketCost>0) list[i++]=static_cast<K>(k);
    return list;
}();
inline constexpr const PrizeDefinition* get(K k) {
    const auto i=static_cast<unsigned>(k);
    return i<defs.size()?&defs[i]:nullptr;
}
inline constexpr K kind(std::string_view sku) {
    for(unsigned i=0;i<defs.size();++i) if(defs[i].sku==sku) return static_cast<K>(i);
    return K::Count;
}
inline constexpr std::string_view sku(K k) {
    const auto* definition=get(k);
    return definition?definition->sku:std::string_view{};
}
inline constexpr bool forSale(K k) {
    const auto* definition=get(k);
    return definition && definition->ticketCost>0;
}
inline constexpr K accessory(K k) {return k==K::FartPack?K::FartStick:k==K::TigerPack?K::TigerStick:k==K::CrackBlowPack?K::CrackBlowStick:K::Count;}
inline constexpr bool isCushion(K k) {
    return k==K::Cushion || k==K::CushionBurgundy || k==K::CushionCharcoal ||
           k==K::CushionCream || k==K::CushionGreen;
}
inline constexpr std::string_view trim(K k) {
    return k==K::Cigar?"novelty-cigar-band":std::string_view{};
}
// Explicit allow-list: scene extensions never enable other item categories.
inline constexpr bool outdoorToy(K kind) {
    return kind==K::TestCube || kind==K::RubberDuck || kind==K::BallSmall ||
        kind==K::BallMedium || kind==K::BallLarge || kind==K::SprayCan ||
        kind==K::Hammer || kind==K::Confetti || kind==K::Airplane || kind==K::OrangeToy ||
        kind==K::Chicken || isCushion(kind);
}
inline constexpr float duckBodyRadius=.060f;
struct Toss {float elasticity=.62f;float speed=4.1f;float lift=1.12f;float damping=.20f;float radius=0.f;float mass=.16f;float friction=.55f;};
inline constexpr Toss toss(K k) {
    switch(k) {
    case K::RubberDuck:return {.62f,4.1f,1.12f,.20f,duckBodyRadius};
    case K::BallSmall:return {.94f,4.25f,1.52f,.11f,.0225f,.10f,.53f};
    case K::BallMedium:return {.80f,4.1f,1.29f,.16f,.036f,.16f,.52f};
    case K::BallLarge:return {.61f,3.95f,.98f,.06f,.050f,.30f,.29f};
    case K::Airplane:return {.08f,3.4f,2.4f,.44f,0.f};
    default:return {};
    }
}
}
}
