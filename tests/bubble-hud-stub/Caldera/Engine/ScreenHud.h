#pragma once
#include <map>
#include <string>
#include <string_view>
namespace Caldera::Engine {
enum class HudAnchor {TopLeft,TopRight,Center,BottomLeft,BottomRight};
struct HudLabel{std::string text;HudAnchor anchor;float x,y;};
class ScreenHud{
public:std::map<std::string,HudLabel> labels;
void set(std::string key,HudLabel l){labels[std::move(key)]=std::move(l);}
void remove(std::string_view key){labels.erase(std::string(key));}
};
}
