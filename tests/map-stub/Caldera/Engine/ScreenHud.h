#pragma once
#include <map>
#include <string>
#include <string_view>
namespace Caldera::Engine {
enum class HudAnchor {TopLeft,TopRight,Center,BottomLeft,BottomRight};
struct HudLabel {std::string text;HudAnchor anchor;float x,y;};
struct ScreenHud {
 std::map<std::string,HudLabel> labels;
 void set(std::string k,HudLabel v){labels[k]=v;}
 void remove(std::string_view k){labels.erase(std::string(k));}
};
}
