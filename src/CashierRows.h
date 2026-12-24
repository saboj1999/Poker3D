#pragma once
#include "NeutralHud.h"
#include <optional>
#include <span>

namespace Poker3D {
// Both the renderer and pointer hit testing use the same design-space offsets
// and NeutralHud measurement. Keep a sixth slot for status to avoid shifting
// the choices under the pointer after an action.
namespace BoothRows {
inline constexpr float offset(std::size_t row) { return -132.f + 52.f*static_cast<float>(row); }
inline HudStyleLayout::Box bounds(std::string_view text,std::size_t row,int w,int h) {
    return HudStyleLayout::box(text,HudAnchor::Center,0.f,offset(row),w,h);
}
inline std::optional<std::size_t> hit(std::span<const std::string_view> labels,float x,float y,int w,int h) {
    if(w<=0 || h<=0) return {};
    for(std::size_t i=0;i<labels.size();++i) {
        const auto b=bounds(labels[i],i+2,w,h);
        if(x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h) return i;
    }
    return {};
}
}
namespace CashierRows = BoothRows;
}
