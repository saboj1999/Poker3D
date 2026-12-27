#pragma once
#include <string>
namespace Caldera::Engine {
enum class HudAnchor {TopLeft,TopRight,Center,BottomLeft,BottomRight};
struct HudLabel {std::string text;HudAnchor anchor;float x,y;};
struct ScreenHud {void set(std::string,HudLabel){} void remove(std::string_view){};};
}
