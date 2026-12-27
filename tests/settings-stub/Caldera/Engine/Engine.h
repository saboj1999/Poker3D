#pragma once
#include "ScreenHud.h"
#include "ScreenSprites.h"
#include <string>
#include <map>
inline constexpr unsigned INVALID_ID=~0u;
namespace Caldera::Engine {
class Engine {
 ScreenHud h; ScreenSprites s;
 std::map<std::string,unsigned> textures;
public:
 std::string missing;
 unsigned addTexture(const std::string& name){if(name==missing)return INVALID_ID;if(!textures.contains(name))textures[name]=unsigned(textures.size()+1);return textures[name];}
 ScreenHud& screenHud(){return h;}
 ScreenSprites& screenSprites(){return s;}
};
}
