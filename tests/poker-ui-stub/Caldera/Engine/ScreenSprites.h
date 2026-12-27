#pragma once
#include "ScreenHud.h"
#include <map>
namespace Caldera::Engine {
struct Sprite{unsigned tex;HudAnchor anchor;float x,y,w,h,u,v,u1,v1;};
struct ScreenSprites {
 std::map<std::string,Sprite> sprites;
 void set(std::string k,Sprite s){sprites[k]=s;}
 void remove(std::string_view k){sprites.erase(std::string(k));}
};
struct Engine {
 ScreenHud h; ScreenSprites s; std::map<std::string,unsigned> textures;
 unsigned addTexture(const std::string& name){auto [it,inserted]=textures.emplace(name,static_cast<unsigned>(textures.size()+1));return it->second;}
 ScreenHud& screenHud(){return h;} ScreenSprites& screenSprites(){return s;}
};
}
inline constexpr unsigned INVALID_ID=~0u;
