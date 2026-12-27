#pragma once
#include "RouletteRound.h"
#include <array>
namespace Poker3D::RouletteChipArt {
struct TexturePair { unsigned amount; const char* face; const char* side; };
// Exact approved B Deco v003 artwork, private overlay with distinct runtime names.
// Generic poker retains its existing six baseline texture paths.
inline constexpr std::array<TexturePair,9> textures{{
    {1,"roulette-v003-b-ivory-face.png","roulette-v003-b-ivory-side.png"},
    {5,"roulette-v003-b-red-face.png","roulette-v003-b-red-side.png"},
    {10,"roulette-v003-b-blue-face.png","roulette-v003-b-blue-side.png"},
    {25,"roulette-v003-b-emerald-face.png","roulette-v003-b-emerald-side.png"},
    {50,"roulette-v003-b-violet-face.png","roulette-v003-b-violet-side.png"},
    {100,"roulette-v003-b-charcoal-face.png","roulette-v003-b-charcoal-side.png"},
    {500,"roulette-v003-b-plum-face.png","roulette-v003-b-plum-side.png"},
    {1000,"roulette-v003-b-amber-face.png","roulette-v003-b-amber-side.png"},
    {5000,"roulette-v003-b-rose-face.png","roulette-v003-b-rose-side.png"}
}};
static_assert([]{for(unsigned i=0;i<textures.size();++i)if(textures[i].amount!=RouletteRound::chipAmounts[i])return false;return true;}());
}
