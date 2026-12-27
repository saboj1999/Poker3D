#pragma once
#ifdef POKER3D_SCREEN_SPRITES
#include <Caldera/Engine/ScreenSprites.h>
#include "DecoHudArt.h"
#include "BuildVersion.h"
#include "HudViewport.h"
#include <array>
#include <string>
#include <string_view>
#include <utility>

namespace Poker3D {
class TitleV010 {
    using Anchor=Caldera::Engine::HudAnchor;
    using UV=InventoryTileUv;
    Caldera::Engine::Engine& engine_;
    decltype(std::declval<Caldera::Engine::Engine&>().addTexture("")) art_,glyphs_,deco_,dark_;
    int count_=0;
    bool drawn_=false,available_=false,pending_=false,settingsEnabled_=false;
    unsigned selected_=0;
    int width_=0,height_=0;
    std::string status_;
    static constexpr float atlas=2048.f;
    static std::string key(int i) {
        auto suffix=std::to_string(i);
        return "zz.title.v010."+std::string(4-suffix.size(),'0')+suffix;
    }
    void sprite(decltype(art_) texture,float x,float y,float w,float h,UV uv) {
        engine_.screenSprites().set(key(count_++),{texture,Anchor::TopLeft,x,y,w,h,uv.u,uv.v,uv.u1,uv.v1});
    }
    struct Layout {
        float x,y,s;
        static Layout make(int w,int h) {
            const auto s=HudViewport::scale(w,h);
            return {(w-1920.f*s)*.5f,(h-1080.f*s)*.5f,s};
        }
    };
    static constexpr float top(unsigned row) {return 371.f+94.f*row;}
public:
    explicit TitleV010(Caldera::Engine::Engine& e):engine_(e),
        art_(e.addTexture("hud-title-v010.png")),glyphs_(e.addTexture(DecoHudArt::glyphAtlas)),deco_(e.addTexture(DecoHudArt::atlas)),dark_(e.addTexture("hud-station-dark-glyphs-v010.png")) {}
    bool ready() const {return art_!=INVALID_ID && glyphs_!=INVALID_ID;}
    bool settingsReady()const{return ready()&&deco_!=INVALID_ID;}
    static bool hit(unsigned row,int w,int h,float x,float y) {
        const auto l=Layout::make(w,h);
        if(l.s<=0.f || row>=4) return false;
        x=(x-l.x)/l.s; y=(y-l.y)/l.s;
        return x>=82.f && x<656.f && y>=top(row) && y<top(row)+72.f;
    }
    void clear() {
        for(int i=0;i<count_;++i) engine_.screenSprites().remove(key(i));
        count_=0; drawn_=false;
    }
    bool draw(const HudViewport& viewport,bool available,bool pending,unsigned selected,const std::string& status,bool settingsEnabled=false) {
        if(!ready()) return false;
        if(drawn_ && width_==viewport.width && height_==viewport.height && selected_==selected &&
           available_==available && pending_==pending && status_==status && settingsEnabled_==settingsEnabled) return true;
        clear(); drawn_=true;
        width_=viewport.width; height_=viewport.height; selected_=selected;
        available_=available; pending_=pending; status_=status;settingsEnabled_=settingsEnabled;
        const auto l=Layout::make(width_,height_);
        const auto quad=[&](float x,float y,float w,float h,float u,float v,float tw,float th) {
            sprite(art_,l.x+x*l.s,l.y+y*l.s,w*l.s,h*l.s,
                   {u/atlas,v/atlas,(u+tw)/atlas,(v+th)/atlas});
        };
        const auto color=[&](float x,float y,float w,float h,float u,float v) {
            quad(x,y,w,h,u+.25f,v+.25f,.5f,.5f);
        };
        // The reference is a full-bleed brand page; use a quiet matte outside
        // the design area on ultrawide/tall windows, without stretching controls.
        sprite(art_,0.f,0.f,float(width_),float(height_),{.25f/atlas,.25f/atlas,.75f/atlas,.75f/atlas});
        color(0,0,744,1080,1181,1);
        quad(744,0,1176,1080,0,0,1176,1080);
        quad(0,0,744,260,1180,0,744,260);
        quad(77,277,585,31,1180,available||pending?268.f:304.f,585,31);
        const auto label=[&](std::string_view text,float cx,float cy,float size,unsigned tone,bool dark=false,bool centered=true,float horizontal=1.f) {
            const float xSize=size*horizontal;
            float width=0.f;for(const unsigned char c:text)width+=DecoHudArt::advance(c)*xSize;
            float x=centered?cx-(width-2.f*xSize)*.5f:cx;
            const float y=cy-8.f*size+DecoHudArt::opticalY*size;
            for(const unsigned char c:text){
                if(c!=' '){
                    auto uv=DecoHudArt::inkGlyph(c,tone);
                    if(dark){uv.v*=4.f;uv.v1*=4.f;}
                    sprite(dark?dark_:glyphs_,l.x+x*l.s,l.y+y*l.s,DecoHudArt::inkWidth(c)*xSize*l.s,16.f*size*l.s,uv);
                }
                x+=DecoHudArt::advance(c)*xSize;
            }
        };
        // One row geometry for all four entries. For Settings reuse the exact
        // shipping Exit button background, including normal/focused border.
        // Blank only its old centered label with a same-row interior sample.
        // This avoids the mismatched Deco card/left-aligned all-caps treatment.
        const auto row=[&](unsigned index,float sourceY,bool settings=false,bool hot=false){
            const float y=365.f+94.f*index;
            quad(77,y,585,82,1180,sourceY,585,82);
            if(settings){
                color(240,y+18,259,46,1280,sourceY+40.f);
                label("Settings",369.5f,y+41.f,1.6f,hot&&dark_==INVALID_ID?2u:0u,hot&&dark_!=INVALID_ID,true,.8f);
            }
        };
        row(0,available&&!pending?(selected==0?346.f:1280.f):690.f);
        row(1,available&&!pending?(selected==1?1366.f:432.f):776.f);
        if(settingsEnabled&&settingsReady()&&!pending){
            const bool hot=selected==2;
            row(2,hot&&dark_!=INVALID_ID?862.f:604.f,true,hot);
        }else row(2,518.f);
        row(3,selected==3&&!pending?862.f:604.f);
        const auto keycap=[&](float x,float y,float w,std::string_view keyText){
            if(deco_!=INVALID_ID)DecoHudArt::slice(DecoHudArt::Tile::BtnNormal,x,y,w,30.f,1.f,
                [&](float xx,float yy,float ww,float hh,float u,float v,float u1,float v1){
                    sprite(deco_,l.x+xx*l.s,l.y+yy*l.s,ww*l.s,hh*l.s,{u,v,u1,v1});
                });
            label(keyText,x+w*.5f,y+15.f,1.05f,0);
        };
        const auto hints=[&](float y){
            keycap(77,y,45,"UP");keycap(127,y,68,"DOWN");keycap(200,y,50,"TAB");
            label("Navigate",263,y+15.f,1.18f,1,false,false);
            keycap(375,y,81,"ENTER");
            label("Select",469,y+15.f,1.18f,1,false,false);
        };
        // Build version remains separate from status cards (which end at y=971).
        label(BuildVersion::label(),77.f,1033.f,1.15f,1,false,false);
        constexpr std::array<std::string_view,6> referenceNotices{
            "Steam lobby request cancelled.",
            "Join cancelled.",
            "Could not join the lobby. It may be full or closed.",
            "No compatible Poker3D friends room found. Ask for a Steam invite.",
            "No Poker3D friends room found. Ask the host for a Steam invite.",
            "Steam lobby request timed out. Try again after Steam responds."
        };
        const auto notice=std::find(referenceNotices.begin(),referenceNotices.end(),status);
        if(notice!=referenceNotices.end()) {
            const auto i=static_cast<unsigned>(notice-referenceNotices.begin());
            quad(77,756,585,215,590.f*(i%2),1344.f+220.f*(i/2),585,215);
        } else if(status.empty()) {
            // Escape on the idle title is not Exit in the current release.
            // Represent only actual navigation and select inputs, with keycaps.
            if(available)hints(778.f);
            else {label("Host and Join require Steam.",77.f,789.f,1.25f,1,false,false);hints(815.f);}
        } else if(status=="Joining friends lobby... Esc cancels") {
            quad(77,756,585,215,1180,1052,585,215);
        } else if(status=="Creating friends lobby... Esc cancels") {
            quad(77,756,585,215,1180,1452,585,215);
        } else if(status=="Connecting... Esc cancels") {
            quad(77,756,585,215,1180,1672,585,215);
        } else {
            quad(77,756,585,215,0,1084,585,215);
            float x=106.f,y=789.f;
            for(std::size_t i=0;i<status.size()&&y<922.f;++i) {
                unsigned char c=static_cast<unsigned char>(status[i]);
                if(c>126 || (c<32 && c!='\n')) c='?';
                if(c==' ' || i==0) {
                    std::size_t end=status.find(' ',i+1);
                    if(end==status.npos) end=status.size();
                    float word=0.f;
                    for(std::size_t j=i;j<end;++j) word+=1.2f*DecoHudArt::advance(status[j]);
                    if(x>106.f && x+word>626.f) {x=106.f;y+=28.f;if(c==' ')continue;}
                }
                if(c=='\n'||x>621.f) {x=106.f;y+=28.f;if(c=='\n')continue;}
                if(c!=' ') sprite(glyphs_,l.x+x*l.s,l.y+y*l.s,
                    DecoHudArt::inkWidth(c)*1.2f*l.s,20.f*l.s,DecoHudArt::inkGlyph(c,2));
                x+=DecoHudArt::advance(c)*1.2f;
            }
            quad(77,917,585,31,0,1304,585,31);
        }
        return true;
    }
};
}
#endif
