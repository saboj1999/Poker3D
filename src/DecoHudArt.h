#pragma once
#include "InventoryNineSlice.h"
#include <array>
#include <cstddef>

namespace Poker3D::DecoHudArt {
// B-walnut atlas manifest, White House HUD v004; half-texel sampling keeps RGBA gutters out.
inline constexpr const char* atlas="hud-deco-atlas-v004.png";
inline constexpr const char* glyphAtlas="hud-deco-glyphs-v004.png";
enum class Tile { Panel, Tooltip, BtnNormal, BtnHover, BtnPressed, BtnFocus, BtnDisabled, Warning, Cash, Chips, Ticket, Cube, Duck, Left, Right, Slot, SlotSelected, SlotHover, Track, Fill, Thumb };
struct PixelRect {float x,y,w,h;};
inline constexpr std::array<PixelRect,21> art{{
    {1180.f, 1236.f, 384.f, 192.f}, // panel-standard,
    {1572.f, 1236.f, 384.f, 128.f}, // panel-tooltip,
    {1228.f, 860.f, 384.f, 112.f}, // button-primary-normal,
    {1620.f, 860.f, 384.f, 112.f}, // button-primary-hover,
    {4.f, 996.f, 384.f, 112.f}, // button-primary-pressed,
    {396.f, 996.f, 384.f, 112.f}, // button-primary-focus,
    {788.f, 996.f, 384.f, 112.f}, // button-primary-disabled,
    {396.f, 1236.f, 384.f, 112.f}, // button-danger-focus,
    {4.f, 588.f, 128.f, 128.f}, // icon-cash,
    {140.f, 588.f, 128.f, 128.f}, // icon-chips,
    {276.f, 588.f, 128.f, 128.f}, // icon-ticket,
    {548.f, 588.f, 128.f, 128.f}, // icon-cube,
    {684.f, 588.f, 128.f, 128.f}, // icon-duck,
    {1772.f, 724.f, 128.f, 128.f}, // icon-left,
    {1908.f, 724.f, 128.f, 128.f}, // icon-right,
    {548.f, 1668.f, 128.f, 128.f}, // slot-base,
    {684.f, 1668.f, 128.f, 128.f}, // slot-selected,
    {820.f, 1668.f, 128.f, 128.f}, // slot-hover,
    {4.f, 1804.f, 384.f, 96.f}, // slider-track,
    {396.f, 1804.f, 384.f, 96.f}, // slider-fill,
    {788.f, 1804.f, 96.f, 96.f}, // slider-thumb
}};
constexpr auto tileRect(Tile tile) {return art[static_cast<std::size_t>(tile)];}
constexpr InventoryTileUv uv(Tile tile) {
    const auto r=tileRect(tile);
    return {(r.x+.5f)/2048.f,(r.y+.5f)/2048.f,(r.x+r.w-.5f)/2048.f,(r.y+r.h-.5f)/2048.f};
}
constexpr InventoryTileUv glyph(unsigned char c,unsigned tone) {
    if(c<32 || c>126)c='?';
    const unsigned i=c-32;
    const float x=float(i%16)*32.f+2.f,y=float(i/16)*40.f+2.f+float(tone%4)*240.f;
    return {x/512.f,y/960.f,(x+28.f)/512.f,(y+35.f)/960.f};
}
// Horizontal alpha coverage of the furnished 28x35 ASCII cells (threshold 24). Vertical coordinates stay common to all
// glyphs; cropping per glyph vertically would destroy the authored baseline.
inline constexpr std::array<std::array<unsigned,2>,95> ink{{
    {0,8},{11,17},{8,20},{2,26},{4,24},{0,28},{2,26},{12,16},{9,19},{10,19},{7,21},{5,23},
    {11,17},{9,19},{11,17},{6,22},{3,25},{9,20},{4,24},{4,24},{2,26},{4,24},{4,25},{4,24},
    {3,25},{4,25},{11,17},{11,17},{5,23},{5,23},{5,23},{5,24},{0,28},{1,28},{2,26},{2,26},
    {1,27},{4,24},{4,24},{2,26},{2,26},{11,17},{6,23},{2,26},{5,23},{0,28},{2,26},{0,28},
    {3,25},{0,28},{3,25},{4,24},{3,25},{3,26},{1,28},{0,28},{2,26},{2,26},{3,25},{9,19},
    {7,22},{9,19},{6,22},{5,23},{9,19},{5,23},{3,25},{4,24},{3,25},{4,24},{7,21},{3,25},
    {4,24},{11,17},{8,20},{4,24},{11,17},{0,28},{4,24},{4,25},{3,25},{3,25},{8,20},{5,23},
    {7,21},{4,24},{3,25},{0,28},{4,24},{3,25},{5,23},{8,20},{12,17},{8,20},{5,23},
}};
constexpr auto glyphInk(unsigned char c) {return ink[(c<32||c>126?'?':c)-32];}
constexpr float inkWidth(unsigned char c) {
    const auto p=glyphInk(c);return float(p[1]-p[0])*.5f;
}
constexpr float advance(unsigned char c) {return c==' '?6.f:inkWidth(c)+2.f;}
constexpr InventoryTileUv inkGlyph(unsigned char c,unsigned tone) {
    auto t=glyph(c,tone);
    const auto p=glyphInk(c);
    t.u1=t.u+float(p[1])/512.f;
    t.u+=float(p[0])/512.f;
    return t;
}
// Place the center of the uppercase height (source rows 3 through 27) on
// the baseline group's center instead of centering the entire descender cell.
inline constexpr float opticalY=16.f*(.5f-15.5f/35.f);
// Keep the authored corners intact while text panes track every viewport.
template<class Emit>
void slice(Tile tile,float x,float y,float w,float h,float scale,Emit emit) {
    if(w<=0 || h<=0 || scale<=0) return;
    const auto r=tileRect(tile);
    const auto t=uv(tile);
    const float edge=std::min({12.f*scale,w*.5f,h*.5f});
    constexpr float texEdge=24.f/2048.f;
    const float uEdge=std::min(texEdge,(r.w-1.f)/4096.f),vEdge=std::min(texEdge,(r.h-1.f)/4096.f);
    const float xs[]{x,x+edge,x+w-edge,x+w},ys[]{y,y+edge,y+h-edge,y+h};
    const float us[]{t.u,t.u+uEdge,t.u1-uEdge,t.u1},vs[]{t.v,t.v+vEdge,t.v1-vEdge,t.v1};
    for(unsigned iy=0;iy<3;++iy) for(unsigned ix=0;ix<3;++ix)
        if(xs[ix+1]>xs[ix] && ys[iy+1]>ys[iy])
            emit(xs[ix],ys[iy],xs[ix+1]-xs[ix],ys[iy+1]-ys[iy],us[ix],vs[iy],us[ix+1],vs[iy+1]);
}
}
