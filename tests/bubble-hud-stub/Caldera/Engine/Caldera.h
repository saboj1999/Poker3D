#pragma once
// CPU sprite recorder only: production NeutralHud owns actual layout; no
// Caldera native renderer, game input, assets or movement are simulated here.
#include "ScreenHud.h"
#include "ScreenSprites.h"
#include <glm/glm.hpp>
#include <cstdint>
inline constexpr unsigned INVALID_ID=~0u;
namespace Caldera::Engine {
class Engine {
 public:
 ScreenHud h;ScreenSprites s;std::map<std::string,unsigned> textures;
 unsigned addTexture(const std::string& name){auto n=static_cast<unsigned>(textures.size());return textures.try_emplace(name,n).first->second;}
 ScreenHud& screenHud(){return h;}
 ScreenSprites& screenSprites(){return s;}
};
}
