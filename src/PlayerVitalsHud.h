#pragma once
#include "InventorySkin.h"
#include "PlayerVitals.h"
#include <cmath>

namespace Poker3D {
class PlayerVitalsHud {
    Caldera::Engine::Engine& engine_;
#ifdef POKER3D_SCREEN_SPRITES
    uint32_t tile_,glyphs_,fills_;
    int width_=0,height_=0,hp_=-1,sprint_=-1;
    bool warning_=false;
    static constexpr int stride=32;
    static std::string key(int id) {return "vitals.box."+std::to_string(id);}
    void stamp(int index,uint32_t tex,float x,float y,float w,float h,float u,float v,float u1,float v1) {
        engine_.screenSprites().set(key(index),{tex,HudAnchor::TopLeft,x,y,w,h,u,v,u1,v1});
    }
#endif
public:
    explicit PlayerVitalsHud(Caldera::Engine::Engine& engine):engine_(engine)
#ifdef POKER3D_SCREEN_SPRITES
      ,tile_(engine.addTexture("hud-inventory-atlas.png")),
       glyphs_(engine.addTexture("hud-neutral-atlas.png")),
       fills_(engine.addTexture("hud-vitals-fill.png"))
#endif
    {}
    void clear() {
#ifdef POKER3D_SCREEN_SPRITES
        if(hp_<0) return;
        for(int i=0;i<2*stride;++i) engine_.screenSprites().remove(key(i));
        hp_=-1;
#endif
#ifdef POKER3D_SCREEN_HUD
        engine_.screenHud().remove("vitals.fallback");
#endif
    }
    void draw(int width,int height,const PlayerVitals& v,bool visible) {
        if(!visible || width<=0 || height<=0) {clear();return;}
        const int hp=static_cast<int>(std::lround(v.health()));
        const int sprint=static_cast<int>(std::lround(v.stamina()));
#ifdef POKER3D_SCREEN_SPRITES
        if(tile_!=INVALID_ID && glyphs_!=INVALID_ID && fills_!=INVALID_ID) {
            if(width==width_ && height==height_ && hp==hp_ && sprint==sprint_ && warning_==v.exhausted()) return;
            clear();
            width_=width;height_=height;hp_=hp;sprint_=sprint;warning_=v.exhausted();
            const float z=HudViewport::scale(width,height),w=236.f*z,h=40.f*z,x=width-24.f*z-w;
            for(int i=0;i<2;++i) {
                const int first=i*stride,value=i?sprint:hp;
                const float y=(264.f+48.f*i)*z;
                int idx=first;
                inventoryHudBacking(x,y,w,h,z,
                    [&](float px,float py,float pw,float ph,float u,float vv,float u1,float v1) {
                        stamp(idx++,tile_,px,py,pw,ph,u,vv,u1,v1);
                    });
                const float trackX=x+8*z,trackY=y+23*z,trackWidth=w-16*z,trackHeight=9*z;
                // The atlas has three solid 16x16 swatches. Use nonzero UV
                // rectangles strictly within each swatch (also safe for filtering).
                const auto swatch=[&](int sprite,int col,float drawWidth) {
                    const float u=col/3.f;
                    stamp(sprite,fills_,trackX,trackY,drawWidth,trackHeight,
                          u+4.f/48.f,4.f/16.f,u+12.f/48.f,12.f/16.f);
                };
                swatch(idx++,0,trackWidth);
                if(value>0) swatch(idx++,i?2:1,trackWidth*value/100.f);
                const std::string label=(i?"STA ":"HP ")+std::to_string(value);
                float tx=x+15*z;
                for(char c:label) {
                    if(c!=' ') {
                        const unsigned cell=c-32;
                        const float u=((cell%16)*12.f+1.f)/192.f;
                        const float v0=((cell/16)*18.f+1.f)/504.f+((i?warning_:hp<25)?.75f:0.f);
                        stamp(idx++,glyphs_,tx,y+5*z,10*z,14*z,u,v0,u+10.f/192.f,v0+15.f/504.f);
                    }
                    tx+=12*z;
                }
            }
            return;
        }
#endif
#ifdef POKER3D_SCREEN_HUD
        engine_.screenHud().set("vitals.fallback",{"HP "+std::to_string(hp)+" / STA "+std::to_string(sprint),
                HudAnchor::TopRight,-24.f,264.f});
#endif
    }
};
}
