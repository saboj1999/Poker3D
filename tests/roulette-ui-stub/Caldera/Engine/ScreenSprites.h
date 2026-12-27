#pragma once
#include "ScreenHud.h"
#include <map>
namespace Caldera::Engine {
// Record-only test double; no engine or actual GPU rendering.
struct Sprite {unsigned tex;HudAnchor anchor;float x,y,w,h,u,v,u1,v1;};
struct ScreenSprites {
    std::map<std::string,Sprite> sprites;
    void set(std::string key,Sprite value){sprites[key]=value;}
    void remove(std::string_view key){sprites.erase(std::string(key));}
};
struct Engine {
    ScreenHud h;ScreenSprites s;
    unsigned addTexture(const std::string&){return 1;}
    ScreenHud& screenHud(){return h;}
    ScreenSprites& screenSprites(){return s;}
};
}
inline constexpr unsigned INVALID_ID=~0u;
