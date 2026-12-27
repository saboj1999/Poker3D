#pragma once
#include "ScreenHud.h"
#include <map>
#include <string>
#include <string_view>
namespace Caldera::Engine {
struct Sprite{unsigned tex;HudAnchor anchor;float x,y,w,h,u,v,u1,v1;};
struct ScreenSprites {
 std::map<std::string,Sprite> sprites;
 void set(std::string k,Sprite s){sprites[k]=s;}
 void remove(std::string_view k){sprites.erase(std::string(k));}
};
}
