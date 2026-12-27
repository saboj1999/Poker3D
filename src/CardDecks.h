#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

namespace Poker3D::CardDecks {
// Approved artwork only. Station selection is local presentation, never a game rule.
enum class Deck : unsigned { A,C,E,F,I,J,B,D,G,H,K,L,Legacy };
enum class Game : unsigned { Poker,Blackjack,Baccarat };
inline constexpr std::array folders{"A-classic","C-jumbo","E-casino-red","F-casino-blue","I-club-forest","J-club-charcoal",
    "B-deco","D-jumbo-deco","G-reserve-navy","H-reserve-burgundy","K-imperial-black","L-royal-violet"};
inline constexpr std::array filenames{"poker3d-holdem-atlas.png","poker3d-card-back.png",
    "poker3d-card-ace-spade.png","poker3d-card-ace-heart.png"};
enum Asset : unsigned { Atlas,Back,Spade,Heart };
inline constexpr Deck forStation(Game game,unsigned ordinal,bool reserve=false) {
    const auto g=static_cast<unsigned>(game);
    return g<3 && ordinal<2 ? static_cast<Deck>((reserve?6u:0u)+2u*g+ordinal) : Deck::Legacy;
}
inline std::string filename(Deck deck,Asset asset) {
    const auto d=static_cast<unsigned>(deck);
    return d<folders.size() ? "card-decks-v004/"+std::string(folders[d])+"/"+filenames.at(asset) : filenames.at(asset);
}
struct Loaded {
    Deck actual=Deck::Legacy;
    std::array<std::string,4> names{};
    std::array<unsigned,4> ids{};
};
// All four members of a family must load, or use the original family in full.
// The loader is generic to permit deterministic CPU tests without the SDK.
template<class Engine,class Exists>
Loaded resolve(Engine& engine,Deck requested,unsigned invalid,Exists exists) {
    const auto tryFamily=[&](Deck deck,Loaded& result) {
        result.actual=deck;
        for(unsigned i=0;i<4;++i) {
            result.names[i]=filename(deck,static_cast<Asset>(i));
            if(deck!=Deck::Legacy && !exists(result.names[i])) return false;
        }
        for(unsigned i=0;i<4;++i) {
            result.ids[i]=engine.addTexture(result.names[i]);
            if(result.ids[i]==invalid) return false;
        }
        return true;
    };
    Loaded result;
    if(requested!=Deck::Legacy && tryFamily(requested,result)) return result;
    if(!tryFamily(Deck::Legacy,result)) throw std::runtime_error("Original card deck unavailable");
    return result;
}
template<class Engine>
Loaded resolve(Engine& engine,Deck requested,unsigned invalid) {
    return resolve(engine,requested,invalid,[](const std::string& path) {
        std::error_code ec;
        return std::filesystem::is_regular_file("assets/textures/"+path,ec);
    });
}
}
