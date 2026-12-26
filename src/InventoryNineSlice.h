#pragma once
#include <algorithm>

namespace Poker3D {
struct InventoryTileUv {float u,v,u1,v1;};
constexpr InventoryTileUv inventoryTileUv(int cell) {
    return {(cell*64.f+.5f)/640.f,.5f/64.f,(cell*64.f+63.5f)/640.f,63.5f/64.f};
}
// Shared shipped inventory slot: fixed-size corners, stretched centre/edges.
// The caller owns texture, painter order, lifetime and optional coverage.
template<class Emit>
void inventoryNineSlice(float x,float y,float w,float h,float edge,int cell,Emit emit) {
    const auto uv=inventoryTileUv(cell);
    edge=std::min({edge,w*.5f,h*.5f});
    constexpr float f=.20f;
    const float xs[]{x,x+edge,x+w-edge,x+w};
    const float ys[]{y,y+edge,y+h-edge,y+h};
    const float us[]{uv.u,uv.u+(uv.u1-uv.u)*f,uv.u1-(uv.u1-uv.u)*f,uv.u1};
    const float vs[]{uv.v,uv.v+(uv.v1-uv.v)*f,uv.v1-(uv.v1-uv.v)*f,uv.v1};
    for(int row=0;row<3;++row) for(int col=0;col<3;++col)
        emit(xs[col],ys[row],xs[col+1]-xs[col],ys[row+1]-ys[row],
             us[col],vs[row],us[col+1],vs[row+1]);
}
template<class Emit>
void inventoryHudBacking(float x,float y,float w,float h,float scale,Emit emit,int cell=0) {
    // Existing inventory art's dark opaque 2x2 texels, beneath the translucent
    // slot interior. Leave the rounded outer outline to the real nine-slice.
    const float inset=3.f*scale;
    emit(x+inset,y+inset,w-2*inset,h-2*inset,
         299.5f/640.f,19.5f/64.f,300.5f/640.f,20.5f/64.f);
    inventoryNineSlice(x,y,w,h,10.f*scale,cell,emit);
}
}
