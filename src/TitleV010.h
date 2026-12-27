#pragma once
#ifdef POKER3D_SCREEN_SPRITES
#include <Caldera/Engine/ScreenSprites.h>
#include "DecoHudArt.h"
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
    decltype(std::declval<Caldera::Engine::Engine&>().addTexture("")) art_,glyphs_,deco_;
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
        art_(e.addTexture("hud-title-v010.png")),glyphs_(e.addTexture(DecoHudArt::glyphAtlas)),deco_(e.addTexture(DecoHudArt::atlas)) {}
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
        quad(77,365,585,82,1180,available&&!pending?(selected==0?346.f:1280.f):690.f,585,82);
        quad(77,459,585,82,1180,available&&!pending?(selected==1?1366.f:432.f):776.f,585,82);
        if(settingsEnabled&&settingsReady()){
            // Existing Deco tiles and glyphs: no new textures required. The
            // baked row is disabled art and must not be shown as actionable.
            DecoHudArt::slice(selected==2&&!pending?DecoHudArt::Tile::BtnFocus:DecoHudArt::Tile::BtnNormal,
                77,553,585,82,1.f,[&](float x,float y,float w,float h,float u,float v,float u1,float v1){
                    sprite(deco_,l.x+x*l.s,l.y+y*l.s,w*l.s,h*l.s,{u,v,u1,v1});
                });
            float x=106.f;
            for(const unsigned char c:std::string_view("SETTINGS")){
                sprite(glyphs_,l.x+x*l.s,l.y+(594.f-20.f)*l.s,DecoHudArt::inkWidth(c)*2.f*l.s,32.f*l.s,
                       DecoHudArt::inkGlyph(c,selected==2&&!pending?2:0));
                x+=2.f*DecoHudArt::advance(c);
            }
        }else quad(77,553,585,82,1180,518,585,82);
        quad(77,647,585,82,1180,selected==3&&!pending?862.f:604.f,585,82);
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
            if(available) quad(77,778,585,31,1180,948,585,31);
            else quad(77,778,585,64,1180,984,585,64);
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
