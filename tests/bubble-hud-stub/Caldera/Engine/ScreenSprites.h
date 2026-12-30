#pragma once
#include "ScreenHud.h"
namespace Caldera::Engine {
struct ScreenSprite{unsigned tex;HudAnchor anchor;float x,y,w,h,u,v,u1,v1;};
class ScreenSprites{
public:std::map<std::string,ScreenSprite> sprites;
void set(std::string key,ScreenSprite v){sprites[std::move(key)]=v;}
void remove(std::string_view key){sprites.erase(std::string(key));}
};
}
